# Passive parking guard / 被动泊车保护判定

Version 0.2.0 adds an independent, passive observation/decision module. It does not implement Nag Killer, Continuous AP, parking activation, automatic steering engagement or any CAN transmit path. It does not unlock Autopark. Current firmware always reports `tx_supported=false`, `tx_blocked=true`.

新增的是接收侧泊车状态观测及“请求暂停发送”判定。因为本项目没有发送通路，当前不存在可被此模块暂停的实际 CAN 发送任务。`pause_requested=false` 只表示本次观测未要求暂停，不是允许发送、更不是车辆安全认证。车辆泊车时 CAN 采集持续进行，不调用用于 OTA 的采集暂停函数。

## Source and scope / 来源与范围

Read-only signal layout from MIT [commaai/opendbc](https://github.com/commaai/opendbc/blob/7ee5b97b6e8b6d456c2c257bf55ec481d99de42c/opendbc/dbc/tesla_model3_party.dbc), commit `7ee5b97b6e8b6d456c2c257bf55ec481d99de42c`. The minimal DBC excerpt and original license are retained in `firmware/third_party/`. The finite-state/freshness decision code is independently written under MIT.

The GPL-3.0-or-later Tesla project's `Autopark pause` was reviewed for purpose, but its implementation is not incorporated. This implementation observes `DI_autoparkState`; it does not reproduce that project's DAS/speed-based heuristic. Neither mapping nor behavior is validated on the user's 2023 HW3 vehicle / 2026.26.300.12. No automatic HW/firmware detection is claimed. Frame payload checksum verification is not implemented; the counter/freshness checks do not replace it. For this reason the observation is explicitly marked `mapping_validated=false`, `checksum_verified=false` and never grants transmission permission.

## Rules / 判定

- Unconfigured source, missing/stale data, malformed target frames, unsupported states, counter duplicates/gaps and clock regression request a pause.
- The default source is unconfigured (`-1`); no vehicle bus is guessed. Configured source accepts only standard, non-RTR, eight-byte DI_state frames from that bus. Identical IDs on other buses are ignored.
- Starting, active, paused, resumed and self-park-started states immediately request a pause. A paused maneuver is still protected.
- Three consecutive progressing non-parking observations are required to release the diagnostic pause request. Counter rollover is accepted; duplicates cannot refresh freshness or release the request. Timeout is one second.
- Source changes, channel restart/OTA and source-controller errors invalidate prior observations. Sampling/capture continues through a parking episode. Reception overruns can cause counter gaps, which return to a conservative pause request.

## API / 接口

Authenticated `GET /api/v1/status` adds `tx_blocked=true` and `parking_guard`: `profile`, `source_bus`, `raw_state`, `fresh`, `pause_requested`, `reason`, `age_ms`, `mapping_validated`, `checksum_verified`, and decimal-string counters `observations`, `rejected`, `duplicate_counters`.

Authenticated `PUT /api/v1/parking-guard` accepts exactly `{"source_bus": -1}` or source 0/1/2. This changes only the observation source, persists separately from channel settings and immediately resets old observations. It does not enable a channel, disable a safety interlock, activate a vehicle feature or authorize transmission. The local webpage provides source selection; the Kotlin transport includes typed status and source-selection methods, while the Android screen shows observation status. Android remains uncompiled.

## Offline checks / 离线检查

`firmware/tests/parking_guard_test.cpp` covers default/unknown, wrong ID/bus, release debounce, all maneuver states, reserved/SNA values, counter rollover/duplicates/gaps, staleness, source reset, malformed frames and regressing timestamps. These tests run on synthetic frames only. No board connection, replay to a vehicle, hardware debugging or vehicle test was performed.

Source commit `81db48f030af71e061af27eac4add5f61688dea8` passed [ESP32-S3 CI build and offline checks](https://github.com/sjkakwb02/s3-trican/actions/runs/47646695246). Android was not compiled.
