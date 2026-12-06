# Firmware / 固件

- `src/`: firmware source / 固件源码。
- `binaries/`: versioned firmware releases / 按版本归档的固件产物。

No firmware has been implemented or validated yet. 当前尚未实现或验证固件。

Planned workflow: initial USB-C flashing using the ESP32-S3 native USB interface, followed by Wi-Fi OTA with a web interface. Reserve two OTA application slots and OTA metadata in the initial partition table, enable application rollback and board/version checks, and stop CAN transmission while updating. Retain physical BOOT and reset recovery access.

计划通过 Type-C 原生 USB 首次烧录，之后使用网页与 Wi-Fi OTA。首次分区即预留双应用 OTA 槽和 OTA 元数据，设计启动验证、回滚、板型校验及升级期间 CAN 停发；保留 BOOT 与复位恢复入口。USB 网页烧录属于有线下载，不等于 OTA。远程固件托管与设备本地升级网页是两层功能，后续分别实现。

Upstream code must retain its original attribution and license. The Tesla reference project uses GPL-3.0-or-later; no upstream firmware has been copied into this repository yet.

