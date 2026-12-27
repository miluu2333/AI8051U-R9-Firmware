/* R9 distribution, 2026-12-27: adapted for AI8051U capture. SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef _zf_device_mt9v03x_dma_h
#define _zf_device_mt9v03x_dma_h


#include "zf_common_debug.h"
#include "zf_common_clock.h"


//-------------------------------------------------------------------------------------------------------------------
// LCM: P2 数据，P3.7 RD，P3.6 WR 与 P4.5 RS 也须保留。
// 位寻址脉冲不能换成函数调用。初始化与 ISR 共用同一端口编号。
#define FIFO_VSY_PIN  IO_P33
#define FIFO_RCK_PIN  IO_P37
#define FIFO_WE_PIN   IO_P03
#define FIFO_WRST_PIN IO_P05
#define FIFO_OE_PIN   IO_P07
#define FIFO_RRST_PIN IO_P46
#define VSYNC_LEVEL   P33
#define FIFO_RCK      P37
#define FIFO_WE       P03
#define FIFO_WRST     P05
#define FIFO_OE       P07
#define FIFO_RRST     P46

// 函数简介     总钻风内部接口
// 返回参数     void
// 使用示例     内部使用，用户无需关心
// 备注信息     
//-------------------------------------------------------------------------------------------------------------------
unsigned char   mt9v03x_sccb_check_id           (void *soft_iic_obj);
unsigned char   mt9v03x_sccb_set_config         (const short int buff[10][2]);
unsigned char   mt9v03x_sccb_set_exposure_time  (unsigned short int light);
unsigned char   mt9v03x_sccb_set_reg            (unsigned char addr, unsigned short int dat);


//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风场中断回调函数
// 返回参数     void
// 使用示例     
// 备注信息     内部使用，用户无需关心
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_vsync_handler(void);

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风DMA完成中断回调函数
// 返回参数     void
// 使用示例     
// 备注信息     内部使用，用户无需关心
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_dma_handler(void);

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风DMA初始化
// 参数说明     image_addr            图像缓冲区地址（必须位于 xdata）
// 参数说明     image_size            一帧字节数，例如 188*120=22560
// 参数说明     value                 LCM 时钟分频值，写入 LCMIFPSCR（2→SYSclk/3）
// 参数说明     isr_priority          中断优先级，抢占式，0-3,3为最高
// 参数说明     dma_priority          DMA优先级，0-3,3为最高
// 返回参数     void
// 使用示例     mt9v03x_dma_init((uint8 *)&mt9v03x_image[0][0], MT9V03X_IMAGE_SIZE, 2, 3, 3);
// 备注信息     
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_dma_init(unsigned char  *image_addr, uint32 image_size,unsigned char value, unsigned char isr_priority, unsigned char  dma_priority);

#endif
