#pragma once
#include "driver/gpio.h"
#include <array>

namespace board {
inline constexpr char model[] = "s3-trican-rev-a";
inline constexpr gpio_num_t can_tx = GPIO_NUM_7;
inline constexpr gpio_num_t can_rx = GPIO_NUM_6;
inline constexpr gpio_num_t spi_sck = GPIO_NUM_12;
inline constexpr gpio_num_t spi_mosi = GPIO_NUM_11;
inline constexpr gpio_num_t spi_miso = GPIO_NUM_13;
inline constexpr std::array<gpio_num_t, 3> standby{GPIO_NUM_4, GPIO_NUM_5, GPIO_NUM_17};
inline constexpr std::array<gpio_num_t, 2> chip_select{GPIO_NUM_10, GPIO_NUM_14};
inline constexpr std::array<gpio_num_t, 2> interrupt{GPIO_NUM_8, GPIO_NUM_21};
inline constexpr std::array<gpio_num_t, 2> reset{GPIO_NUM_16, GPIO_NUM_18};
inline constexpr unsigned spi_hz = 4'000'000;
inline constexpr unsigned crystal_hz = 16'000'000;
// GPIO9 (status LED), GPIO15 (spare MODE) and USB GPIO19/20 are reserved.
// PSRAM is not required for capture: the bounded ring lives in internal RAM.
} // namespace board
