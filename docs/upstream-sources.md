# Upstream source record / 上游来源记录

Downloaded 2026-12-06 into a temporary research directory. Full upstream checkouts are not vendored. Inspected commits:

| Project | Commit | License | Use |
| --- | --- | --- | --- |
| [autowp/arduino-mcp2515](https://github.com/autowp/arduino-mcp2515) | `737f0d536770dc7182bc18e0168f38a810f710a8` | MIT | Adapted 16MHz timings, register setup, receive decoding. Arduino transport replaced by receive-only ESP-IDF code. |
| [Xinyuan-LilyGO/T-2Can](https://github.com/Xinyuan-LilyGO/T-2Can) | `b0ded818efa67fb55cdfb7ff12df5d52d895ebce` | MIT | TX7/RX6, SPI12/11/13 and CS10/INT8 reference. Upstream GPIO9 reset and 40MHz CAN-FD settings were not copied. Current board uses RESET16/18 and LED9. |
| [idf-can-bus/mcp25xxx-multi-idf-can](https://github.com/idf-can-bus/mcp25xxx-multi-idf-can) | `0e02b2001b3990608e406fb4f0efdb0f94e50e4e` | MIT | Architecture reference: multiple instances, CS/INT and event-driven reception. Complete driver not copied. Upstream MCP25625 testing does not establish XL2515 compatibility. |

MIT notices: `firmware/third_party/`. Adapted files retain attribution. Native ESP-IDF components and PlatformIO build packages retain their own upstream licenses.

The Android Gradle wrapper/scripts are from [Gradle v8.9.0](https://github.com/gradle/gradle/tree/v8.9.0), with license at `android/gradle/LICENSE-Gradle.txt`. The Gradle distribution SHA256 is pinned in wrapper properties. Wrapper JAR SHA256: `498495120a03b9a6ab5d155f5de3c8f0d986a449153702fb80fc80e134484f17`.

[hypery11/flipper-tesla-fsd](https://github.com/hypery11/flipper-tesla-fsd) remains a historical hardware/application reference. No code from that GPL-3.0-or-later project is incorporated. Driver-monitoring bypass, feature authorization changes and driving-control messages are excluded.

Original firmware/android/tools software: MIT, see root `CODE_LICENSE.txt`. This does not relicense third-party files, datasheets or hardware artifacts.

## Passive parking observation added in 0.2.0

[commaai/opendbc](https://github.com/commaai/opendbc), commit `7ee5b97b6e8b6d456c2c257bf55ec481d99de42c`: MIT. A minimal DI_state/DI_autoparkState/counter/checksum-layout excerpt is included in `firmware/third_party/opendbc-di-state.dbc`, with the original MIT license alongside it. Our passive state/freshness/duplicate detection is independently implemented; there is no vehicle transmit/control code. Refer to [scope and limitations](passive-parking-guard.md).

Tesla reference license/status rechecked at main commit `a0aa1ec347a9057d04d8f740923ea4d0b49b2556`: GPL-3.0-or-later. Nag Killer, Continuous AP and the upstream Autopark implementation were not copied or linked. Documentation of upstream features is not an implementation or compatibility guarantee.
