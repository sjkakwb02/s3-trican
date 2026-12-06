# Firmware / 固件

ESP-IDF implementation for N16R8, one internal TWAI and two XL2515QF20 controllers with separate 16MHz crystals. PlatformIO is pinned to `espressif32@6.12.0` (ESP-IDF 5.5.0). No Arduino runtime. GPIOs: [board.hpp](src/board.hpp). GPIO9/15 and USB pins remain reserved; the spare MODE button is not operated. Capture uses internal RAM and does not require PSRAM.

## Implemented / 已实现

- Three independent classic CAN listen-only channels; no transmit/ACK/bridge API. First boot disables all channels; subsequent boots restore saved settings. Supported rates: 125/250/500/1000 kbit/s.
- 4MHz shared SPI serialized by a mutex, separate CS/INT/RESET, IRQ-driven wakeups, controller mode/timing readback before releasing standby. SPI faults isolate the affected channel until settings are reapplied.
- Bounded 256-frame RAM ring, bus IDs, sequence IDs, host arrival timestamps and overrun/error telemetry; HTTP reads at most 64 frames/request. Not a lossless high-load recorder.
- WPA2 device AP, random per-device password and separate bearer token, bilingual local webpage, versioned API, validated NVS settings.
- Two 6MiB OTA slots, hash/image/project checks, capture paused during upload, rejection retains old boot selection, bootloader rollback enabled. Startup validation after 30s is service-level, not a physical CAN diagnostic.

三路仅监听，首次启动关闭。支持状态查询、监听配置和本地 OTA；无驾驶功能修改。XL2515 只有两个硬件接收缓冲区，中断和软件队列不能保证高负载不丢帧，需实测三路并发及 Wi-Fi 干扰。

0.2.0 adds [passive parking observation / 被动泊车保护判定](../docs/passive-parking-guard.md). Default source is unconfigured; mapping/checksum remain unvalidated. This only reports a conservative pause request; CAN transmission is still unavailable. It is not an Autopark unlock or a driver-monitoring bypass.

## Build / 编译

```powershell
python -m pip install platformio==6.2.0
cd firmware
python -m platformio run -e s3-trican
```

Native IDF 5.5.0: from this folder run `idf.py set-target esp32s3`, `idf.py build`, `idf.py -p PORT flash monitor`. The included defaults select the custom partition table.

首次 USB 下载：`python -m platformio run -e s3-trican -t upload --upload-port COMx`。控制台：`python -m platformio device monitor --port COMx --baud 115200`。电源电路仍待完善，先使用台架。此处不重新评估用户暂缓讨论的按键设计。

Read SSID/password/token from USB console. Connect to the AP and open `http://192.168.4.1`. Enter token before accessing APIs. `enabled` is persisted intent; `active` confirms initialization. Standby low enables normal reception; controller listen-only prevents ACK/transmission.

The bench CI artifact includes `bootloader.bin`, `partitions.bin`, application `firmware.bin` and generated configuration. For this ESP32-S3 partition layout their initial-flash offsets are respectively `0x0`, `0x8000`, `0x20000`. OTA accepts only the application binary; it does not update bootloader/partitions. Keep the initial bootloader and partition table consistent with this source tree.

## OTA / 升级

Use `.pio/build/s3-trican/firmware.bin`, not a merged image. From the repository root:

```powershell
python tools/release_manifest.py firmware/.pio/build/s3-trican/firmware.bin --output firmware/binaries/manifest.json
python tools/ota_upload.py firmware/.pio/build/s3-trican/firmware.bin
```

Uploader prompts for the token. The webpage accepts an application `.bin` plus SHA256 from a trusted manifest. Local OTA uses HTTP protected by WPA2 and a bearer token. SHA256 is integrity metadata, not a signature. Signed firmware, Secure Boot, Flash Encryption, anti-downgrade and a public release site are not implemented. 后续网站应通过 HTTPS 分发签名清单/固件，安卓端已预留接口；原型阶段不要烧写不可逆安全 eFuse。

Host tests exercise ring wrap/pagination, missed-record accounting, bitrate checks and standard/extended/RTR/DLC decoding. No vehicle compatibility is claimed. Build results and required bench tests: [implementation-status.md](../docs/implementation-status.md). Provenance: [upstream-sources.md](../docs/upstream-sources.md).

