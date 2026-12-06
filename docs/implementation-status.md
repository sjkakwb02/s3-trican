# Implementation status / 实现状态

Date: 2026-12-06. Initial software foundation, not a validated vehicle product.

## 0.2.0 passive parking observations

Adds an independently implemented MIT receive-side parking-state/freshness guard based on a pinned MIT opendbc subset, status API/local webpage integration, persisted source selection and Kotlin status/API support. Synthetic-frame host tests pass. No CAN transmit path, Nag Killer, Continuous AP or Autopark activation is implemented. Mapping/checksum/vehicle compatibility remain unvalidated. No hardware debugging, flashing or Android compilation was performed. See [scope and offline checks](passive-parking-guard.md).

Validated source: `81db48f030af71e061af27eac4add5f61688dea8`. [CI run 47646695246](https://github.com/sjkakwb02/s3-trican/actions/runs/47646695246) passed: model/parking synthetic-frame tests, release-manifest tests, full ESP32-S3 build, manifest generation and generated board/OTA/watchdog configuration checks. New host tests also passed locally with GCC C++17 and warnings treated as errors. No new bench binary is claimed hardware-validated; the local 0.1.0 artifact below remains a separate historical build.

## 0.1.0 build record

Implemented: three receive-only channels, hardware-matched GPIOs, external SPI controller mode/timing verification, IRQ wakeups, bounded capture buffer, error statistics, NVS settings, WPA2 AP, authenticated API/local webpage, dual-slot local OTA with rollback configuration. Kotlin Android source contains typed transport/status/configuration UI and a future firmware-release interface; Android compilation is deliberately deferred.

Validated source commit: [`ee9fc78221134ca1083321ede96c3a81e8598542`](https://github.com/sjkakwb02/s3-trican/commit/ee9fc78221134ca1083321ede96c3a81e8598542). [GitHub Actions run 47638027508](https://github.com/sjkakwb02/s3-trican/actions/runs/47638027508): **passed**. Full ESP32-S3 ESP-IDF 5.5.0 cross-build and generated board/rollback/USB/watchdog configuration checks passed. Application sources produced no warnings in this run. Later documentation-only changes do not alter the validated firmware source.

Host C++ tests passed on Windows and CI Linux using C++17, `-Wall -Wextra -Werror`. Covers empty ring, wrap/overwrite, pagination, stale/future cursors, independent bus IDs, rate validation and standard/extended/RTR/invalid-DLC decoding. Four Python release tests passed: actual-byte hash/version metadata, rejection of mismatched version, wrong board and non-application binary. Clang-format 19.1.7 checks, Android XML parsing and `git diff --check` passed. Android Kotlin/Gradle/APK compilation was not run.

Bench artifact: application image 890,688 bytes; SHA256 `33a1b6366e8152c8c8d341f30e2da45a99077a956032ecfe65b2b64affd4e11f`. Build reports 42,908 bytes static RAM (13.1%) and 890,289 bytes application flash (14.2% of the 6MiB slot); these are not runtime heap/load measurements. Local artifact was downloaded and its embedded project/version/hash and generated config independently rechecked. Local Windows toolchain installation was stopped after successful CI verification; no local ESP32 cross-build is claimed.

CI's `s3-trican-bench-build` artifact contains application, bootloader, partition table, manifest and sdkconfig. A local ignored copy is under `firmware/binaries/local/0.1.0-bench-ee9fc78/`. This is a bench build, not a production release. Repository source and CI can reproduce the build after transient artifact expiry.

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
