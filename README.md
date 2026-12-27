# AI8051U R9 · MT9V034 采集诊断固件

用于 AI8051U LQFP48（40 MHz IRC）、I²C 直连的总钻风 MT9V034 和 AL422B FIFO。通过串口检查相机配置、有效帧与灰度范围。测试期间 TFT 保持复位，背光关闭。未在实板上验证。

## 构建

1. 安装 Keil C251 和 AI8051U 器件支持。另行取得逐飞 AI8051U 开源库，将 libraries 放在仓库根目录下的 STCAI8051U_Library/Seekfree_AI8051U_Opensource_Library/libraries/，该目录应直接包含 zf_common、zf_driver、zf_device、zf_components 和 doc。仓库不附带此 SDK。可用 PowerShell 运行 Get-FileHash 检查依赖，见 [编译时文件清单](sdk-sha256.txt)。
2. 打开 [CaptureR9.uvproj](Capture8051/R9/CaptureR9.uvproj)，保留 CAPTURE_BOARD_R5 宏。R9 沿用该驱动配置，不要改成 R9。
3. Rebuild 后检查 Capture8051/R9/out_file/CaptureR9.hex。也可用 Capture8051/build_r9.ps1，按本机安装位置调整 UV4.exe 路径。

本地验证使用上述目录结构，编译 0 错误、1 警告，逐飞 zf_driver_uart.c 第 114 行 C183。

## 观察串口

UART1 TX 在 J2.3，115200 8N1。仅接收诊断文本，不传图像。

| 输出 | 含义 |
| --- | --- |
| SCCB ERROR | 配置失败，检查传感器供电及直连总线 |
| R9 MT9V034 1324 CONFIG OK | 初始化成功，继续观察帧状态 |
| NO VALID FRAME | 等待约一秒仍无有效帧，检查 VSYNC、FIFO 和 DMA |
| 32 FRAMES MIN/MAX | 每 32 帧在当前帧按行列间隔 8 点抽样，显示十六进制灰度极值。遮挡和照亮镜头可观察变化 |

## 许可范围

[MIT](LICENSE) 适用于自有应用 main.c、工程配置、构建脚本和文档。Capture8051/driver 和 Single8051/common 中的逐飞衍生驱动和时钟代码保留 [GPL-3.0-or-later](LICENSES/GPL-3.0-or-later.txt)，本次整理标注了修改日期。外部 SDK 依各文件原许可。分发链接这些 GPL 代码的完整固件时请遵循 GPL 条款，不能仅按 MIT 分发。
