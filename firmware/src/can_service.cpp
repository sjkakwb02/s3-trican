#include "can_service.hpp"
#include "board.hpp"
#include "driver/twai.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/task.h"

namespace trican {
namespace {
class Lock {
  public:
    explicit Lock(SemaphoreHandle_t mutex) : mutex_(mutex) {
        xSemaphoreTake(mutex_, portMAX_DELAY);
    }
    ~Lock() { xSemaphoreGive(mutex_); }

  private:
    SemaphoreHandle_t mutex_;
};
} // namespace
esp_err_t CanService::initialize() {
    mutex_ = xSemaphoreCreateMutex();
    if (!mutex_)
        return ESP_ERR_NO_MEM;
    // Drive standby high before making the pads outputs.
    for (auto pin : board::standby) {
        gpio_set_level(pin, 1);
        gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    }
    for (auto pin : board::reset) {
        gpio_set_level(pin, 1);
        gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    }
    for (auto pin : board::interrupt) {
        gpio_set_direction(pin, GPIO_MODE_INPUT);
        gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
    }
    spi_bus_config_t spi{};
    spi.mosi_io_num = board::spi_mosi;
    spi.miso_io_num = board::spi_miso;
    spi.sclk_io_num = board::spi_sck;
    spi.quadwp_io_num = -1;
    spi.quadhd_io_num = -1;
    spi.max_transfer_sz = 32;
    esp_err_t result = spi_bus_initialize(SPI2_HOST, &spi, SPI_DMA_DISABLED);
    if (result != ESP_OK)
        return result;
    for (int i = 0; i < 2; ++i) {
        result = external_[i].attach(i);
        if (result != ESP_OK)
            return result;
    }
    if (xTaskCreatePinnedToCore(task_entry, "can_rx", 4096, this, 12, &task_, 1) != pdPASS)
        return ESP_ERR_NO_MEM;
    result = gpio_install_isr_service(0);
    if (result != ESP_OK)
        return result;
    for (auto pin : board::interrupt) {
        result = gpio_set_intr_type(pin, GPIO_INTR_NEGEDGE);
        if (result != ESP_OK)
            return result;
        result = gpio_isr_handler_add(pin, interrupt_entry, this);
        if (result != ESP_OK)
            return result;
    }
    return ESP_OK;
}
void CanService::record_error(unsigned bus, esp_err_t error) {
    ++status_[bus].io_errors;
    status_[bus].last_error = error;
    // Fail closed on SPI / controller faults. Re-enable explicitly via configuration.
    status_[bus].active = false;
    gpio_set_level(board::standby[bus], 1);
    const int parking_bus = parking_guard_.snapshot(esp_timer_get_time()).source_bus;
    if (parking_bus == static_cast<int>(bus))
        parking_guard_.configure(parking_bus);
}
void CanService::stop_locked() {
    // Restart/OTA/config changes invalidate previous observations immediately.
    const int parking_bus = parking_guard_.snapshot(esp_timer_get_time()).source_bus;
    parking_guard_.configure(parking_bus);
    for (unsigned bus = 0; bus < channel_count; ++bus) {
        gpio_set_level(board::standby[bus], 1);
        status_[bus].active = false;
    }
    if (twai_installed_) {
        twai_stop();
        twai_driver_uninstall();
        twai_installed_ = false;
    }
    // Isolate the buses even if a controller cannot enter sleep.
    for (auto &device : external_)
        device.sleep();
}
void CanService::start_locked() {
    if (paused_)
        return;
    for (unsigned bus = 0; bus < channel_count; ++bus) {
        if (!config_[bus].enabled)
            continue;
        esp_err_t result;
        if (bus == 0) {
            twai_general_config_t general =
                TWAI_GENERAL_CONFIG_DEFAULT(board::can_tx, board::can_rx, TWAI_MODE_LISTEN_ONLY);
            general.tx_queue_len = 0;
            general.rx_queue_len = 128;
            const uint32_t rate = config_[bus].bitrate;
            twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
            if (rate == 125000)
                timing = TWAI_TIMING_CONFIG_125KBITS();
            if (rate == 250000)
                timing = TWAI_TIMING_CONFIG_250KBITS();
            if (rate == 1000000)
                timing = TWAI_TIMING_CONFIG_1MBITS();
            twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
            result = twai_driver_install(&general, &timing, &filter);
            twai_installed_ = result == ESP_OK;
            if (result == ESP_OK)
                result = twai_start();
        } else {
            gpio_set_level(board::reset[bus - 1], 0);
            vTaskDelay(pdMS_TO_TICKS(1));
            gpio_set_level(board::reset[bus - 1], 1);
            vTaskDelay(pdMS_TO_TICKS(10));
            result = external_[bus - 1].start_listening(config_[bus].bitrate);
        }
        status_[bus].last_error = result;
        if (result == ESP_OK) {
            status_[bus].active = true;
            gpio_set_level(board::standby[bus], 0);
        } else {
            record_error(bus, result);
        }
    }
}
void CanService::apply(const Config &config) {
    Lock lock(mutex_);
    stop_locked();
    config_ = config;
    start_locked();
}
void CanService::pause(bool paused) {
    Lock lock(mutex_);
    if (paused_ == paused)
        return;
    stop_locked();
    paused_ = paused;
    start_locked();
}
void CanService::snapshot(Snapshot &snapshot) {
    Lock lock(mutex_);
    snapshot.config = config_;
    snapshot.channels = status_;
    snapshot.newest_sequence = ring_.newest();
    snapshot.overwritten = ring_.overwritten();
    snapshot.paused = paused_;
}
unsigned CanService::frames(uint64_t after, Frame *out, unsigned limit, uint64_t &missed) {
    Lock lock(mutex_);
    return ring_.read_after(after, out, limit, missed);
}
void CanService::configure_parking_guard(int source_bus) {
    Lock lock(mutex_);
    parking_guard_.configure(source_bus);
}
ParkingSnapshot CanService::parking_snapshot() {
    Lock lock(mutex_);
    return parking_guard_.snapshot(esp_timer_get_time());
}
void CanService::task_entry(void *self) {
    auto &service = *static_cast<CanService *>(self);
    ESP_ERROR_CHECK(esp_task_wdt_add(nullptr));
    while (true) {
        service.poll();
        ESP_ERROR_CHECK(esp_task_wdt_reset());
        // External INT wakes immediately; timeout also services TWAI and diagnostics.
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1));
    }
}
void CanService::interrupt_entry(void *self) {
    auto *service = static_cast<CanService *>(self);
    BaseType_t higher_priority_task_woken = pdFALSE;
    vTaskNotifyGiveFromISR(service->task_, &higher_priority_task_woken);
    if (higher_priority_task_woken)
        portYIELD_FROM_ISR();
}
void CanService::poll() {
    Lock lock(mutex_);
    if (paused_)
        return;
    const int64_t now = esp_timer_get_time();
    const bool diagnostics = now - last_diagnostics_us_ >= 100000;
    if (diagnostics)
        last_diagnostics_us_ = now;
    for (unsigned bus = 0; bus < channel_count; ++bus) {
        if (!status_[bus].active)
            continue;
        if (bus == 0 || gpio_get_level(board::interrupt[bus - 1]) == 0) {
            for (unsigned batch = 0; batch < 32; ++batch) {
                Frame frame{};
                frame.bus = bus;
                bool available = false;
                esp_err_t result;
                if (bus == 0) {
                    twai_message_t message{};
                    result = twai_receive(&message, 0);
                    if (result == ESP_ERR_TIMEOUT)
                        break;
                    available = result == ESP_OK;
                    if (available) {
                        frame.id = message.identifier;
                        frame.extended = message.extd;
                        frame.remote = message.rtr;
                        frame.length = message.data_length_code;
                        if (frame.length > 8)
                            result = ESP_ERR_INVALID_SIZE;
                        else if (!frame.remote)
                            for (unsigned i = 0; i < frame.length; ++i)
                                frame.data[i] = message.data[i];
                    }
                } else {
                    result = external_[bus - 1].receive(frame, available);
                }
                if (result == ESP_ERR_INVALID_SIZE) {
                    ++status_[bus].invalid_frames;
                    continue;
                }
                if (result != ESP_OK) {
                    record_error(bus, result);
                    break;
                }
                if (!available)
                    break;
                frame.timestamp_us = esp_timer_get_time();
                parking_guard_.observe(frame);
                ring_.push(frame);
                ++status_[bus].received;
            }
        }
        if (!diagnostics || !status_[bus].active)
            continue;
        if (bus == 0) {
            twai_status_info_t info{};
            const esp_err_t result = twai_get_status_info(&info);
            if (result != ESP_OK) {
                record_error(bus, result);
                continue;
            }
            status_[bus].rx_overruns = info.rx_missed_count + info.rx_overrun_count;
            status_[bus].controller_errors = info.bus_error_count;
        } else {
            uint8_t flags = 0;
            const esp_err_t result = external_[bus - 1].diagnostics(flags);
            if (result != ESP_OK) {
                record_error(bus, result);
                continue;
            }
            if (flags & 0x40)
                ++status_[bus].rx_overruns;
            if (flags & 0x80)
                ++status_[bus].rx_overruns;
            status_[bus].controller_errors = flags & 0x3f; // EFLG snapshot, not a counter.
        }
    }
}
} // namespace trican
