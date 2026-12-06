#pragma once
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "model.hpp"
#include "parking_guard.hpp"
#include "xl2515.hpp"

namespace trican {
class CanService {
  public:
    esp_err_t initialize();
    void apply(const Config &config);
    void pause(bool paused);
    void snapshot(Snapshot &snapshot);
    void configure_parking_guard(int source_bus);
    ParkingSnapshot parking_snapshot();
    unsigned frames(uint64_t after, Frame *out, unsigned limit, uint64_t &missed);

  private:
    static void task_entry(void *self);
    static void interrupt_entry(void *self);
    void poll();
    void stop_locked();
    void start_locked();
    void record_error(unsigned bus, esp_err_t error);
    SemaphoreHandle_t mutex_ = nullptr;
    TaskHandle_t task_ = nullptr;
    Config config_{};
    std::array<ChannelStatus, channel_count> status_{};
    Xl2515 external_[2];
    FrameRing ring_;
    ParkingGuard parking_guard_;
    bool paused_ = false, twai_installed_ = false;
    int64_t last_diagnostics_us_ = 0;
};
} // namespace trican
