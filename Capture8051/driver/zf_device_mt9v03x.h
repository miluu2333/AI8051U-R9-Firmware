/* R9 distribution, 2026-12-27: adapted for AI8051U capture. SPDX-License-Identifier: GPL-3.0-or-later */
/*********************************************************************************************************************
* AI8051U Opensourec Library 即（AI8051U 开源库）是一个基于官方 SDK 接口的第三方开源库
* Copyright (c) 2022 SEEKFREE 逐飞科技
*
* 本文件是 AI8051U 开源库的一部分
*
* AI8051U 开源库 是免费软件
* 您可以根据自由软件基金会发布的 GPL（GNU General Public License，即 GNU通用公共许可证）的条款
* 即 GPL 的第3版（即 GPL3.0）或（您选择的）任何后来的版本，重新发布和/或修改它
*
* 本开源库的发布是希望它能发挥作用，但并未对其作任何的保证
* 甚至没有隐含的适销性或适合特定用途的保证
* 更多细节请参见 GPL
*
* 您应该在收到本开源库的同时收到一份 GPL 的副本
* 如果没有，请参阅<https://www.gnu.org/licenses/>
*
* 额外注明：
* 本开源库使用 GPL3.0 开源许可证协议 以上许可声明为译文版本
* 许可声明英文版在 libraries/doc 文件夹下的 GPL3_permission_statement.txt 文件中
* 许可证副本在 libraries 文件夹下 即该文件夹下的 LICENSE 文件
* 欢迎各位使用并传播本程序 但修改内容时必须保留逐飞科技的版权声明（即本声明）
*
* 文件名称          zf_device_mt9v03x.h
* 公司名称          成都逐飞科技有限公司
* 版本信息          查看 libraries/doc 文件夹内 version 文件 版本说明
* 开发环境          MDK FOR C251
* 适用平台          AI8051U
* 店铺链接          https://seekfree.taobao.com/
*
* 修改记录
* 日期              作者           备注
* 2026-12-04        -              由 STC32G144K 开源库 zf_device_mt9v03x.h 移植到 AI8051U-34K64 LQFP48
********************************************************************************************************************/

#ifndef _zf_device_mt9v03x_h
#define _zf_device_mt9v03x_h


#include "zf_common_debug.h"
#include "zf_common_clock.h"


//-------------------------------------------------------------------------------------------------------------------
// 仅支持 IIC 配置模式。硬件改造按逐飞《总钻风拆除51单片机并改为I2C配置》：
//   拆掉板上 51 单片机，在 R12/R13 位置焊 2 颗 0402 封装的 0R 电阻即可（V2.1 版本同样适用）。
//   只有主控是沁恒 V307 时才需要额外再焊一颗电阻短接 51 的 1、2 脚焊盘，AI8051U 不需要。
// AI8051U 说明：PB6/PB7 在 48 脚封装上不存在，改用 P1.0/P1.1；这两脚不占用 USB、也不与 UART1 冲突
//-------------------------------------------------------------------------------------------------------------------
#define MT9V03X_COF_IIC_DELAY   ( 50 )                              // 总钻风 IIC 延时
#define MT9V03X_COF_IIC_SCL     ( IO_P10 )                          // 总钻风 IIC-SCL 引脚 ,IIC频率建议低于50Khz
#define MT9V03X_COF_IIC_SDA     ( IO_P11 )                          // 总钻风 IIC-SDA 引脚 ,IIC频率建议低于50Khz

// 总钻风数据引脚，禁止修改（LCM 8 位数据口固定为 P2）
#define MT9V03X_D0_PIN          ( IO_P20 )                          // D0对应P20
#define MT9V03X_D1_PIN          ( IO_P21 )                          // D1对应P21
#define MT9V03X_D2_PIN          ( IO_P22 )                          // D2对应P22
#define MT9V03X_D3_PIN          ( IO_P23 )                          // D3对应P23
#define MT9V03X_D4_PIN          ( IO_P24 )                          // D4对应P24
#define MT9V03X_D5_PIN          ( IO_P25 )                          // D5对应P25
#define MT9V03X_D6_PIN          ( IO_P26 )                          // D6对应P26
#define MT9V03X_D7_PIN          ( IO_P27 )                          // D7对应P27

#define MT9V03X_INIT_TIMEOUT    ( 400 )                             // 默认的摄像头初始化超时时间 毫秒为单位

//--------------------------------------------------------------------------------------------------
// 摄像头默认参数配置 在此修改摄像头配置
//--------------------------------------------------------------------------------------------------
#define MT9V03X_W               ( 188 )                             // 图像宽度   不允许修改，默认值188
#define MT9V03X_H               ( 120 )                             // 图像高度   不允许修改，默认值120
#define MT9V03X_IMAGE_SIZE      ( MT9V03X_W * MT9V03X_H )           // 整体图像大小不能超过 65535

#define MT9V03X_AUTO_EXP_DEF    ( 0  )                              // 自动曝光设置     默认不开启自动曝光设置  范围 [0-63] 0为关闭
                                                                    //                  如果自动曝光开启  EXP_TIME命令设置自动曝光时间的上限
                                                                    //                  一般情况是不需要开启自动曝光设置 如果遇到光线非常不均匀的情况可以尝试设置自动曝光，增加图像稳定性
#define MT9V03X_EXP_TIME_DEF    ( 512)                              // 曝光时间         摄像头收到后会自动计算出最大曝光时间，如果设置过大则设置为计算出来的最大曝光值
#ifdef CAPTURE_BOARD_R5
#define MT9V03X_FPS_DEF (30)
#else
#define MT9V03X_FPS_DEF         ( 100 )                             // 图像帧率         摄像头收到后会自动计算出最大FPS，如果过大则设置为计算出来的最大FPS
#endif
#define MT9V03X_LR_OFFSET_DEF   ( 0  )                              // 图像左右偏移量   正值 右偏移   负值 左偏移  列为188 376 752时无法设置偏移
                                                                    //                  摄像头收偏移数据后会自动计算最大偏移，如果超出则设置计算出来的最大偏移
#define MT9V03X_UD_OFFSET_DEF   ( 0  )                              // 图像上下偏移量   正值 上偏移   负值 下偏移  行为120 240 480时无法设置偏移
                                                                    //                  摄像头收偏移数据后会自动计算最大偏移，如果超出则设置计算出来的最大偏移
#define MT9V03X_GAIN_DEF        ( 32 )                              // 图像增益         范围 [16-64]  增益可以在曝光时间固定的情况下改变图像亮暗程度

//--------------------------------------------------------------------------------------------------
// 采集时序参数（依据 AI8051U 手册 §33.2 / §33.3 / §34.11 核实，默认值与 STC32G 原库一致）
//--------------------------------------------------------------------------------------------------
#ifdef CAPTURE_BOARD_R5
#define MT9V03X_LCM_PSCR_DEFAULT (9)
#else
#define MT9V03X_LCM_PSCR_DEFAULT    ( 2 )                           // LCM 模块时钟 = SYSclk/(PSCR+1)，手册 §33.2.6
#endif
                                                                    // 40MHz 下 2→13.3MHz / 1→20MHz / 0→40MHz
                                                                    // 硬上限：AI8051U 系统时钟最高 42MHz（手册时钟章节注[3]），
                                                                    //         LCM 不在 HSCLK 上，PLL 的 96/144MHz 用不到它
                                                                    //
                                                                    // 【吞吐模型 —— 反推值，必须上板标定】
                                                                    // 逐飞 STC32G144K 例程跑 96MHz、PSCR=2（LCM 时钟 32MHz），
                                                                    // 实测 188×120 约 3ms → 约 133ns/字节 ≈ 4 个 LCM 模块时钟。
                                                                    // 手册只给了 Tready/Tsetup/Thold（都以系统时钟计），没给单字节总周期，
                                                                    // 所以这个"4 个 LCM 时钟"是从实测反推的，不是手册公式。
                                                                    // 按这个模型估算 188×120（22,560B）的读图时间：
                                                                    //   PSCR=2 @40MHz → LCM 13.3MHz → 约 6.8ms  （只能到 ~140fps）
                                                                    //   PSCR=1 @40MHz → LCM 20MHz   → 约 4.5ms
                                                                    //   PSCR=0 @40MHz → LCM 40MHz   → 约 2.3ms
                                                                    //   PSCR=0 @42MHz → LCM 42MHz   → 约 2.1ms
                                                                    // 结论：默认值 2 只是"和原库寄存器值一致"的保守起点，不是能用的档位。
                                                                    //       要冲帧率必须走 PSCR=0，且必须先量 RD 周期确认 FIFO 跟得上。

// 读时序（手册 §33.3 注）：Tready = 1 个系统时钟
//                              Tsetup = (SETUPT+1) 个系统时钟
//                              Thold  = (HOLDT+1) 个系统时钟
// 三个参数都以"系统时钟"为单位，不是 LCM 模块时钟。原库两个都填 0，即各 1 个系统时钟。
// FIFO 的访问时间（AL422B 标称 15ns）必须落在采样窗口内，余量不够就加大 SETUPT。
#ifdef CAPTURE_BOARD_R5
#define MT9V03X_LCM_SETUPT_DEFAULT (2)
#else
#define MT9V03X_LCM_SETUPT_DEFAULT  ( 0 )                           // 建立时间，范围 [0-7]，写入 LCMIFCFG2 的 BIT4:2
#endif
#define MT9V03X_LCM_HOLDT_DEFAULT   ( 0 )                           // 保持时间，范围 [0-3]，写入 LCMIFCFG2 的 BIT1:0

// 场中断里产生两个 RCK 脉冲的方式。P3.7 同时是 LCM_RD，LCM 使能后 GPIO 能否驱动该脚必须上板实测
#define MT9V03X_RCK_MODE_GPIO       ( 0 )                           // 直接位写 P3.7（STC32G 原库做法）
#define MT9V03X_RCK_MODE_LCM_OFF    ( 1 )                           // 先关 ENLCMIF 让出 P3.7，打完两个脉冲再打开
#define MT9V03X_RCK_MODE_DUMMY_DMA  ( 2 )                           // 用 2 字节 LCM DMA 自己产生两个 RD 脉冲（不改板方案）
#define MT9V03X_RCK_MODE_DEFAULT    ( MT9V03X_RCK_MODE_LCM_OFF )

// LCMIFCR 的取值。手册 §33.2.3：CMD[2:0] = 100 写命令 / 101 写数据 / 110 读命令状态 / 111 读数据
// 原库写 0x90，即 ENLCMIF=1、ST_ENDIAN=1、CMD=000（空闲）。
// 一手证据：STC 官方 lcmTest 工程（STC32G144K246）只用 DMA_LCM_TriggerReadData()、
//           不调 LCM_TrigReadData()，P3.7 就有 RD 波形 → TRIGRD 会自行进入读数据模式。
//           所以 0x90 + 0x89 不是错的；0x87/0x97 只作为对照项保留。
#define MT9V03X_LCM_CMD_90          ( 0x90 )                        // ENLCMIF=1 ST_ENDIAN=1 CMD=000（原库写法，默认）
#define MT9V03X_LCM_CMD_87          ( 0x87 )                        // ENLCMIF=1 ST_ENDIAN=0 CMD=111（读数据）
#define MT9V03X_LCM_CMD_97          ( 0x97 )                        // ENLCMIF=1 ST_ENDIAN=1 CMD=111（读数据）
#define MT9V03X_LCM_CMD_DEFAULT     ( MT9V03X_LCM_CMD_90 )

#define MT9V03X_DEBUG_ENABLE        ( 0 )                           // 1-初始化时打印一行横幅（需要已初始化 debug uart）

//--------------------------------------------------------------------------------------------------
// 摄像头命令枚举（UART 配置模式使用，IIC 直连不使用）
//--------------------------------------------------------------------------------------------------
typedef enum
{
    MT9V03X_INIT = 0,                                               // 摄像头初始化命令
    MT9V03X_AUTO_EXP = 1,                                           // 自动曝光命令
    MT9V03X_EXP_TIME = 2,                                           // 曝光时间命令
    MT9V03X_FPS = 3,                                                // 摄像头帧率命令
    MT9V03X_SET_COL = 4,                                            // 图像列命令
    MT9V03X_SET_ROW = 5,                                            // 图像行命令
    MT9V03X_LR_OFFSET = 6,                                          // 图像左右偏移命令
    MT9V03X_UD_OFFSET = 7,                                          // 图像上下偏移命令
    MT9V03X_GAIN = 8,                                               // 图像偏移命令
    MT9V03X_PCLK_MODE = 9,                                          // 像素时钟模式命令(仅总钻风MT9V034 V1.5以及以上版本支持该命令)
    MT9V03X_CONFIG_FINISH = 10,                                     // 非命令位，主要用来占位计数

    MT9V03X_COLOR_GET_WHO_AM_I = 0xEF,
    MT9V03X_SET_EXP_TIME = 0XF0,                                    // 单独设置曝光时间命令
    MT9V03X_GET_STATUS,                                             // 获取摄像头配置命令
    MT9V03X_GET_VERSION,                                            // 固件版本号命令

    MT9V03X_SET_ADDR = 0XFE,                                        // 寄存器地址命令
    MT9V03X_SET_DATA                                                // 寄存器数据命令
}m9v03x_cmd_enum;


// 摄像头接口类型枚举
typedef enum
{
    MT9V03X_UART,
    MT9V03X_SCCB,
}mt9v03x_type_enum;

//-------------------------------------------------------------------------------------------------------------------
// 图像缓冲区与采集状态
//   mt9v03x_image      必须落在 xdata。本库工程 MemoryModel=4，全局变量默认进 xdata。
//                      手册已确认：内部 XRAM 只有 32K，有效地址范围 0000H~7FFFH。
//                      188×120 = 22,560B 放得下；188×120 双缓冲 45,120B 放不下。
//   finish_flag        DMA 完成标志，主循环读到后自己清 0
//   dma_done           最近一帧 DMA_LCM_DONE 实测值，正常应等于 MT9V03X_IMAGE_SIZE（P0 验收项）
//   done_count         DMA 完成次数
//   drop_count         上一帧 DMA 还没完成就来了新帧，被丢掉的帧数（>0 说明读+算法超时）
//   ovw_count          DMA_LCM_STA.TXOVW 被置位的次数。手册 §34.11.4：DMA 传输过程中 CPU 写
//                      LCMIFDATL/DATH 会导致传输失败并置 TXOVW。>0 说明这一帧数据不可信
//-------------------------------------------------------------------------------------------------------------------
extern vuint8   mt9v03x_finish_flag;
extern uint8    mt9v03x_image[MT9V03X_H][MT9V03X_W];

extern uint8    mt9v03x_rck_reset_mode;                             // 见 MT9V03X_RCK_MODE_xxx
extern uint8    mt9v03x_lcm_read_cmd;                               // 见 MT9V03X_LCM_CMD_xxx
extern uint8    mt9v03x_lcm_setupt;                                 // 建立时间，写入 LCMIFCFG2 BIT4:2
extern uint8    mt9v03x_lcm_holdt;                                  // 保持时间，写入 LCMIFCFG2 BIT1:0

extern vuint16  mt9v03x_dma_done;
extern vuint16  mt9v03x_done_count;
extern vuint16  mt9v03x_drop_count;
extern vuint16  mt9v03x_ovw_count;


void    mt9v03x_vsync_handler        (void);
void    mt9v03x_dma_handler          (void);

uint8   mt9v03x_set_exposure_time    (uint16 light);
uint8   mt9v03x_set_reg              (uint8 addr, uint16 dat);
uint8   mt9v03x_init                 (void);

//-------------------------------------------------------------------------------------------------------------------
// P0 调试接口：不重新初始化即可切换读模式 / RCK 复位方式 / 读时序，用于 A–D 阶段对照测试
//-------------------------------------------------------------------------------------------------------------------
void    mt9v03x_set_lcm_read_cmd     (uint8 cmd);                   // 写 mt9v03x_lcm_read_cmd 并立即写 LCMIFCR
void    mt9v03x_set_rck_reset_mode   (uint8 mode);                  // 切换 mt9v03x_rck_reset_mode
void    mt9v03x_set_lcm_timing       (uint8 setupt, uint8 holdt);   // 改 SETUPT/HOLDT 并重写 LCMIFCFG2
uint16  mt9v03x_get_dma_done         (void);                        // 读 DMA_LCM_DONE 当前值

#endif
