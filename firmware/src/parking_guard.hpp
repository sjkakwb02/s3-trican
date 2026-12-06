#pragma once
#include "model.hpp"
#include <cstdint>

namespace trican {
// Passive experimental profile, from the MIT opendbc DI_state definition.
// It never authorizes transmission or changes any vehicle setting.
inline constexpr char parking_profile[] = "tesla-model3-party-di-state-v1";
inline constexpr int64_t parking_timeout_us = 1'000'000;
enum class ParkingReason {
    Unconfigured,
    NoData,
    Stale,
    InvalidFrame,
    CounterGap,
    DuplicateCounter,
    UnknownState,
    ReleasePending,
    Parking,
    Clear
};
struct ParkingSnapshot {
    int source_bus = -1;
    int raw_state = -1;
    bool fresh = false;
    bool pause_requested = true;
    bool mapping_validated = false;
    bool checksum_verified = false;
    int64_t age_ms = -1;
    uint64_t observations = 0, rejected = 0, duplicate_counters = 0;
    ParkingReason reason = ParkingReason::Unconfigured;
};
inline const char *parking_reason_name(ParkingReason reason) {
    switch (reason) {
    case ParkingReason::Unconfigured:
        return "unconfigured";
    case ParkingReason::NoData:
        return "no_data";
    case ParkingReason::Stale:
        return "stale";
    case ParkingReason::InvalidFrame:
        return "invalid_frame";
    case ParkingReason::CounterGap:
        return "counter_gap";
    case ParkingReason::DuplicateCounter:
        return "duplicate_counter";
    case ParkingReason::UnknownState:
        return "unknown_state";
    case ParkingReason::ReleasePending:
        return "release_pending";
    case ParkingReason::Parking:
        return "parking";
    case ParkingReason::Clear:
        return "clear";
    }
    return "unknown_state";
}
class ParkingGuard {
  public:
    void configure(int bus) {
        *this = ParkingGuard{};
        source_bus_ = bus >= 0 && bus < static_cast<int>(channel_count) ? bus : -1;
        reason_ = source_bus_ < 0 ? ParkingReason::Unconfigured : ParkingReason::NoData;
    }
    void observe(const Frame &frame) {
        if (source_bus_ < 0 || frame.bus != source_bus_ || frame.id != 646)
            return;
        if (frame.extended || frame.remote || frame.length != 8 || frame.timestamp_us < 0) {
            invalidate(ParkingReason::InvalidFrame);
            return;
        }
        if (seen_ && frame.timestamp_us <= last_us_) {
            invalidate(ParkingReason::InvalidFrame);
            return;
        }
        const uint8_t counter = frame.data[1] & 0x0f;
        const bool stale = seen_ && frame.timestamp_us - last_us_ > parking_timeout_us;
        if (seen_ && !stale && counter == counter_) {
            // Replays/duplicates cannot refresh freshness or release the guard.
            ++duplicate_counters_;
            invalidate(ParkingReason::DuplicateCounter);
            return;
        }
        const bool gap = seen_ && !stale && counter != ((counter_ + 1) & 0x0f);
        if (stale) {
            clear_samples_ = 0;
            pause_ = true;
        }
        seen_ = true;
        last_us_ = frame.timestamp_us;
        counter_ = counter;
        raw_state_ = (frame.data[3] >> 1) & 0x0f;
        ++observations_;
        // DBC states 2/3/5/7/9 cover starting, active, paused, resumed and self-park start.
        const bool parking = raw_state_ == 2 || raw_state_ == 3 || raw_state_ == 5 ||
                             raw_state_ == 7 || raw_state_ == 9;
        if (parking) {
            clear_samples_ = 0;
            pause_ = true;
            reason_ = ParkingReason::Parking;
        } else if (gap) {
            invalidate(ParkingReason::CounterGap);
        } else if (raw_state_ > 9) {
            invalidate(ParkingReason::UnknownState);
        } else {
            // Three progressing observations prevent a lone clear sample from releasing a pause.
            if (clear_samples_ < 3)
                ++clear_samples_;
            pause_ = clear_samples_ < 3;
            reason_ = pause_ ? ParkingReason::ReleasePending : ParkingReason::Clear;
        }
    }
    ParkingSnapshot snapshot(int64_t now_us) const {
        ParkingSnapshot result;
        result.source_bus = source_bus_;
        result.raw_state = raw_state_;
        result.observations = observations_;
        result.rejected = rejected_;
        result.duplicate_counters = duplicate_counters_;
        result.reason = reason_;
        result.pause_requested = pause_;
        if (seen_ && now_us >= last_us_) {
            result.age_ms = (now_us - last_us_) / 1000;
            result.fresh = now_us - last_us_ <= parking_timeout_us;
        }
        if (seen_ && !result.fresh) {
            result.pause_requested = true;
            result.reason = ParkingReason::Stale;
        }
        return result;
    }

  private:
    void invalidate(ParkingReason reason) {
        ++rejected_;
        clear_samples_ = 0;
        pause_ = true;
        reason_ = reason;
    }
    int source_bus_ = -1, raw_state_ = -1;
    bool seen_ = false, pause_ = true;
    uint8_t counter_ = 0, clear_samples_ = 0;
    int64_t last_us_ = 0;
    uint64_t observations_ = 0, rejected_ = 0, duplicate_counters_ = 0;
    ParkingReason reason_ = ParkingReason::Unconfigured;
};
} // namespace trican
