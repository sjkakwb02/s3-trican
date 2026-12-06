# Device API v1 / 设备接口

Base: `http://192.168.4.1`. Every `/api/v1/*` request requires `Authorization: Bearer <48-character token>`. Public webpage contains no credentials. No CORS permissions. Token is separate from Wi-Fi password and is never returned by an API. Pairing reset/credential rotation are future work.

## Status / 状态

`GET /api/v1/status`: `api_version`, `board=s3-trican-rev-a`, `version`, random per-boot `boot_id`, `tx_supported=false`, `paused`, `uptime_ms`, `free_heap`, `newest_sequence`, `ring_overwritten`, `channels`.

Each channel: `bus`, `enabled`, `bitrate`, `active`, `mode=listen_only`, `received`, `rx_overruns`, `io_errors`, `invalid_frames`, `controller_errors`, `last_error`. `enabled` is desired state; `active` is actual initialization success. Last error is an ESP-IDF error code. CAN0 controller errors are the TWAI error count; CAN1/2 expose low six EFLG bits. TWAI hardware counters reset on controller restart; software counts last until reboot. External overflow counters count observed flags, not lost messages.

## Configuration / 配置

`PUT /api/v1/config`, JSON, full replacement:

```json
{"channels":[{"bus":0,"enabled":true,"bitrate":500000},{"bus":1,"enabled":false,"bitrate":500000},{"bus":2,"enabled":false,"bitrate":500000}]}
```

Requires all three distinct IDs. Rejects unknown fields, duplicate buses, fractional/unsupported bitrates and non-boolean enabled values. Rates: 125000/250000/500000/1000000. Maximum body 1023 bytes. Invalid request=400, invalid token=401, NVS failure=500 without applying changes. Valid settings are persisted, channels restart (capture gap), and response uses status schema. Inspect each channel's active/last_error even after HTTP 200. Do not poll by repeatedly rewriting settings.

## Capture / 采集

`GET /api/v1/frames?after=0`: up to 64 records, `boot_id`, `missed`, `next_after`. Pass next_after as next cursor; reset cursor on boot_id change. Missed counts ring records evicted before your cursor, separately from controller overrun. Lifetime ring_overwritten is not necessarily client data loss.

Records: decimal-string `sequence`/`timestamp_us`, integer `bus`/`id`/`dlc`, boolean `extended`/`remote`, uppercase hex `data`. Remote frames retain DLC and return empty data. All potentially large sequence/count values use decimal strings. Timestamp is host arrival time, not synchronized wire time. Ring is volatile.

## Local OTA / 本地 OTA

`POST /api/v1/ota`: raw application binary, Content-Length required. Headers: `X-Board-Model: s3-trican-rev-a`, `X-Firmware-SHA256: <64 hex digits>`, Authorization.

Size 1KiB–6MiB; total deadline 120s. Capture pauses and STB stays high. Writes inactive slot, verifies hash/ESP image and embedded project name (`s3-trican-rev-a`), then selects boot partition. Failure resumes capture and retains old boot selection. Success returns plain text and schedules reboot. ESP-IDF rejects a new upload during pending startup validation (first 30 seconds after OTA).

Hash/model headers are not signatures. Downgrades are not prevented. HTTPS hosting, signed metadata/images and trust-key provisioning remain unimplemented. No endpoint transmits CAN frames, bridges buses, controls driving features or changes driver monitoring.

## Passive parking observations (0.2.0)

`GET /api/v1/status` adds `tx_blocked=true` and the `parking_guard` object. `PUT /api/v1/parking-guard` selects the passive source with exactly `{"source_bus":-1}` (unconfigured) or 0/1/2. All API authentication rules still apply. See [passive-parking-guard.md](passive-parking-guard.md) for decision rules and validation limits. `pause_requested=false` never grants permission to send; current firmware has no transmit path.
