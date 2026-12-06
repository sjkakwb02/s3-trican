#include "frame_decode.hpp"
#include "model.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    using namespace trican;
    FrameRing ring;
    Frame output[64]{};
    uint64_t missed = 99;
    assert(ring.read_after(0, output, 64, missed) == 0 && missed == 0);
    for (unsigned i = 1; i <= 300; ++i) {
        Frame frame{};
        frame.id = i;
        frame.bus = i % 3;
        ring.push(frame);
    }
    assert(ring.newest() == 300 && ring.overwritten() == 44);
    assert(ring.read_after(0, output, 64, missed) == 64 && missed == 44);
    assert(output[0].sequence == 45 && output[63].sequence == 108);
    assert(output[0].id == 45 && output[0].bus == 0);
    assert(ring.read_after(108, output, 64, missed) == 64 && missed == 0);
    assert(output[0].sequence == 109 && output[63].sequence == 172);
    assert(ring.read_after(299, output, 64, missed) == 1 && output[0].sequence == 300);
    assert(ring.read_after(300, output, 64, missed) == 0 && missed == 0);
    assert(ring.read_after(UINT64_MAX, output, 64, missed) == 0 && missed == 0);
    assert(ring.read_after(0, output, 0, missed) == 0 && missed == 44);
    for (auto rate : {125000u, 250000u, 500000u, 1000000u})
        assert(valid_bitrate(rate));
    for (auto rate : {0u, 100000u, 500001u, UINT32_MAX})
        assert(!valid_bitrate(rate));
    for (const auto &channel : Config{})
        assert(!channel.enabled && channel.bitrate == 500000);
    Frame decoded{};
    uint8_t raw[14]{};
    raw[1] = 0xff;
    raw[2] = 0xe0;
    raw[5] = 8;
    for (unsigned i = 0; i < 8; ++i)
        raw[i + 6] = i + 1;
    assert(decode_rx_buffer(raw, decoded));
    assert(decoded.id == 0x7ff && !decoded.extended && !decoded.remote && decoded.length == 8);
    assert(decoded.data[0] == 1 && decoded.data[7] == 8);
    raw[2] = 0xeb;
    raw[3] = 0xff;
    raw[4] = 0xff;
    assert(decode_rx_buffer(raw, decoded) && decoded.id == 0x1fffffff && decoded.extended);
    raw[0] = 0x08;
    assert(decode_rx_buffer(raw, decoded) && decoded.remote);
    for (auto byte : decoded.data)
        assert(byte == 0);
    raw[5] = 9;
    assert(!decode_rx_buffer(raw, decoded));
    raw[5] = 0;
    assert(decode_rx_buffer(raw, decoded) && decoded.length == 0);
    std::cout << "model_test: PASS\n";
}
