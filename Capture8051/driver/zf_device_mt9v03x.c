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
* 文件名称          zf_device_mt9v03x.c
* 公司名称          成都逐飞科技有限公司
* 版本信息          查看 libraries/doc 文件夹内 version 文件 版本说明
* 开发环境          MDK FOR C251
* 适用平台          AI8051U
* 店铺链接          https://seekfree.taobao.com/
*
* 修改记录
* 日期              作者           备注
* 2026-12-04        -              由 STC32G144K 开源库 zf_device_mt9v03x.c 移植
********************************************************************************************************************/


#include "zf_common_typedef.h"
#include "zf_common_clock.h"

#include "zf_driver_gpio.h"
#include "zf_driver_soft_iic.h"
#include "zf_driver_delay.h"
#include "zf_driver_exti.h"
#include "zf_common_interrupt.h"

#include "zf_device_mt9v03x.h"
#include "zf_device_mt9v03x_dma.h"



// 需要设置的摄像头参数 根据需求自行修改参数
const int16 mt9v03x_set_confing_buffer[MT9V03X_CONFIG_FINISH][2]=
{
    {MT9V03X_INIT,              0},                                     // 摄像头初始化初始化

    {MT9V03X_AUTO_EXP,          MT9V03X_AUTO_EXP_DEF},                  // 自动曝光功能
    {MT9V03X_EXP_TIME,          MT9V03X_EXP_TIME_DEF},                  // 曝光时间
    {MT9V03X_FPS,               MT9V03X_FPS_DEF},                       // 图像帧率
    {MT9V03X_SET_COL,           MT9V03X_W},                             // 图像宽度
    {MT9V03X_SET_ROW,           MT9V03X_H},                             // 图像高度
    {MT9V03X_LR_OFFSET,         MT9V03X_LR_OFFSET_DEF},                 // 图像左右偏移量
    {MT9V03X_UD_OFFSET,         MT9V03X_UD_OFFSET_DEF},                 // 图像上下偏移量
    {MT9V03X_GAIN,              MT9V03X_GAIN_DEF},                      // 图像增益
};

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置摄像头曝光时间
// 参数说明     light           设定曝光时间
// 返回参数     uint8           1-失败 0-成功
// 使用示例     mt9v03x_set_exposure_time(100);                 // 调用该函数前请先初始化摄像头
// 备注信息     曝光时间越大图像越亮
//              摄像头收到的数据分别计FPS，如果曝光时间大于设置的数据过多
//              那么摄像头将会限制这个最大值
//-------------------------------------------------------------------------------------------------------------------
uint8 mt9v03x_set_exposure_time (uint16 light)
{
    uint8 return_state = mt9v03x_sccb_set_exposure_time(light);
    return return_state;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     设置摄像头内部的寄存器读写数据
// 参数说明     addr            摄像头内部寄存器地址
// 参数说明     dat             需要写入的数据
// 返回参数     uint8           1-失败 0-成功
// 使用示例     mt9v03x_set_reg(addr, dat);                    // 调用该函数前请先初始化摄像头
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
uint8 mt9v03x_set_reg (uint8 addr, uint16 dat)
{
    uint8 return_state = mt9v03x_sccb_set_reg(addr, dat);
    return return_state;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     MT9V03X SCCB 初始化
// 参数说明     void
// 返回参数     uint8           0-成功 x-失败
// 使用示例     mt9v03x_sccb_init();
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
uint8 mt9v03x_sccb_init (void)
{
    uint8 return_state = 1;
    soft_iic_info_struct mt9v03x_iic_struct;


    soft_iic_init(
        &mt9v03x_iic_struct, 0,
        MT9V03X_COF_IIC_DELAY,
        MT9V03X_COF_IIC_SCL,
        MT9V03X_COF_IIC_SDA);

    if(!mt9v03x_sccb_check_id(&mt9v03x_iic_struct))
    {
        /* C251 treats a matrix parameter as a pointer to its first scalar. */
#ifdef __C251__
        return_state = mt9v03x_sccb_set_config(&mt9v03x_set_confing_buffer[0][0]);
#else
        return_state = mt9v03x_sccb_set_config(mt9v03x_set_confing_buffer);
#endif
    }

    return return_state;
}


//-------------------------------------------------------------------------------------------------------------------
// 函数简介     MT9V03X 摄像头初始化
// 参数说明     void
// 返回参数     uint8           0-成功 x-失败
// 使用示例     mt9v03x_init();
// SCCB P1.0/P1.1，FIFO 见 zf_device_mt9v03x_dma.h；INT1 双边沿。
uint8 mt9v03x_init (void)
{
    uint8 return_state = 0;

#ifdef CAPTURE_BOARD_R5
    /* Disable reads and writes even if the camera fails to answer. */
    gpio_init(FIFO_OE_PIN,   GPO, 1, GPO_PUSH_PULL);
    gpio_init(FIFO_WE_PIN,   GPO, 0, GPO_PUSH_PULL);
    gpio_init(FIFO_WRST_PIN, GPO, 0, GPO_PUSH_PULL);
#endif
    return_state = mt9v03x_sccb_init();

    if(!return_state)
    {
        gpio_init(MT9V03X_D0_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D1_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D2_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D3_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D4_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D5_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D6_PIN, GPI, GPIO_LOW, GPI_PULL_UP);
        gpio_init(MT9V03X_D7_PIN, GPI, GPIO_LOW, GPI_PULL_UP);

#ifndef CAPTURE_BOARD_R5
        gpio_init(FIFO_WE_PIN,   GPO, 0, GPO_PUSH_PULL);
        gpio_init(FIFO_WRST_PIN, GPO, 1, GPO_PUSH_PULL);
        gpio_init(FIFO_RCK_PIN,  GPO, 1, GPO_PUSH_PULL);
        gpio_init(FIFO_OE_PIN,   GPO, 0, GPO_PUSH_PULL);
#else
        gpio_init(FIFO_RCK_PIN,  GPO, 1, GPO_PUSH_PULL);
#endif
        gpio_init(FIFO_RRST_PIN, GPO, 1, GPO_PUSH_PULL);
        gpio_init(FIFO_VSY_PIN,  GPI, 1, GPI_PULL_UP);

        // 默认中断优先级最高，DMA优先级最高
        // 单片机读取摄像头数据约 3ms（STC32G 32MHz LCM 实测）
        // 注意：这里之后不要再 gpio_init(FIFO_RCK_PIN)，否则会把 P3.7 从 LCM_RD 抢回 GPIO
        mt9v03x_dma_init((uint8 *)&mt9v03x_image[0][0], MT9V03X_IMAGE_SIZE, MT9V03X_LCM_PSCR_DEFAULT, 3, 3);

        int1_irq_handler = mt9v03x_vsync_handler;
        exti_init(INT1_P33, EXTI_TRIGGER_BOTH);                     // 内部已 gpio_init + exti_enable
        // 默认中断优先级最高
        interrupt_set_priority(INT1_IRQn, 3);
    }

    return return_state;
}
