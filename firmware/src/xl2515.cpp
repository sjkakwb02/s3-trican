// Register setup, bit timings and frame decoding adapted from autowp/arduino-mcp2515.
// Copyright (c) 2013 Seeed Technology Inc.; Copyright (c) 2016 Dmitry.
// MIT license: ../third_party/autowp-mcp2515-LICENSE.txt
#include "xl2515.hpp"
#include "board.hpp"
#include "frame_decode.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstring>

namespace trican {
namespace {
constexpr uint8_t canstat = 0x0e, canctrl = 0x0f, canintf = 0x2c, eflg = 0x2d;
}
esp_err_t Xl2515::attach(int index) {
    spi_device_interface_config_t config{};
    config.clock_speed_hz = board::spi_hz;
    config.mode = 0;
    config.spics_io_num = board::chip_select[index];
    config.queue_size = 1;
    return spi_bus_add_device(SPI2_HOST, &config, &device_);
}
esp_err_t Xl2515::transfer(const uint8_t *tx, uint8_t *rx, size_t length) {
    if (!device_)
        return ESP_ERR_INVALID_STATE;
    spi_transaction_t transaction{};
    transaction.length = length * 8;
    transaction.tx_buffer = tx;
    transaction.rx_buffer = rx;
    return spi_device_polling_transmit(device_, &transaction);
}
esp_err_t Xl2515::read(uint8_t address, uint8_t *data, size_t length) {
    if (length > 30)
        return ESP_ERR_INVALID_SIZE;
    uint8_t tx[32]{0x03, address}, rx[32]{};
    const esp_err_t result = transfer(tx, rx, length + 2);
    if (result == ESP_OK)
        std::memcpy(data, rx + 2, length);
    return result;
}
esp_err_t Xl2515::write(uint8_t address, const uint8_t *data, size_t length) {
    if (length > 30)
        return ESP_ERR_INVALID_SIZE;
    uint8_t tx[32]{0x02, address};
    std::memcpy(tx + 2, data, length);
    return transfer(tx, nullptr, length + 2);
}
esp_err_t Xl2515::modify(uint8_t address, uint8_t mask, uint8_t value) {
    const uint8_t command[]{0x05, address, mask, value};
    return transfer(command, nullptr, sizeof(command));
}
esp_err_t Xl2515::mode(uint8_t requested) {
    esp_err_t result = modify(canctrl, 0xe0, requested);
    if (result != ESP_OK)
        return result;
    for (int attempt = 0; attempt < 30; ++attempt) {
        uint8_t state = 0;
        result = read(canstat, &state, 1);
        if (result != ESP_OK)
            return result;
        if ((state & 0xe0) == requested)
            return ESP_OK;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    return ESP_ERR_TIMEOUT;
}
esp_err_t Xl2515::start_listening(uint32_t bitrate) {
    uint8_t timing[3]{}; // CNF3, CNF2, CNF1; 16 MHz oscillator only.
    switch (bitrate) {
    case 125000:
        timing[0] = 0x86;
        timing[1] = 0xf0;
        timing[2] = 0x03;
        break;
    case 250000:
        timing[0] = 0x85;
        timing[1] = 0xf1;
        timing[2] = 0x41;
        break;
    case 500000:
        timing[0] = 0x86;
        timing[1] = 0xf0;
        timing[2] = 0x00;
        break;
    case 1000000:
        timing[0] = 0x82;
        timing[1] = 0xd0;
        timing[2] = 0x00;
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t reset = 0xc0;
    esp_err_t result = transfer(&reset, nullptr, 1);
    if (result != ESP_OK)
        return result;
    vTaskDelay(pdMS_TO_TICKS(10));
    result = mode(0x80); // Configuration; transceiver remains in standby.
    if (result != ESP_OK)
        return result;
    result = write(0x28, timing, sizeof(timing));
    if (result != ESP_OK)
        return result;
    uint8_t verified[3]{};
    result = read(0x28, verified, sizeof(verified));
    if (result != ESP_OK)
        return result;
    if (std::memcmp(timing, verified, sizeof(timing)) != 0)
        return ESP_ERR_INVALID_RESPONSE;
    const uint8_t zero[4]{};
    // Zero acceptance masks: accept valid standard and extended frames.
    for (uint8_t address : {0x20, 0x24}) {
        result = write(address, zero, sizeof(zero));
        if (result != ESP_OK)
            return result;
    }
    const uint8_t rollover = 0x04;
    if ((result = write(0x60, &rollover, 1)) != ESP_OK)
        return result;
    if ((result = write(0x70, zero, 1)) != ESP_OK)
        return result;
    if ((result = write(canintf, zero, 1)) != ESP_OK)
        return result;
    const uint8_t interrupts = 0x23; // RX0, RX1, error.
    if ((result = write(0x2b, &interrupts, 1)) != ESP_OK)
        return result;
    return mode(0x60); // Listen only: never ACK and never transmit.
}
esp_err_t Xl2515::receive(Frame &frame, bool &available) {
    available = false;
    uint8_t pending = 0;
    esp_err_t result = read(canintf, &pending, 1);
    if (result != ESP_OK || !(pending & 0x03))
        return result;
    const uint8_t index = (pending & 0x01) ? 0 : 1;
    const uint8_t base = index ? 0x70 : 0x60;
    uint8_t raw[14]{}; // RXBnCTRL followed by ID, DLC, data.
    result = read(base, raw, sizeof(raw));
    if (result != ESP_OK)
        return result;
    result = modify(canintf, 1 << index, 0);
    if (result != ESP_OK)
        return result;
    if (!decode_rx_buffer(raw, frame))
        return ESP_ERR_INVALID_SIZE;
    available = true;
    return ESP_OK;
}
esp_err_t Xl2515::diagnostics(uint8_t &flags) {
    esp_err_t result = read(eflg, &flags, 1);
    if (result == ESP_OK && (flags & 0xc0))
        result = modify(eflg, 0xc0, 0);
    if (result == ESP_OK)
        result = modify(canintf, 0xa0, 0);
    return result;
}
esp_err_t Xl2515::sleep() {
    return mode(0x20);
}
} // namespace trican
