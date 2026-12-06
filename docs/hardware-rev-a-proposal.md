# Rev A hardware proposal / 硬件参考设计

Date: 2026-12-06. Status: proposal only; no EDA changes, firmware validation, ERC/DRC or vehicle testing performed.

## Scope and upstream references / 范围与参考

Three independent classic CAN channels, native USB-C initial flashing, Wi-Fi configuration and later web-assisted OTA, with vehicle-harness power as the intended operating supply. CAN channels must not be electrically joined or automatically bridged.

| Reference | Reuse / 参考内容 | Limit / 限制 |
| --- | --- | --- |
| https://github.com/Xinyuan-LilyGO/T-2Can | S3 TWAI + external SPI controller architecture | Two channels, not a complete three-channel design |
| https://github.com/hypery11/flipper-tesla-fsd/blob/main/esp32/.firmware/config.h | First two channel pin assignments and board configuration | GPIO9 is occupied by the user's status LED; do not copy the original reset pin blindly |
| https://github.com/hypery11/flipper-tesla-fsd/blob/main/esp32/.firmware/can_driver.h | CAN driver abstraction | Currently has only primary/secondary bus IDs and CAN_BUS_COUNT=2 |
| https://github.com/CANBus-Triple/CANBus-Triple-Hardware | Published triple MCP2515/MCP2551 hardware, schematic, PCB and BOM | AVR-based; GPIOs and 5V circuitry are not drop-in S3 designs |
| https://github.com/idf-can-bus/mcp25xxx-multi-idf-can | Multi-device SPI controller instances, CS/INT handling and queues | ESP-IDF reference, not a direct Arduino replacement |

No upstream source code or CAD design has been copied yet. Record revisions and licenses when incorporating code or hardware.

## Observed schematic / 当前原理图

Read through the local EasyEDA API Gateway: project `临时杂项2026`, board `28-S3-TRICAN`, sheet `S3-TRICAN`, page UUID `609debec7c24a84a`.

- U1: ESP32-S3-WROOM-1-N16R8. USB_DN is GPIO19, USB_DP is GPIO20.
- USB1: CC1 and CC2 each have a separate 5.1kΩ resistor to GND (R2/R6); both orientations' D+/D- pins are paired appropriately.
- GPIO9 is SYS_CONN for the WS2812B-2020-V6 status LED. GPIO15 is CLI_MODE and the MODE switch. Preserve both.
- GPIO0 is BOOT with a pull-up. No dedicated BOOT-to-GND switch was present in the read netlist. Add a recovery switch or accessible test pads.
- U2: TMI3411, input on +5V, output VCC3V3. R5=100kΩ and R9=22kΩ give approximately 3.33V using a 0.6V reference. Confirm against the final converter specification and tolerances.
- U3: XL2515QF20 is placed with its pins unconnected. A second external controller and three CAN transceivers have not yet been placed.
- USB data currently connects directly to the MCU through the named nets with ESD shunts; no series resistors were present. Reserve the ESP32-S3-recommended USB series resistor footprints.

## Candidate CAN ICs / 候选芯片

Use three SIT1044TK/3 transceivers, one S3 internal TWAI controller, and two XL2515QF20 SPI controllers. This is a domestic-vendor classic CAN prototype proposal, not a claim of automotive qualification or full MCP2515 software equivalence.

SIT1044TK/3: VCC=5V, VIO=3.3V. Do not power VCC from 3.3V. Pins: 1 TXD, 2 GND, 3 VCC, 4 RXD, 5 VIO, 6 CANL, 7 CANH, 8 STB. Exposed pad recommended to GND. STB high is standby; normal full reception requires STB low. Set controller Listen-Only separately. Add local decoupling and a defined default standby state. SIT1044QTK/3 is a separate automotive-qualified-family candidate to review if qualification is required; do not claim the non-Q part inherits it.

XL2515QF20: VDD=3.3V for direct S3 SPI logic. Classic CAN 2.0B, not CAN FD. Candidate oscillator: separate 16MHz crystal per controller, with load capacitors chosen for the crystal and PCB capacitance. The archived family datasheet table 13-2 (p71) allows up to 25MHz at 2.7-5.5V, so 16MHz is within that stated limit. SPI table 13-6 (p73) specifies 10MHz maximum; start bring-up conservatively and validate timing. Do not use the 40MHz MCP2518FD clock configuration.

Only two receive buffers per XL2515: validate simultaneous traffic, overflow counters and latency with Wi-Fi/web/OTA activity. Extra PSRAM does not enlarge a controller's hardware RX buffers. MCP2515-like register behavior must be bench-verified before reusing the existing driver.

## Proposed GPIO map / 建议引脚

GPIO numbers are not module pad numbers. Values below are a draft matched to the observed sheet.

| Signal | GPIO | WROOM-1 pad | Origin / 状态 |
| --- | --- | --- | --- |
| CAN0_TX | 7 | 7 | T-2CAN reference |
| CAN0_RX | 6 | 6 | T-2CAN reference |
| CAN_SPI_SCK | 12 | 20 | T-2CAN reference; shared B/C |
| CAN_SPI_MOSI | 11 | 19 | T-2CAN reference; shared B/C |
| CAN_SPI_MISO | 13 | 21 | T-2CAN reference; shared B/C |
| CAN1_CS_N | 10 | 18 | T-2CAN reference |
| CAN1_INT_N | 8 | 12 | T-2CAN reference |
| CAN2_CS_N | 14 | 22 | New proposal |
| CAN2_INT_N | 21 | 23 | New proposal |
| CAN1_RESET_N | 16 | 9 | New; avoids existing LED GPIO9 |
| CAN2_RESET_N | 18 | 11 | New proposal |
| CAN0_STB | 4 | 4 | New proposal |
| CAN1_STB | 5 | 5 | New proposal |
| CAN2_STB | 17 | 10 | New proposal |
| SYS_LED | 9 | 17 | Preserve current sheet |
| MODE | 15 | 8 | Preserve current sheet |
| USB D- | 19 | 13 | Preserve native USB |
| USB D+ | 20 | 14 | Preserve native USB |
| BOOT | 0 | 27 | Preserve recovery access |

Reserve GPIO43/44 for UART0 recovery/debug. Avoid GPIO35-37 (N16R8 Octal PSRAM) and avoid assigning new peripherals to boot-strapping pins. Confirm the final PCB has no other loads on these GPIOs.

## XL2515QF20 wiring / 外置控制器连接

Use the QFN20 pinout, not the SOP18/TSSOP20 numbering. The current U3 symbol matches the family datasheet p2 QFN20 top view for the listed signals.

| XL2515QF20 pin | Function | Controller B | Controller C |
| --- | --- | --- | --- |
| 12 | SCK | GPIO12 | GPIO12 |
| 14 | SI | GPIO11 | GPIO11 |
| 15 | SO | GPIO13 | GPIO13 |
| 16 | CS# | GPIO10 | GPIO14 |
| 11 | INT# | GPIO8 | GPIO21 |
| 17 | RESET# | GPIO16 | GPIO18 |
| 18 | VDD | 3.3V | 3.3V |
| 8 | GND | GND | GND |
| 19 | TXCAN | Transceiver B pin1 | Transceiver C pin1 |
| 20 | RXCAN | Transceiver B pin4 | Transceiver C pin4 |
| 6/7 | OSC2/OSC1 | Local 16MHz oscillator circuit | Separate local 16MHz oscillator circuit |

The symbol labels pin21 EP; confirm the final package's exposed-pad electrical connection with the manufacturer before PCB release. NC pins 4/13 remain unconnected. Provide defined CS/RESET/TXnRTS levels per the datasheet; unused outputs can remain open. Each SPI device has its own CS/INT and local decoupling. Serialize shared-SPI transactions; never assert both chip selects together.

## USB-C and OTA / 下载与升级

Native USB uses GPIO19/20 and requires no separate USB-UART IC for initial flashing. Keep separate 5.1kΩ CC pull-downs, USB ESD protection, and reserve 22/33Ω series resistors near the module per Espressif guidance. Keep BOOT and EN/reset accessible for recovery. Do not burn USB-disabling eFuses during prototype development.

OTA needs no extra dedicated MCU GPIO. Reserve ota_0, ota_1 and otadata from the initial firmware, verify firmware model/version/integrity, enable rollback after failed startup, and stop CAN TX during updates. A public download site can host signed releases; a device-local web UI can accept uploads or request a selected release. Implementation is future work.

References: https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html and https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html .

## Vehicle-harness power / 车机线束供电

The harness operating supply must be verified on the actual vehicle; do not assume a fixed 12V. TMI3411 accepts only 2.5-6V and is NOT the vehicle-input converter. Retain it only as the regulated 5V-to-3.3V stage after a suitable front end.

Proposed power path: harness input -> fuse/current protection -> reverse-polarity and transient protection -> suitably rated wide-input buck to 5V -> protected power selection with USB VBUS -> system 5V -> TMI3411 3.3V stage. CAN transceiver VCC uses system 5V; S3, XL2515 and transceiver VIO use 3.3V.

Do not directly connect two separately powered 5V outputs or backfeed the computer's USB port. Select the input converter only after defining continuous voltage range, transient conditions, sleep current, wake behavior and load budget. Quiescent current of the entire board and CAN traffic must not prevent vehicle sleep. Vehicle-input ICs and protection parts remain unselected.

For a non-isolated design provide a suitable ground reference. Isolation, if selected later, requires reviewing both signal and power domains; an isolator alone does not make the whole board isolated.

## Firmware changes and verification / 软件修改与验证

Create a distinct three-channel board target. Expand bus IDs/counts, controller factories, GPIO configuration, receive scheduling, filters, per-bus errors, logs, web/API state and routing. Preserve (bus ID, CAN ID) together: identical IDs on different buses can have different meanings. Adding GPIO definitions alone is insufficient.

Before hardware release: verify symbols/footprints and power paths, run ERC/DRC, then bench-test each controller, simultaneous three-bus RX load/overflow, USB boot recovery, reset/power-loss behavior, idle current and OTA rollback. No vehicle compatibility is implied by these design notes.
