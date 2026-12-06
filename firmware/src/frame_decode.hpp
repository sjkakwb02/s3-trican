// Adapted from autowp/arduino-mcp2515 (MIT), see firmware/third_party.
// Copyright (c) 2013 Seeed Technology Inc.; Copyright (c) 2016 Dmitry.
#pragma once
#include "model.hpp"
#include <cstring>

namespace trican {
// RXBnCTRL, SIDH, SIDL, EID8, EID0, DLC, D0..D7. Invalid DLC is not truncated.
inline bool decode_rx_buffer(const uint8_t (&raw)[14], Frame &frame) {
    frame.extended = (raw[2] & 0x08) != 0;
    frame.remote = (raw[0] & 0x08) != 0;
    frame.id = (static_cast<uint32_t>(raw[1]) << 3) | (raw[2] >> 5);
    if (frame.extended)
        frame.id = (frame.id << 18) | (static_cast<uint32_t>(raw[2] & 3) << 16) |
                   (static_cast<uint32_t>(raw[3]) << 8) | raw[4];
    frame.length = raw[5] & 0x0f;
    frame.data.fill(0);
    if (frame.length > 8)
        return false;
    if (!frame.remote)
        std::memcpy(frame.data.data(), raw + 6, frame.length);
    return true;
}
} // namespace trican
