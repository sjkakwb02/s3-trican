#include "parking_guard.hpp"
#include <cassert>
#include <iostream>

using namespace trican;
Frame sample(unsigned state, unsigned counter, int64_t time, unsigned bus = 1) {
    Frame frame{};
    frame.bus = bus;
    frame.id = 646;
    frame.length = 8;
    frame.timestamp_us = time;
    frame.data[1] = counter & 15;
    frame.data[3] = (state & 15) << 1;
    return frame;
}
void clear(ParkingGuard &guard, unsigned first_counter = 0, int64_t start = 10) {
    for (unsigned i = 0; i < 3; ++i)
        guard.observe(sample(1, first_counter + i, start + i));
    assert(!guard.snapshot(start + 2).pause_requested);
}
int main() {
    ParkingGuard guard;
    assert(guard.snapshot(0).reason == ParkingReason::Unconfigured);
    guard.configure(1);
    assert(guard.snapshot(0).pause_requested && guard.snapshot(0).reason == ParkingReason::NoData);
    guard.observe(sample(1, 0, 10, 0));
    assert(guard.snapshot(10).observations == 0); // Same ID on another bus is unrelated.
    auto wrong_id = sample(1, 0, 10);
    wrong_id.id = 647;
    guard.observe(wrong_id);
    assert(guard.snapshot(10).observations == 0);
    guard.observe(sample(1, 0, 10));
    guard.observe(sample(1, 1, 20));
    assert(guard.snapshot(20).pause_requested);
    guard.observe(sample(1, 2, 30));
    assert(!guard.snapshot(30).pause_requested);
    assert(guard.snapshot(30).fresh && !guard.snapshot(30).mapping_validated);
    assert(!guard.snapshot(30).checksum_verified);
    for (unsigned state : {2u, 3u, 5u, 7u, 9u}) {
        guard.configure(1);
        clear(guard);
        guard.observe(sample(state, 3, 40));
        assert(guard.snapshot(40).pause_requested);
        assert(guard.snapshot(40).reason == ParkingReason::Parking);
        guard.observe(sample(4, 4, 50));
        guard.observe(sample(4, 5, 60));
        assert(guard.snapshot(60).pause_requested);
        guard.observe(sample(4, 6, 70));
        assert(!guard.snapshot(70).pause_requested);
    }
    for (unsigned state = 10; state <= 15; ++state) {
        guard.configure(1);
        clear(guard);
        guard.observe(sample(state, 3, 40));
        assert(guard.snapshot(40).pause_requested);
        assert(guard.snapshot(40).reason == ParkingReason::UnknownState);
    }
    guard.configure(1);
    clear(guard, 14); // Counter wraps 14,15,0.
    guard.observe(sample(1, 0, 40));
    assert(guard.snapshot(40).pause_requested);
    assert(guard.snapshot(40).reason == ParkingReason::DuplicateCounter);
    assert(guard.snapshot(40).duplicate_counters == 1);
    assert(guard.snapshot(40).age_ms == 0); // Last accepted sample stays at 12 us.
    guard.observe(sample(1, 1, 50));
    guard.observe(sample(1, 2, 60));
    assert(guard.snapshot(60).pause_requested);
    guard.observe(sample(1, 3, 70));
    assert(!guard.snapshot(70).pause_requested);
    guard.observe(sample(1, 8, 80));
    assert(guard.snapshot(80).reason == ParkingReason::CounterGap);
    assert(guard.snapshot(80).pause_requested);
    guard.configure(1);
    clear(guard);
    assert(guard.snapshot(12 + parking_timeout_us).fresh);
    assert(guard.snapshot(13 + parking_timeout_us).pause_requested);
    assert(guard.snapshot(13 + parking_timeout_us).reason == ParkingReason::Stale);
    guard.observe(sample(1, 2, 14 + parking_timeout_us)); // Rebaseline after silence.
    assert(guard.snapshot(14 + parking_timeout_us).pause_requested);
    for (unsigned kind = 0; kind < 4; ++kind) {
        guard.configure(1);
        clear(guard);
        Frame frame = sample(1, 3, 40);
        if (kind == 0)
            frame.extended = true;
        if (kind == 1)
            frame.remote = true;
        if (kind == 2)
            frame.length = 4;
        if (kind == 3)
            frame.timestamp_us = 11;
        guard.observe(frame);
        assert(guard.snapshot(40).pause_requested);
        assert(guard.snapshot(40).reason == ParkingReason::InvalidFrame);
    }
    guard.configure(1);
    clear(guard);
    assert(guard.snapshot(0).pause_requested); // Clock regression fails closed.
    guard.configure(2); // Source/config reset discards prior clear observations.
    assert(guard.snapshot(100).reason == ParkingReason::NoData);
    assert(guard.snapshot(100).pause_requested);
    guard.configure(7);
    assert(guard.snapshot(100).reason == ParkingReason::Unconfigured);
    std::cout << "parking_guard_test: PASS\n";
}
