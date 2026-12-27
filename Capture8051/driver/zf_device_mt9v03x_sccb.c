/* R9 distribution, 2026-12-27: adapted for AI8051U capture. SPDX-License-Identifier: GPL-3.0-or-later */
/*********************************************************************************************************************
* AI8051U Opensourec Library 即（AI8051U 开源库）是一个基于官方 SDK 接口的第三方开源库
* Copyright (c) 2025 SEEKFREE 逐飞科技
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
* 文件名称          zf_device_mt9v03x_sccb.c
* 公司名称          成都逐飞科技有限公司
* 版本信息          查看 libraries/doc 文件夹内 version 文件 版本说明
* 开发环境          MDK FOR C251
* 适用平台          AI8051U
* 店铺链接          https://seekfree.taobao.com/
*
* 修改记录
* 日期              作者           备注
* 2026-12-04        -              由 zf_device_mt9v03x_dma.LIB 行为重建 C（mt9v03x_sccb.c）移植
********************************************************************************************************************/

#include "zf_common_typedef.h"
#include "zf_device_mt9v03x_dma.h"
#include "zf_driver_soft_iic.h"

#define MT9V034_ID  0x1324u
#define SENSOR_HZ   27000000L
#define LOCK_REG    0xfeu
#define UNLOCK_KEY  0xbeefu
#define LOCK_KEY    0xdeadu

static soft_iic_info_struct mt9v03x_iic_inf_struct;
static int16 mt9v03x_h_blank, mt9v03x_v_blank, mt9v03x_row;
static int16 mt9v03x_auto_exp, mt9v03x_exp_time;

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     MT9V034 双字节寄存器写（高字节写寄存器地址，低字节写 0xF0）
// 返回参数     void
// 使用示例     内部使用
// 备注信息     MT9V034 的 SCCB 双字节访问方式，不能拆成两次 8 位写
//-------------------------------------------------------------------------------------------------------------------
static void mt9v03x_write_word_sccb (uint8 reg, uint16 dat)
{
    soft_iic_sccb_write_register(&mt9v03x_iic_inf_struct, reg, (uint8)(dat >> 8));
    soft_iic_sccb_write_register(&mt9v03x_iic_inf_struct, 0xf0, (uint8)dat);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     MT9V034 双字节寄存器读
// 返回参数     uint16          读回的 16bit 数据
// 使用示例     内部使用
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
static uint16 mt9v03x_read_word_sccb (uint8 reg)
{
    uint16 high = soft_iic_sccb_read_register(&mt9v03x_iic_inf_struct, reg);
    uint8  low  = soft_iic_sccb_read_register(&mt9v03x_iic_inf_struct, 0xf0);
    return (high << 8) | low;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     写一个双字节寄存器并回读校验
// 返回参数     uint8           0-成功 1-失败
// 使用示例     内部使用
// 备注信息     与原库一致：最多尝试 2 轮，每轮回读 5 次
//-------------------------------------------------------------------------------------------------------------------
static uint8 mt9v03x_write_and_check_word_sccb (uint8 reg, uint16 dat)
{
    uint8 attempt, poll;

    for (attempt = 0; attempt < 2; ++ attempt)
    {
        mt9v03x_write_word_sccb(reg, dat);
        for (poll = 0; poll < 5; ++ poll)
        {
            if (mt9v03x_read_word_sccb(reg) == dat)
            {
                return 0;
            }
        }
    }
    return 1;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     读取并校验传感器 ID
// 返回参数     uint16          0-未识别 其他-传感器 ID
// 使用示例     内部使用
// 备注信息     接受 0x1324 / 0x1311 / 0x1313
//-------------------------------------------------------------------------------------------------------------------
static uint16 probe_id (uint8 attempts)
{
    uint16 id;

    do
    {
        id = mt9v03x_read_word_sccb(0);
        if (id == MT9V034_ID || id == 0x1311u || id == 0x1313u)
        {
            return id;
        }
    } while (-- attempts);

    return 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风 ID 检查
// 参数说明     *soft_iic_obj   外部传入的软 IIC 结构体（只取 delay/scl/sda）
// 返回参数     unsigned char   0-成功 1-失败
// 使用示例     内部使用，用户无需关心
// 备注信息     这里复制引脚和延时到内部结构体，之后 SCCB 全部用内部结构体（地址 0x5c）
//-------------------------------------------------------------------------------------------------------------------
unsigned char mt9v03x_sccb_check_id (void *soft_iic_obj)
{
    const soft_iic_info_struct *bus = (const soft_iic_info_struct *)soft_iic_obj;

    mt9v03x_iic_inf_struct.addr    = 0x5c;
    mt9v03x_iic_inf_struct.delay   = bus->delay;
    mt9v03x_iic_inf_struct.scl_pin = bus->scl_pin;
    mt9v03x_iic_inf_struct.sda_pin = bus->sda_pin;

    return probe_id(21) == 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     根据请求的输出尺寸决定传感器窗口与 binning
// 返回参数     uint16          传感器窗口尺寸
// 备注信息     <= 全幅/4 用 4×4 binning；<= 全幅/2 用 2×2；否则 1×1
//-------------------------------------------------------------------------------------------------------------------
static uint16 sensor_extent (uint16 requested, uint16 full, uint16 *bin_code)
{
    if (requested <= full / 4u)
    {
        *bin_code = 2;
        return requested * 4u;
    }
    if (requested <= full / 2u)
    {
        *bin_code = 1;
        return requested * 2u;
    }
    *bin_code = 0;
    return requested <= full ? requested : 0;
}

static int16 clamp_s16 (int16 value, int16 low, int16 high)
{
    return value < low ? low : (value > high ? high : value);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     按 27MHz 像素时钟计算 H/V 消隐，并把 FPS 钳到 500 以内
// 备注信息     行时间 = width + h_blank；最小行时间决定 FPS 上限
//-------------------------------------------------------------------------------------------------------------------
static void set_blanking (uint16 fps, uint16 rows, uint16 width,
                          int16 min_vblank, int16 max_vblank, int16 min_hblank)
{
    uint16 line = (uint16)(width + (uint16)mt9v03x_h_blank);
    uint16 min_lines = (uint16)(rows + (uint16)min_vblank);
    uint16 max_fps, lines_per_frame;
    int32  clocks, divisor;

    divisor = (int32)((uint32)min_lines * line + 4u);
    max_fps = (uint16)(SENSOR_HZ / divisor);
    if (max_fps > 500u)
    {
        max_fps = 500;
    }
    if (fps > max_fps)
    {
        fps = max_fps;
    }

    clocks = SENSOR_HZ / (int32)fps - 4L;
    mt9v03x_v_blank = clamp_s16((int16)((uint16)(clocks / (int32)line) - rows),
                                min_vblank, max_vblank);
    lines_per_frame = (uint16)(rows + (uint16)mt9v03x_v_blank);
    mt9v03x_h_blank = clamp_s16((int16)((uint16)(clocks / (int32)lines_per_frame) - width),
                                min_hblank, 1023);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     按分辨率/帧率限制最大曝光时间
//-------------------------------------------------------------------------------------------------------------------
static uint16 limit_exposure (uint16 light, uint16 rows)
{
    uint16 maximum = (uint16)(rows + (uint16)mt9v03x_v_blank - 2u);
    return light > maximum ? maximum : light;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     按配置表设置 MT9V034 全部寄存器
// 参数说明     buff            配置表 buff[10][2]，只用 1-8 项
// 返回参数     unsigned char   累加的错误数，0-全部成功
// 使用示例     mt9v03x_sccb_set_config(&mt9v03x_set_confing_buffer[0][0]);
// 备注信息     直接 SCCB 路径不发 INIT 命令；INIT 是 UART 模块协议的事
//-------------------------------------------------------------------------------------------------------------------
unsigned char mt9v03x_sccb_set_config (const short int buff[10][2])
{
    uint16 auto_exp = (uint16)buff[1][1];
    uint16 exposure = (uint16)buff[2][1];
    uint16 fps      = (uint16)buff[3][1];
    uint16 cols     = (uint16)buff[4][1];
    uint16 rows     = (uint16)buff[5][1];
    int16  x_offset = buff[6][1], y_offset = buff[7][1];
    uint16 gain     = (uint16)buff[8][1];
    uint16 id, width, height, row_bin, col_bin, binning;
    int16  x_margin, y_margin;
    int32  samples;
    uint8  errors = 0;

#ifdef CAPTURE_BOARD_R5
    if (buff[3][1] <= 0 || !cols || cols > 752 || !rows || rows > 480)
        return 1;
#endif
    mt9v03x_write_word_sccb(LOCK_REG, UNLOCK_KEY);
    mt9v03x_write_word_sccb(0x0c, 3);
    id = probe_id(20);
#ifdef CAPTURE_BOARD_R5
    if (id != MT9V034_ID)
    {
        mt9v03x_write_word_sccb(LOCK_REG, LOCK_KEY);
#else
    if (id == 0)
    {
#endif
        return 1;
    }

    height = sensor_extent(rows, 480, &row_bin);
    width  = sensor_extent(cols, 752, &col_bin);
    binning = row_bin | (col_bin << 2);
    mt9v03x_h_blank = (int16)(846u - width);
    if (id == MT9V034_ID)
    {
        errors += mt9v03x_write_and_check_word_sccb(0x07, 0x8388);
        set_blanking(fps, rows, width, 2, 0x7e20, 61);
    }
    else
    {
        set_blanking(fps, rows, width, 4, 3000, 43);
    }
    exposure = limit_exposure(exposure, rows);
    x_margin = (int16)((752u - width) / 2u);
    y_margin = (int16)((480u - height) / 2u);
    x_offset = clamp_s16(x_offset, -x_margin, x_margin);
    y_offset = clamp_s16(y_offset, -y_margin, y_margin);

    errors += mt9v03x_write_and_check_word_sccb(0x1b, 1);
    errors += mt9v03x_write_and_check_word_sccb(0x01, (uint16)(1 + x_margin - x_offset));
    errors += mt9v03x_write_and_check_word_sccb(0x02, (uint16)(4 + y_margin + y_offset));
    errors += mt9v03x_write_and_check_word_sccb(0x03, height);
    errors += mt9v03x_write_and_check_word_sccb(0x04, width);
    errors += mt9v03x_write_and_check_word_sccb(0x05, (uint16)mt9v03x_h_blank);
    errors += mt9v03x_write_and_check_word_sccb(0x06, (uint16)mt9v03x_v_blank);
    errors += mt9v03x_write_and_check_word_sccb(0x0a, 0x0164);
    errors += mt9v03x_write_and_check_word_sccb(0x08, 0x01bb);
    errors += mt9v03x_write_and_check_word_sccb(0x09, 0x01d9);
    if (!auto_exp)
    {
        errors += mt9v03x_write_and_check_word_sccb(0x0b, exposure);
    }
    errors += mt9v03x_write_and_check_word_sccb(0x0d, 0x0330 | binning);
    errors += mt9v03x_write_and_check_word_sccb(0x31, 0x27);
    errors += mt9v03x_write_and_check_word_sccb(0x32, 0x1a);
    errors += mt9v03x_write_and_check_word_sccb(0x33, 5);
    errors += mt9v03x_write_and_check_word_sccb(0x35, gain);
    if (id == MT9V034_ID)
    {
        errors += mt9v03x_write_and_check_word_sccb(0x72, binning >= 4u ? 0x10 : 0);
    }
    errors += mt9v03x_write_and_check_word_sccb(0x0f, id == MT9V034_ID ? 0x0101 : 0x0011);
    errors += mt9v03x_write_and_check_word_sccb(0x47, 0x81);
    errors += mt9v03x_write_and_check_word_sccb(0x48, id == MT9V034_ID ? 0xec : 0xe7);
    errors += mt9v03x_write_and_check_word_sccb(0x07, 0x0388);
    errors += mt9v03x_write_and_check_word_sccb(0x1c, 0x0303);
    errors += mt9v03x_write_and_check_word_sccb(0x2c, 3);
    if (!auto_exp)
    {
        errors += mt9v03x_write_and_check_word_sccb(0xaf, 0);
    }
    else
    {
        errors += mt9v03x_write_and_check_word_sccb(0xa5, auto_exp);
        errors += mt9v03x_write_and_check_word_sccb(0xa6, 2);
        errors += mt9v03x_write_and_check_word_sccb(0xa8, 2);
        samples = (int32)((uint32)cols * rows) / 4L;
        errors += mt9v03x_write_and_check_word_sccb(0xb0,
                    samples >= 65536L ? 0xffffu : (uint16)samples);
        errors += mt9v03x_write_and_check_word_sccb(0xae, 20);
        errors += mt9v03x_write_and_check_word_sccb(0xaf, 0x0101);
        errors += mt9v03x_write_and_check_word_sccb(0xad, exposure);
    }
    mt9v03x_auto_exp = (int16)auto_exp;
    mt9v03x_exp_time = (int16)exposure;
    mt9v03x_row      = (int16)rows;
    mt9v03x_write_word_sccb(LOCK_REG, LOCK_KEY);
    return errors;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     单独设置曝光时间（不重配其它寄存器）
// 参数说明     light           设定曝光时间，超出上限会被钳位
// 返回参数     unsigned char   0-成功 1-失败
// 使用示例     mt9v03x_sccb_set_exposure_time(100);
// 备注信息     用的是本次传入的新值，不是上一次的曝光值；自动曝光开启时写 0xAD，否则写 0x0B
//-------------------------------------------------------------------------------------------------------------------
unsigned char mt9v03x_sccb_set_exposure_time (unsigned short int light)
{
    uint8 error;

    mt9v03x_exp_time = (int16)limit_exposure(light, (uint16)mt9v03x_row);
    mt9v03x_write_word_sccb(LOCK_REG, UNLOCK_KEY);
    error = mt9v03x_write_and_check_word_sccb(mt9v03x_auto_exp ? 0xad : 0x0b,
                                              (uint16)mt9v03x_exp_time);
    mt9v03x_write_word_sccb(LOCK_REG, LOCK_KEY);
    return error;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     写单个传感器寄存器（带解锁/回锁）
// 参数说明     addr            寄存器地址
// 参数说明     dat             16bit 数据
// 返回参数     unsigned char   0-成功 1-失败
// 使用示例     mt9v03x_sccb_set_reg(0x0d, 0x0330);
// 备注信息
//-------------------------------------------------------------------------------------------------------------------
unsigned char mt9v03x_sccb_set_reg (unsigned char addr, unsigned short int dat)
{
    uint8 error;

    mt9v03x_write_word_sccb(LOCK_REG, UNLOCK_KEY);
    error = mt9v03x_write_and_check_word_sccb(addr, dat);
    mt9v03x_write_word_sccb(LOCK_REG, LOCK_KEY);
    return error;
}
