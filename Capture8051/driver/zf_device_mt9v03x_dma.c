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
* 文件名称          zf_device_mt9v03x_dma.c
* 公司名称          成都逐飞科技有限公司
* 版本信息          查看 libraries/doc 文件夹内 version 文件 版本说明
* 开发环境          MDK FOR C251
* 适用平台          AI8051U
* 店铺链接          https://seekfree.taobao.com/
*
* 修改记录
* 日期              作者           备注
* 2026-12-04        -              由 STC32G144K 开源库 zf_device_mt9v03x_dma.LIB 的行为重建 C 移植
********************************************************************************************************************/

#include "zf_common_typedef.h"
#include "zf_device_mt9v03x.h"
#include "zf_device_mt9v03x_dma.h"


//-------------------------------------------------------------------------------------------------------------------
// 图像缓冲区（必须位于 xdata，见 zf_device_mt9v03x.h 里的说明）
uint8   mt9v03x_image[MT9V03X_H][MT9V03X_W];
vuint8  mt9v03x_finish_flag;

uint8   mt9v03x_rck_reset_mode = MT9V03X_RCK_MODE_DEFAULT;
uint8   mt9v03x_lcm_read_cmd   = MT9V03X_LCM_CMD_DEFAULT;
uint8   mt9v03x_lcm_setupt     = MT9V03X_LCM_SETUPT_DEFAULT;
uint8   mt9v03x_lcm_holdt      = MT9V03X_LCM_HOLDT_DEFAULT;

vuint16 mt9v03x_dma_done;
vuint16 mt9v03x_done_count;
vuint16 mt9v03x_drop_count;
vuint16 mt9v03x_ovw_count;

static  uint8   get_sensor_flag;                                    // 本帧已经过 VSY 高电平（读指针已复位）
static  uint8   dma_busy;                                           // DMA 正在搬这一帧
static  uint16  frame_amt;                                          // 整帧 AMT 寄存器值（字节数-1）
static  uint16  frame_rxa;                                          // 整帧目标缓冲区 16 位地址
static  uint16  frame_size;                                         // 整帧字节数
static  uint8   dummy_buf[2];                                       // 2 字节 dummy DMA 的落点


//-------------------------------------------------------------------------------------------------------------------
// 函数简介     读 DMA_LCM_DONE（已完成字节数）
// 返回参数     uint16          最近一次传输已完成的字节数
// 使用示例     if(mt9v03x_get_dma_done() == MT9V03X_IMAGE_SIZE) ...
// 备注信息     P0 验收项：DONE 必须等于 W×H，只看 DMA 中断不能证明读满
//-------------------------------------------------------------------------------------------------------------------
uint16 mt9v03x_get_dma_done (void)
{
    return ((uint16)DMA_LCM_DONEH << 8) | (uint16)DMA_LCM_DONE;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     恢复整帧 DMA 的 AMT/RXA
// 返回参数     void
// 使用示例     内部使用
// 备注信息     dummy DMA 会临时改掉 AMT/RXA，必须恢复，否则下一次整帧触发只搬 2 字节
//-------------------------------------------------------------------------------------------------------------------
static void mt9v03x_restore_frame_dma (void)
{
    DMA_LCM_AMTH = (uint8)(frame_amt >> 8);
    DMA_LCM_AMT  = (uint8)(frame_amt);
    DMA_LCM_RXAH = (uint8)(frame_rxa >> 8);
    DMA_LCM_RXAL = (uint8)(frame_rxa);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     用 2 字节 dummy DMA 产生两个 RD 脉冲（MT9V03X_RCK_MODE_DUMMY_DMA）
// 返回参数     void
// 使用示例     内部使用
// 备注信息     P3.7 被 LCM 接管、GPIO 写不动时的软件解法，不需要改板（ECN §2.3 方案 A）。
//              RRST=0 期间的这两个 RD 就是"读指针复位脉冲"——FIFO 复位靠 RRST 低电平期间数读时钟，
//              跟 GPIO 模式打的两个脉冲在数量/相对位置上完全等价，区别只是由 LCM 硬件产生。
//              此时 FIFO 输出的是复位过程中的无效字节，落到 dummy_buf 里丢掉即可，
//              它不会被算进后面整帧的 W×H 里，所以不存在"每帧丢 2 个像素"。
//              必须确认：脉冲宽度/间隔满足 FIFO 的 tRRST/tRC，这一点只能示波器量。
//-------------------------------------------------------------------------------------------------------------------
static void mt9v03x_dummy_read_2byte (void)
{
    uint16 guard = 0;
    uint8  cfg   = DMA_LCM_CFG;

    DMA_LCM_CFG = (uint8)(cfg & 0x7F);                              // 关 LCMIE：2 字节完成不能进整帧完成处理
    DMA_LCM_AMTH = 0;
    DMA_LCM_AMT  = 1;                                               // AMT+1 = 2 字节
    DMA_LCM_RXAH = (uint8)((uint16)(uint32)dummy_buf >> 8);
    DMA_LCM_RXAL = (uint8)((uint16)(uint32)dummy_buf);
    DMA_LCM_STA  = 0;
    DMA_LCM_CR   = 0x89;                                            // ENLCM | TRIGRD | CLRFIFO

    while (mt9v03x_get_dma_done() < 2)                              // 13MHz 下两个字节不到 1us
    {
        if (++ guard == 0)                                          // 超时保护，避免死等
        {
            break;
        }
    }
    DMA_LCM_STA  = 0;
    DMA_LCM_CFG  = cfg;
    mt9v03x_restore_frame_dma();
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     FIFO 读指针复位：RRST=0 期间打两个 RCK
// 返回参数     void
// 使用示例     内部使用（R5 在 VSY 下降沿、旧版在上升沿）
// 备注信息     三种方式见 MT9V03X_RCK_MODE_xxx；默认关闭 LCM 后用 P3.7 输出脉冲
//-------------------------------------------------------------------------------------------------------------------
static void mt9v03x_reset_read_pointer (void)
{
    switch (mt9v03x_rck_reset_mode)
    {
        case MT9V03X_RCK_MODE_LCM_OFF:                              // 先关 LCM 让出 P3.7
            LCMIFCR = 0x00;
            FIFO_RCK = 0;   FIFO_RCK = 1;
            FIFO_RCK = 0;   FIFO_RCK = 1;
            LCMIFCR = mt9v03x_lcm_read_cmd;
            break;

        case MT9V03X_RCK_MODE_DUMMY_DMA:                            // 用 LCM DMA 自己打脉冲
            mt9v03x_dummy_read_2byte();
            break;

        case MT9V03X_RCK_MODE_GPIO:
        default:                                                    // STC32G 原库做法
            FIFO_RCK = 0;   FIFO_RCK = 1;
            FIFO_RCK = 0;   FIFO_RCK = 1;
            break;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风场中断回调函数
// 返回参数     void
// 使用示例     由 INT1（P3.3 双边沿）中断调用
// 旧版时序     VSY 高：允许 HREF 门控写、释放 /WRST、复位读指针（两个 RCK）
//              VSY 低：禁止写、触发 LCM DMA、拉低 /WRST
//-------------------------------------------------------------------------------------------------------------------
#ifdef CAPTURE_BOARD_R5
/* AL422B section 8.3.2. P0.7 drives BOTH /RE and /OE.
 * /RE must remain high at the rising edge of /RRST. */
void mt9v03x_vsync_handler (void)
{
    if (VSYNC_LEVEL)
    {
        if (dma_busy || mt9v03x_finish_flag || get_sensor_flag)
        {
            FIFO_WE = 0;
            if (!dma_busy) FIFO_WRST = 0;
            get_sensor_flag = 0;
            mt9v03x_drop_count ++;
            return;
        }
        FIFO_OE = 1;
        FIFO_WRST = 1;
        FIFO_WE = 1;
        get_sensor_flag = 1;
    }
    else if (get_sensor_flag)
    {
        FIFO_WE = 0;
        get_sensor_flag = 0;
        /* Reset only after this frame has been written, before starting RD. */
        FIFO_RRST = 0;
        mt9v03x_reset_read_pointer();
        FIFO_RRST = 1;
        FIFO_OE = 0;
        DMA_LCM_STA = 0;
        dma_busy = 1;
        DMA_LCM_CR = 0x89;
    }
}

void mt9v03x_dma_handler (void)
{
    uint8 sta = DMA_LCM_STA;
    DMA_LCM_STA = 0;
    if (!dma_busy || !(sta & 3)) return;
    FIFO_OE = 1;
    FIFO_WRST = 0;
    mt9v03x_dma_done = mt9v03x_get_dma_done();
    if (sta & 2) mt9v03x_ovw_count ++;
    mt9v03x_done_count ++;
    mt9v03x_finish_flag = ((sta & 3) == 1 && mt9v03x_dma_done == frame_size);
    if (!mt9v03x_finish_flag) mt9v03x_drop_count ++;
    dma_busy = 0;
}
#else
void mt9v03x_vsync_handler (void)
{
    if (VSYNC_LEVEL)
    {
        if (dma_busy || mt9v03x_finish_flag) { get_sensor_flag = 0; FIFO_WE = 0; return; }
        FIFO_WE   = 1;
        FIFO_WRST = 1;
        FIFO_RRST = 0;
        mt9v03x_reset_read_pointer();                               // 两个 RCK 必须落在 RRST=0 期间
        FIFO_RRST = 1;
        get_sensor_flag = 1;
    }
    else
    {
        if (get_sensor_flag)
        {
            if (dma_busy)
            {
                /* 上一帧还在搬：这次不启动，避免 DMA 把正在读的缓冲区改写 */
                if (mt9v03x_get_dma_done() >= frame_size)
                {
                    mt9v03x_dma_handler();                          // 已读满但中断没到，补一次完成处理
                }
                else
                {
                    mt9v03x_drop_count ++;
                    get_sensor_flag = 0;
                    return;
                }
            }
            FIFO_WE    = 0;
            dma_busy   = 1;
            DMA_LCM_CR = 0x89;                                      // ENLCM | TRIGRD | CLRFIFO
            FIFO_WRST  = 0;                                         // 触发之后再拉低，与 STC32G 原库一致
        }
        get_sensor_flag = 0;
    }
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风DMA完成中断回调函数
// 返回参数     void
// 使用示例     由 DMA_LCM 中断（向量 58）调用
// 备注信息     手册 §34.11.4：DMA_LCM_STA 的 BIT0=LCMIF（完成标志）、BIT1=TXOVW（数据覆盖标志），
//              两个都需要软件清零。原库直接写 0，这里先读一次，把 TXOVW 记进 ovw_count——
//              TXOVW 置位说明这一帧传输失败，不能当正常帧用。
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_dma_handler (void)
{
    uint8 sta = DMA_LCM_STA;

    mt9v03x_dma_done = mt9v03x_get_dma_done();
    if (sta & 0x02)                                                 // TXOVW
    {
        mt9v03x_ovw_count ++;
    }
    DMA_LCM_STA = 0;                                                // 写 0 清 LCMIF 和 TXOVW
    dma_busy    = 0;
    mt9v03x_done_count ++;
    mt9v03x_finish_flag = (mt9v03x_dma_done >= frame_size && !(sta & 2));
}
#endif

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     总钻风DMA初始化
// 参数说明     image_addr            图像缓冲区地址（必须位于 xdata）
// 参数说明     image_size            一帧字节数
// 参数说明     value                 LCM 时钟分频值（写入 LCMIFPSCR）
// 参数说明     isr_priority          中断优先级 0-3
// 参数说明     dma_priority          DMA 优先级 0-3
// 返回参数     void
// 使用示例     mt9v03x_dma_init((uint8 *)&mt9v03x_image[0][0], MT9V03X_IMAGE_SIZE, 2, 3, 3);
// 备注信息     寄存器取值全部对照 AI8051U 手册 §33.2 / §34.11 核实过，不再依赖"读回写"这种隐含前提
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_dma_init (unsigned char *image_addr, uint32 image_size,
                       unsigned char value, unsigned char isr_priority,
                       unsigned char dma_priority)
{
    uint16 last = (uint16)(image_size - 1UL);
    uint16 dest = (uint16)(uint32)image_addr;

    frame_size = (uint16)image_size;
    frame_amt  = last;
    frame_rxa  = dest;

    get_sensor_flag = 0;
    dma_busy        = 0;
    mt9v03x_finish_flag = 0;
    mt9v03x_dma_done    = 0;
    mt9v03x_done_count  = 0;
    mt9v03x_drop_count  = 0;
    mt9v03x_ovw_count   = 0;

#if (MT9V03X_DEBUG_ENABLE)
    printf("SEEKFREE AI8051U MT9V03X DMA \r\n");
#endif

    /* LCMIFCFG（手册 §33.2.1，复位值 0x00）显式写死，不靠读回写：
     *   LCMIFIE   = 0  不用 LCM 接口自身中断（向量 59），完成中断走 DMA_LCM（向量 58）
     *   LCMIFDPS  = 00 8 位数据口 = P2[7:0]
     *   D16_D8    = 0  8 位数据宽度
     *   M68_I80   = 0  i8080 模式 */
    LCMIFCFG  = 0x00;

    /* LCMIFCFG2（手册 §33.2.2）：
     *   BIT6 = 0   RS 选 P4.5（P4.0 不用作 RS）
     *   BIT5 = 1   RD 选 P3.7、WR 选 P3.6（这是整个方案成立的前提）
     *   BIT4:2     SETUPT 建立时间
     *   BIT1:0     HOLDT  保持时间 */
    LCMIFCFG2 = (uint8)(0x20 | ((mt9v03x_lcm_setupt & 0x07) << 2) | (mt9v03x_lcm_holdt & 0x03));

    LCMIFSTA  = 0;
    LCMIFCR   = mt9v03x_lcm_read_cmd;                               // 默认 0x90，可与 0x87/0x97 对照
    LCMIFPSCR = value;                                              // LCM 时钟 = SYSclk/(value+1)

    DMA_LCM_CFG  = (uint8)(0x80 | (isr_priority << 2) | dma_priority);
    DMA_LCM_STA  = 0;
    DMA_LCM_AMTH = (uint8)(last >> 8);
    DMA_LCM_AMT  = (uint8)last;
    DMA_LCM_RXAH = (uint8)(dest >> 8);
    DMA_LCM_RXAL = (uint8)dest;
    DMA_LCM_ITVH = 0;
    DMA_LCM_ITVL = 0;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     切换 LCM 读模式（LCMIFCR 的 CMD 字段）
// 参数说明     cmd            MT9V03X_LCM_CMD_90 / _87 / _97
// 返回参数     void
// 使用示例     mt9v03x_set_lcm_read_cmd(MT9V03X_LCM_CMD_97);
// 备注信息     手册 §33.2.3 里 CMD=111 才是读数据，原库写的是 0x90（CMD=000）。
//              但 STC 官方的 lcmTest 工程（STC32G144K246）只调 DMA_LCM_TriggerReadData()、
//              不设 CMD=111，P3.7 照样出 RD 波形，说明 TRIGRD 会自行进入读数据模式。
//              所以默认保留 0x90；0x87/0x97 只作为对照项，不要当成"必须改"。
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_set_lcm_read_cmd (uint8 cmd)
{
    mt9v03x_lcm_read_cmd = cmd;
    LCMIFCR = cmd;
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     改 LCM 读时序（建立/保持时间）
// 参数说明     setupt         建立时间 [0-7]，Tsetup = (setupt+1) 个系统时钟
// 参数说明     holdt          保持时间 [0-3]，Thold  = (holdt+1) 个系统时钟
// 返回参数     void
// 使用示例     mt9v03x_set_lcm_timing(2, 0);                 // 把建立时间抬到 3 个系统时钟
// 备注信息     FIFO 访问时间不够时的主要调节手段：手册 §33.3 明确这两个参数以系统时钟计，
//              与 LCMIFPSCR 的模块时钟分频是两回事。改完必须重新量 RD 波形和首/末字节。
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_set_lcm_timing (uint8 setupt, uint8 holdt)
{
    mt9v03x_lcm_setupt = (uint8)(setupt & 0x07);
    mt9v03x_lcm_holdt  = (uint8)(holdt & 0x03);
    LCMIFCFG2 = (uint8)(0x20 | (mt9v03x_lcm_setupt << 2) | mt9v03x_lcm_holdt);
}

//-------------------------------------------------------------------------------------------------------------------
// 函数简介     切换两个 RCK 复位脉冲的产生方式
// 参数说明     mode           MT9V03X_RCK_MODE_GPIO / _LCM_OFF / _DUMMY_DMA
// 返回参数     void
// 使用示例     mt9v03x_set_rck_reset_mode(MT9V03X_RCK_MODE_DUMMY_DMA);
// 备注信息     P0 疑点：LCM 使能后 P3.7 是否还归 GPIO 管，必须示波器确认
//-------------------------------------------------------------------------------------------------------------------
void mt9v03x_set_rck_reset_mode (uint8 mode)
{
    mt9v03x_rck_reset_mode = mode;
}
