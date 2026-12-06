# Firmware artifacts / 固件产物

Initial bench build: `0.1.0`, source commit `ee9fc78221134ca1083321ede96c3a81e8598542`.

Download the `s3-trican-bench-build` artifact from [successful CI run](https://github.com/sjkakwb02/s3-trican/actions/runs/47638027508). Contains application, bootloader, partition table, SHA256 manifest and generated build configuration. Artifacts have finite GitHub retention; source remains buildable.

本机已下载副本在 `local/0.1.0-bench-ee9fc78/`（Git 忽略）。应用镜像 890,688 字节，SHA256 为 `33a1b6366e8152c8c8d341f30e2da45a99077a956032ecfe65b2b64affd4e11f`。尚未烧录或台架验证，不是生产版本。

Initial ESP32-S3 offsets for this partition layout: bootloader `0x0`, partitions `0x8000`, application `0x20000`. OTA uses only `firmware.bin`. Do not substitute a merged image. See the firmware guide and implementation status for validation limits.
