#pragma once
#include <array>
#include <cstdint>

namespace trican {
inline constexpr unsigned channel_count = 3;
inline constexpr unsigned ring_capacity = 256;
struct ChannelConfig {
    bool enabled = false;
    uint32_t bitrate = 500000;
};
using Config = std::array<ChannelConfig, channel_count>;
inline bool valid_bitrate(uint32_t rate) {
    return rate == 125000 || rate == 250000 || rate == 500000 || rate == 1000000;
}
struct Frame {
    uint64_t sequence = 0;
    int64_t timestamp_us = 0; // Arrival at host, not a wire timestamp.
    uint32_t id = 0;
    uint8_t bus = 0, length = 0;
    bool extended = false, remote = false;
    std::array<uint8_t, 8> data{};
};
struct ChannelStatus {
    bool active = false;
    uint64_t received = 0;
    uint32_t rx_overruns = 0, io_errors = 0, invalid_frames = 0;
    uint32_t controller_errors = 0;
    int last_error = 0;
};
struct Snapshot {
    Config config{};
    std::array<ChannelStatus, channel_count> channels{};
    uint64_t newest_sequence = 0, overwritten = 0;
    bool paused = false;
};
// Caller provides storage, avoiding large objects on FreeRTOS task stacks.
class FrameRing {
  public:
    void push(Frame frame) {
        frame.sequence = ++newest_;
        frames_[(newest_ - 1) % ring_capacity] = frame;
    }
    unsigned read_after(uint64_t after, Frame *out, unsigned limit, uint64_t &missed) const {
        const uint64_t oldest = newest_ > ring_capacity ? newest_ - ring_capacity + 1 : 1;
        const uint64_t requested = after >= newest_ ? newest_ + 1 : after + 1;
        const uint64_t first = requested < oldest ? oldest : requested;
        missed = requested < oldest ? oldest - requested : 0;
        unsigned count = 0;
        for (uint64_t seq = first; seq <= newest_ && count < limit; ++seq)
            out[count++] = frames_[(seq - 1) % ring_capacity];
        return count;
    }
    uint64_t newest() const { return newest_; }
    uint64_t overwritten() const { return newest_ > ring_capacity ? newest_ - ring_capacity : 0; }

  private:
    std::array<Frame, ring_capacity> frames_{};
    uint64_t newest_ = 0;
};
} // namespace trican
