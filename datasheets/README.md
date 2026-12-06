# Datasheets / 芯片数据手册

Retrieved on 2026-12-06. Third-party manufacturer documents are reference material; their copyrights and applicable terms remain with the respective rights holders. Inclusion does not relicense them as project source code. 优先保留原厂文件；无法直接取得的文件使用供应商托管的原厂数据手册，并注明来源。SHA-256 与页数见 `checksums.json`。

| File | Part / role | Source |
| --- | --- | --- |
| ESP32-S3-WROOM-1_WROOM-1U_Espressif.pdf | ESP32-S3-WROOM-1-N16R8 / 主控 | https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf |
| SIT1044_SIT_V1.8_EN.pdf | SIT1044TK/3 / 三路候选收发器 | https://en.sitcores.com/uploadfile/2024/0219/20240219103236844.pdf |
| XL2515QF20_XINLUDA.pdf | XL2515QF20 / 两路候选外置控制器 | https://atta.szlcsc.com/upload/public/pdf/source/20261016/B4BCCED5AC67F767F55B437A8B3D216E.pdf |
| TMI3411_TOLL.pdf | TMI3411 / 现图 5V 到 3.3V 电源 | https://atta.szlcsc.com/upload/public/pdf/source/20240902/9290080F08C54A7E04776087C2B1C32B.pdf |
| WS2812B-2020-V6_WORLDSEMI.pdf | WS2812B-2020-V6 / 现图状态灯 | https://atta.szlcsc.com/upload/public/pdf/source/20251224/F76EF7A26414D3FF610A18D48FF0E420.pdf |
| LM-ESDA33CP_LM.pdf | LM-ESDA33CP / 现图 USB ESD 保护 | https://atta.szlcsc.com/upload/public/pdf/source/20241225/C6CBFF367347A54959825CBADA34918F.pdf |
| CJ13-160001610A20_CJ.pdf | CJ13-160001610A20 / 现图晶体，CL=16pF、-20~70°C，建议重选 | https://atta.szlcsc.com/upload/public/pdf/source/20200902/C712829_41ACF9BD8C00599EBC30BF7FE66AB7B8.pdf |
| PTVSXS1UR_Nexperia.pdf | PTVS13VS1UR / 现图CAN保护候选，需重评负共模和电容 | https://atta.szlcsc.com/upload/public/pdf/source/20200102/C478011_F05D9968189F983388C839BB3EF367D6.pdf |

XL2515 manufacturer product page: https://www.xinluda.com/en/CAN-Bus-controller/20250103618.html . The archived family PDF contains both Rev 1.2 and Rev 2.0 page markings; retain the original and confirm the ordering-code-specific specification before fabrication. Its opening page explicitly associates AEC-Q100 with XL2515-TSSQ, not XL2515QF20.

This index covers the current active ICs/protection parts and proposed CAN ICs. Add the selected vehicle-input converter, power-path controller and any other ICs as selection proceeds. 当前尚未选定车载输入降压与电源切换芯片，后续选型后补充；不能将本目录视为已经完成的生产 BOM。

