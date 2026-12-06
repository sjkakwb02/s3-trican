# Android / 安卓端预留工程

Kotlin source and Gradle project only. **Not compiled or device-tested**, as requested. No APK supplied.

已提供原生 Kotlin 界面和独立 API 层：手动连接设备 Wi-Fi、输入令牌、查询三路状态、修改监听开关及波特率。请求绑定 Wi-Fi Network，避免无互联网热点请求被移动数据接管。令牌仅留内存，不写备份、偏好或日志；无后台常驻功能。

Later build prerequisites: JDK17, SDK35, Gradle8.9, AGP8.7.3, Kotlin2.0.21. Versions pinned for compatibility, not claimed latest. Open in Android Studio; wrapper included. Do not run Gradle until an Android build is requested. SDK paths belong in ignored local.properties.

`api/DeviceApi.kt`: typed status/config, 5s connect/10s read timeout, 64KiB response limit, redirects disabled. HTTP permitted only to 192.168.4.1. Connect manually to the AP first.

`api/FirmwareUpdateContract.kt`: future suspend interface and HTTPS release model. No download repository/installer/signing key/public website implemented. Local OTA currently uses the device webpage or Python tool. No driving-feature or driver-monitoring controls.

仍需后续编译、lint，以及 Wi-Fi+移动数据并存的真机测试。Activity 重建会清除内存令牌。

0.2.0 adds typed passive parking status and a source-selection API method. The screen displays observation freshness/pause reason and unvalidated mapping/checksum flags. It does not offer Nag Killer, Continuous AP, or vehicle parking controls. No Android build was run.
