# Implementation status / 实现状态

Date: 2026-12-06. Initial software foundation, not a validated vehicle product.

Implemented: three receive-only channels, hardware-matched GPIOs, external SPI controller mode/timing verification, IRQ wakeups, bounded capture buffer, error statistics, NVS settings, WPA2 AP, authenticated API/local webpage, dual-slot local OTA with rollback configuration. Kotlin Android source contains typed transport/status/configuration UI and a future firmware-release interface; Android compilation is deliberately deferred.

Host C++ tests: passed on Windows using GCC, C++17, `-Wall -Wextra -Werror`. Covers empty ring, wrap/overwrite, pagination, stale/future cursors, independent bus IDs, rate validation and standard/extended/RTR/invalid-DLC decoding. `git diff --check` checked. Cross-compilation is pending installation/CI at this point; this file will be updated with observed results.

No hardware flashing, XL2515 register compatibility test, CAN traffic test, Android build or vehicle test has been performed. No production firmware release has been published. Power-input/protection issues from the schematic review remain unresolved. BOOT/reset/spare MODE design is excluded from this software review at the user's request.

## Required bench validation / 后续台架验证

1. Confirm regulated rails and power selection before flashing. First boot must hold all STB high. Verify the API reports three disabled channels and no bus activity.
2. Enable one channel at a time against an independent CAN source and analyzer, with separate active receivers providing ACK. Verify no ACK or dominant transmit from S3TriCAN, including startup, reset and error paths.
3. Probe each XL2515 at 3.3V, 16MHz oscillator, 4MHz SPI. Verify mode/CNF readback, both RX buffers, rollover, standard/extended/RTR frames and overrun flags. Failure must leave its STB high.
4. Test simultaneous traffic at each supported rate, Wi-Fi connected/disconnected, maximum expected bus load and client polling delays. Observe controller overruns and ring missed counts separately. Two-buffer XL2515 reception is not guaranteed lossless.
5. Test authentication rejection, invalid config rejection, NVS persistence, and power interruption during settings changes.
6. On a recoverable bench board, test truncated/corrupt/wrong-project images, upload interruption and power loss at multiple OTA phases. Verify old slot retained on rejection and rollback after a reset before startup confirmation. Existing rollback is a startup service gate, not complete hardware self-test.
7. Later compile/lint Android and test device AP access while mobile data remains on; verify no credentials persist after Activity recreation.

## Deferred / 未实现

Signed OTA and public release website, credential rotation, TLS on device, anti-downgrade, Bluetooth, background mobile capture, PSRAM buffering, acceptance-filter UI, status LED behavior and long-duration sleep/current optimization. No transmit/bridge or vehicle driving-feature modifications.
