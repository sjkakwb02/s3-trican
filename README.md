# S3TriCAN

An open-source ESP32-S3 triple-CAN hardware and firmware research project, with planned Wi-Fi connectivity and Android integration.

基于 ESP32-S3 的开源三路 CAN 硬件与固件研究项目，计划支持 Wi-Fi 连接与安卓端集成。

## Repository layout / 仓库目录

| Path | Contents / 内容 |
| --- | --- |
| [hardware/](hardware/) | Schematics, PCB source, Gerbers and BOM / 原理图、PCB、Gerber 与 BOM |
| [firmware/](firmware/) | Firmware source and versioned binaries / 固件源码与版本产物 |
| [datasheets/](datasheets/) | Manufacturer datasheets and source index / 芯片数据手册与来源索引 |
| [docs/](docs/) | Design proposals and research notes / 设计建议与研究记录 |

See the [Rev A hardware proposal / Rev A 硬件建议](docs/hardware-rev-a-proposal.md). Empty artifact directories are reserved for future validated exports; no production-ready hardware or firmware has been released.

## English

### About the project

S3TriCAN explores the design and implementation of a three-channel CAN interface based on the ESP32-S3. Its goals include learning about CAN controllers and transceivers, developing hardware and firmware, capturing and analyzing CAN traffic, and building a mobile interface for device configuration and monitoring.

The proposed architecture combines the ESP32-S3's internal TWAI controller with two external SPI CAN controllers and three CAN transceivers. Wi-Fi connectivity and Android integration are planned to support configuration, status monitoring, and research workflows.

### Current status

The project is in the research and design stage. Hardware schematics, PCB layouts, firmware, and Android integration are planned work; they have not yet been implemented or validated in this repository. Three CAN channels are a hardware design goal and do not imply verified compatibility with any particular vehicle or vehicle feature.

### Tribute and acknowledgments

We pay tribute to Tesla and Elon Musk for their contributions to electric vehicles, engineering innovation, and the advancement of sustainable energy. Their work inspires our interest in automotive electronics and motivates us to learn through responsible, hands-on research.

We also thank the open-source hardware and software communities for sharing knowledge, designs, and tools. Any upstream work incorporated into this project will be credited and used under its applicable license.

### Educational and research use only

This project is intended solely for learning and research. It is not a production-ready automotive product and is not presented as a way to obtain paid vehicle features or bypass vehicle authorization. Research should be conducted on bench setups or other controlled test environments with appropriate authorization. Experimental hardware and firmware must not be relied upon for safety-critical vehicle functions or used to defeat driver monitoring.

S3TriCAN is an independent community project. It is not affiliated with, endorsed by, or sponsored by Tesla or Elon Musk. References to Tesla and Elon Musk express respect and acknowledgment only. Tesla names and trademarks belong to their respective owners.

## 中文

### 项目介绍

S3TriCAN 致力于探索基于 ESP32-S3 的三路 CAN 接口设计与实现。项目目标包括学习 CAN 控制器与收发器的工作原理、开发硬件和固件、采集与分析 CAN 数据，以及构建设备配置和状态监测的移动端界面。

拟采用 ESP32-S3 内置 TWAI 控制器、两颗外置 SPI CAN 控制器及三颗 CAN 收发器组成三路独立接口，并计划通过 Wi-Fi 连接与安卓端集成，支持参数配置、状态监测和研究工作。

### 当前阶段

项目目前处于研究与设计阶段。原理图、PCB、固件及安卓端集成均为后续计划，尚未在本仓库中完成实现或验证。三路 CAN 是硬件设计目标，不代表已验证适配任何特定车辆或车辆功能。

### 致敬与感谢

我们向特斯拉及埃隆·马斯克致敬，感谢他们在电动汽车、工程创新及可持续能源发展方面作出的贡献。他们的工作激发了我们对汽车电子技术的兴趣，也促使我们通过负责任的实践与研究不断学习。

同时，感谢开源硬件与软件社区分享知识、设计及工具。本项目后续如引用上游成果，将注明来源并遵守相应许可证。

### 仅限学习与研究使用

本项目仅供学习与研究使用，尚非可用于量产或日常驾驶的汽车产品，也不以获取付费车辆功能或绕过车辆授权为目的。研究应在获得适当授权的台架或其他受控测试环境中进行，不得依赖实验性硬件和固件承担车辆安全关键功能，也不得用于规避驾驶员监控。

S3TriCAN 是独立的社区项目，与特斯拉及埃隆·马斯克不存在隶属、官方认可或赞助关系。相关提及仅表达敬意与感谢。特斯拉相关名称与商标归其各自权利人所有。
