#pragma once
#include "driver/spi_master.h"
#include "esp_err.h"
#include "model.hpp"

namespace trican {
// MCP2515-compatible subset. XL2515 compatibility still requires bench validation.
// No transmit operation is exposed by this driver.
class Xl2515 {
  public:
    esp_err_t attach(int index);
    esp_err_t start_listening(uint32_t bitrate);
    esp_err_t receive(Frame &frame, bool &available);
    esp_err_t diagnostics(uint8_t &flags);
    esp_err_t sleep();

  private:
    spi_device_handle_t device_ = nullptr;
    esp_err_t transfer(const uint8_t *tx, uint8_t *rx, size_t length);
    esp_err_t read(uint8_t address, uint8_t *data, size_t length);
    esp_err_t write(uint8_t address, const uint8_t *data, size_t length);
    esp_err_t modify(uint8_t address, uint8_t mask, uint8_t value);
    esp_err_t mode(uint8_t requested);
};
} // namespace trican
