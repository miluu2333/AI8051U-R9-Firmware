# AI8051U R9　KITE 试装版
 
**试装版，暂缓投板。** [可编辑工程](R9/) · [采购复核](采购复核.csv) · [逐脚表](逐脚核对.csv) · [电源与走线](电源与走线.png)
![R9](布局预览.png)

## 采购与焊盘

电路沿用 R8，仅调整走线。嘉立创保存后重开，42 件、237 脚、65 网，对比 R8 无连接变化，PCB DRC 零。原理图一组 ATTRMATCHCODE 指向 SW1–4、U6。保留警告。工程库身份尚未通过平台匹配，未替换为未核验的器件。下单前应按厂牌型号核对平台匹配预览和旋转方向，不能自动替代。

- [C285492](https://item.szlcsc.com/270750.html) 与 [PTS645 系列图](https://www.farnell.com/datasheets/2969019.pdf) 对照。四组孔阵列均为 6.5 × 4.5，孔径 1.0 mm。来料按 9.5 mm 总高，断电测同一横排 1–2、3–4 各自常通，跨排仅按下导通。检查大孔公差与折弯脚试插。
- [C24593](https://www.lcsc.com/product-detail/C24593.html) 对照 [TI DBV 引脚表](https://www.ti.com/lit/ds/symlink/tps2051b.pdf#page=4)。U6 底面，0.95 mm 脚距。1 输出、2 地、3 开漏悬空、4 高有效使能接输入、5 输入。
- [U2 平台条目](https://jlcpcb.com/partdetail/JLCPCBAssembly-AL422B/C9900001925) 查询显示库存为零，编号只作贴片参考。对照 [AL422B 图纸](https://www.haoyuelectronics.com/Attachment/OV7670-Module-A/AL422b.pdf#page=19)，SOP28，实算焊盘脚距 1.27、排距 10.8、单焊盘 0.60 × 2.30 mm。核对实物脚尖跨距、方向与渠道后再放行。

## 回流与上电

TFT_MOSI 在 J3 旁向外让位，底面 GND 沿 SCK 延伸。PCLK、FIFO_RCK 正下方地铜投影均 100%，TFT_SCK 从 91.58% 到 92.99%，缺口 1.715 → 1.428 mm，含 J3.3 通孔自身避空。投影不能证明高频阻抗和实际回流，需在接收端短地弹簧测过冲、振铃及边沿。

Type-C 经 U6 同时给屏和双 LDO 供电。两颗 EN 同接 +5V，没有固定先后。R6 拉低写使能，R7/R8 上拉 OE 和 WRST。RRST、屏复位在代码执行前仍无独立硬件保证。UCAP 在 3.3 V 供电下接 VCC，见 [Ai8051U 手册](https://atta.szlcsc.com/upload/public/pdf/source/20250427/A08DE619ECD65F82E767B63DDAAC2BBC.pdf#page=67)。

先限流测 +5V、V3V3、V3CAM 冷启动、快速重插和掉电，再测 OE、WE、RRST 和 SCCB，确认无未供电端被驱动。100 ms 不是电源良好信号。若有跨域反灌或复位毛刺，需增设硬件隔离或电源监控。满背光温升测试须另用能点亮屏的固件，不能用这份台架程序代替。
