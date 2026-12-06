# 原理图整体审查与线束建议

2026-12-06；通过 EasyEDA API Gateway 重新读取 `28-S3-TRICAN / S3-TRICAN` 当前网表。未修改 EDA 原理图。此审查不包含 PCB 布局、实测和车辆验证。

## 连接检查

- 两颗 XL2515：SI->GPIO11/MOSI，SO->GPIO13/MISO，SCK->GPIO12，片选GPIO10/14，中断GPIO8/21，复位GPIO16/18，连接正确。
- R7/R12 是两路 CS 的 10kΩ 上拉，R14/R15 是两路 RESET 的 10kΩ 上拉，已补齐。
- 三路 SIT1044：VCC=5V，VIO=3.3V，STB分别接GPIO4/5/17，并由R8/R11/R13上拉到3.3V，符合上电默认待机的设计。固件须主动拉低才正常通信。
- CAN0 GPIO7 TX、GPIO6 RX；外置控制器 TXCAN->收发器 TXD、RXCAN<-RXD，方向正确。
- 两颗 XL2515 pin6 OSC2、pin7 OSC1 的网络名已与引脚一致，独立16MHz晶体连接已落实。
- USB D-/D+ 经22Ω串联电阻到GPIO19/20，CC1/CC2分别5.1kΩ下拉。EN有10kΩ/1uF与复位按钮。
- TMI3411 的5V->3.3V结构与反馈连接未见明显接线错误；100k/22k分压按0.6V参考约为3.33V。最终仍需核对容差、布局、实际输出与负载瞬态。

原理图严格规则检查 `sch_Drc.check(true,false,true)` 返回1条 `warn/ATTRMATCHCODE`，定位L1；未返回error/fatalError。此项为器件属性匹配规则警告，需在EDA检查详情并核对库器件/BOM属性；不等于证明电路可投产。

## 尚待处理

1. 未见车辆电源连接器、宽输入前级、反接/浪涌/过流保护。TMI3411最大正常输入6V，不能直连车辆低压电源。
2. USB VBUS目前直接连接VCC5V；加入车辆5V前级前，必须设计电源选择/防倒灌，不能将两路独立电源直接并联。
3. GPIO0只有上拉，无BOOT对地按钮或恢复测试点；应补充以便首次下载和固件损坏后的恢复。
4. 当前X1/X2的CJ13-160001610A20规格为16MHz、CL=16pF、-20~+70°C。建议最终改用满足车辆安装环境的宽温晶体。四颗18pF电容不能直接视为已匹配：CL=C1*C2/(C1+C2)+Cstray，等值18pF给出9pF+Cstray。需按最终晶体和PCB寄生确定；例如Cstray=3pF、CL=16pF时等值电容约26pF，27pF只能作为该假设下的试装值。
5. D1-D6为PTVS13VS1UR单向通用TVS，阴极接CAN线、阳极接地。正常正共模时未必影响通信，但负共模会受到正向钳位限制。建议重新选CAN专用保护器件，核对总线电容、正负工作窗口、钳位和脉冲额定值；不可只按13V截止值选型。它也是当前国产优先目标中需要另行评估的器件。
6. 尚未放入三路CAN外部线束连接器。接已有车辆总线时保持本板终端关闭；如为台架添加120Ω终端，应独立可选且默认断开。
7. C20当前为Y5V，建议去耦电容统一评估X7R/X5R。模块N16R8、晶体、连接器与整板温升共同限制工作环境，单个收发器宽温不代表整机车规。

## 开源连接器参考

## 晶体负载电容补充核对

对当前晶体，建议首板保留 C18/C19/C22/C23=18pF，选C0G/NP0、±5%、25V或50V、0402；备22pF与27pF用于台架调试。该值是首板起点，不是已验证的量产定值，也不能仅凭CL=16pF判断18pF错误。

XL2515手册p70表13-1给出通用输入/输出内部电容10pF（25°C、1MHz、VDD=0V条件），并未给出3.3V振荡运行时OSC1/OSC2完整等效模型。不能忽略芯片端口电容，也不能直接把10pF作为精确的振荡器引脚电容。若仅作示例，假设两侧各有10pF端口电容、晶体两端等效PCB寄生为2pF，则(18+10)/2+2=16pF，解释了18pF可能合理；这不是对本板寄生的实测。

简化公式CL=Cext/2+Cstray中，18pF、22pF、27pF分别对应需要总有效寄生7pF、5pF、2.5pF。前文27pF计算仅适用于假设2.5~3pF有效寄生的情形，不能据此要求更换。晶体自身C0是等效电路参数，不能再作为普通PCB寄生直接重复相加。

最终通过CLKOUT缓冲输出测频（16MHz时复位默认/8约2MHz；也可配置分频）、启动时间、冷/热启动与供电变化测试确定。不要用普通探头直接加载OSC1/OSC2来判定频率。先确定宽温晶体最终料号及CL，再冻结电容；必要时依照XL2515振荡器章节核查驱动功率和Rp/Rs配置。

## 开源连接器参考资料

- LILYGO T-2CAN原理图中CAN P1/P2使用`WJ15EDGVC-3.81-4P`，属于3.81mm可插拔端子；`ZX-SH1.0-4PWT`是另外的扩展接口，不应误认为车辆CAN主连接器。原理图：https://github.com/Xinyuan-LilyGO/T-2Can/blob/main/project/T-2Can_V1.0.pdf 。原板隔离地/保护结构不能直接按信号名复制到本板。
- PX4的CAN文档使用4针JST-GH，1.25mm锁扣连接器：https://github.com/PX4/PX4-Autopilot/blob/main/docs/en/can/index.md 。适合紧凑信号接口；JST GH目录额定1A（AWG26），线径/温度按具体料号确认。
- LibreSolar BMS使用Molex Micro-Fit或Würth WR-MPC3连接电芯/温度线：https://github.com/LibreSolar/bms-c1/blob/main/manual/3-features.md 。这是连接器系列的工程参考，不是其CAN口使用证明。
- Tesla社区的Gen2转接线指南列出6线=供电两线+两组CAN，不足以承载三路CAN加供电：https://github.com/enstw/tesla-can-mod-guide 。不得只按外观或Gen2名称购买。

## 本模块推荐连接器

建议单个8针、2x4、3.00mm间距、带防反插和正向锁扣的线对板连接器，将三对CAN与一对电源集中。参考Molex Micro-Fit 3.0：板端43045-0800（弯插）、线端43025-0800、24-20AWG端子43030-0007。以原厂配套图纸和mating信息最终确认。国产同规格可选，但不能只按“3.0mm”判断互配；需核对锁扣、键位、针序、端子和PCB焊盘。

参考页面：https://www.molex.com/en-us/products/part-detail/430450800 、https://www.molex.com/en-us/products/part-detail/430250800 、https://www.molex.com/en-us/products/part-detail/430300007 。

拟定逻辑针序（尚未放置到原理图，不是车辆X179针序）：1 VIN_VEH、2 GND、3 CAN0H、4 CAN0L、5 CAN1H、6 CAN1L、7 CAN2H、8 CAN2L。最终必须按连接器对接面/出线面图核对编号，不能按示意左右顺序制作线束。VIN_VEH进入保护降压前级，不直接接VCC5V。

要求：每组CAN分别双绞，不把不同通道混成一对；优先约120Ω差分阻抗的CAN双绞线；短支线、可靠压接和应力释放。建议原型线材22-24AWG起评估，电源线最终按负载、长度、压降和端子温升选取。Micro-Fit不能仅凭系列名视为汽车认证连接器；本建议限车内受保护环境，潮湿/外露位置需重新选择密封连接器。

## 车辆端连接与供电纠正

车辆端接头必须按实车线束代际确认，不能用本模块3mm连接器去直接替代原车接头。Tesla Model Y SOP3的官方X179资料列SUMITOMO 6098-5620；SOP6列KSE K30M31003；SOP7列KSE K30M31014。这些是对应图纸里的车辆侧料号，并不是已经确认适合用户车辆的配套采购清单。

更关键的是，上述官方定义列出三组CAN和GND，共7根线，1/15为空位。先前把X179概括为自带12V的说法不可靠，应以实车为准。须单独确认适合取电的原厂附件电源或线束取电点及其保险、休眠行为，不能凭通用网图把X179某针接作电源。

官方资料：https://service.tesla.com/docs/ModelY/ElectricalReference/prog-188/connector/x179/ 、https://service.tesla.com/docs/ModelY/ElectricalReference/prog-202/connector/x179/ 、https://service.tesla.com/docs/ModelY/ElectricalReference/prog-217/connector/x179/ 。
