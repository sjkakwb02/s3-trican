"""Fail a build if generated ESP-IDF settings differ from the board/OTA contract."""
import argparse
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("config", type=Path)
    args = parser.parse_args()
    config = json.loads(args.config.read_text(encoding="utf-8"))
    required = {
        "IDF_TARGET": "esp32s3",
        "ESPTOOLPY_FLASHSIZE": "16MB",
        "BOOTLOADER_APP_ROLLBACK_ENABLE": True,
        "PARTITION_TABLE_CUSTOM": True,
        "PARTITION_TABLE_CUSTOM_FILENAME": "partitions.csv",
        "ESP_CONSOLE_USB_SERIAL_JTAG": True,
        "ESP_TASK_WDT_EN": True,
        "ESP_TASK_WDT_INIT": True,
        "ESP_TASK_WDT_PANIC": True,
        "FREERTOS_HZ": 1000,
    }
    for key, value in required.items():
        if config.get(key) != value:
            raise SystemExit(f"Unexpected build setting {key}: {config.get(key)!r}; expected {value!r}")
    print("Generated ESP-IDF board/OTA/watchdog settings: PASS")


if __name__ == "__main__":
    main()
