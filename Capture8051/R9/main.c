/* AI8051U LQFP48, 40 MHz IRC. Capture-only bench diagnostic, not car firmware. */
#include "zf_common_typedef.h"
#include "zf_common_clock.h"
#include "zf_driver_gpio.h"
#include "zf_driver_delay.h"
#include "zf_device_mt9v03x.h"
#include "zf_device_mt9v03x_dma.h"

#ifndef CAPTURE_BOARD_R5
#error Wrong board configuration for AL422B
#endif

void vsync_irq(void) interrupt 2 { mt9v03x_vsync_handler(); }
void frame_irq(void) interrupt DMA_LCM_VECTOR { mt9v03x_dma_handler(); }

/* UART1 TX only, J2.3. Timer 1, 1T, 40 MHz / (4 * 87). */
static void send_char(uint8 c)
{
    TI = 0;
    SBUF = c;
    while (!TI) { }
}
static void report(const char *s)
{
    while (*s) send_char(*s++);
}
static void hex_byte(uint8 value)
{
    const char *digits = "0123456789ABCDEF";
    send_char(digits[value >> 4]);
    send_char(digits[value & 15]);
}
static void status(void)
{
    uint16 done, lost, ovw;
    uint8 enabled = EA;
    EA = 0;
    done = mt9v03x_dma_done;
    lost = mt9v03x_drop_count;
    ovw = mt9v03x_ovw_count;
    EA = enabled;
    report(" BYTES=0x"); hex_byte((uint8)(done >> 8)); hex_byte((uint8)done);
    report(" DROP=0x"); hex_byte((uint8)(lost >> 8)); hex_byte((uint8)lost);
    report(" OVW=0x"); hex_byte((uint8)(ovw >> 8)); hex_byte((uint8)ovw);
    report("\r\n");
}
void main(void)
{
    uint8 frames = 0, lo, hi, pixel, r, c;
    uint16 wait_ms = 0;
    clock_init(SYSTEM_CLOCK_40M);
    /* R9 bench: inhibit both FIFO directions before rail settling. */
    gpio_init(FIFO_WE_PIN, GPO, 0, GPO_PUSH_PULL);
    gpio_init(FIFO_OE_PIN, GPO, 1, GPO_PUSH_PULL);
    gpio_init(FIFO_WRST_PIN, GPO, 1, GPO_PUSH_PULL);
    gpio_init(FIFO_RRST_PIN, GPO, 1, GPO_PUSH_PULL);
    gpio_init(FIFO_RCK_PIN, GPO, 1, GPO_PUSH_PULL);
    gpio_init(IO_P41, GPO, 0, GPO_PUSH_PULL); /* TFT held in reset during camera-only test */
    gpio_init(IO_P43, GPO, 1, GPO_PUSH_PULL); /* backlight off */
    gpio_init(IO_P14, GPO, 1, GPO_PUSH_PULL); /* TFT deselected */
    gpio_init(IO_P31, GPO, 1, GPO_PUSH_PULL);
    ES = 0;
    TR1 = 0;
    AUXR = (AUXR & 0xfe) | 0x40;
    TMOD &= 0x0f;
    P_SW1 &= 0x3f;
    TH1 = 0xff;
    TL1 = 0xa9;
    SCON = 0x40;
    TR1 = 1;
    system_delay_ms(100);
    while (mt9v03x_init()) {
        report("SCCB ERROR\r\n");
        system_delay_ms(1000);
    }
    report("R9 MT9V034 1324 CONFIG OK\r\n");
    for (;;) {
        if (!mt9v03x_finish_flag) {
            system_delay_ms(1);
            if (++wait_ms == 1000) {
                report("NO VALID FRAME"); status();
                wait_ms = 0;
            }
            continue;
        }
        wait_ms = 0;
        if (++frames == 32) {
            frames = 0;
            lo = 255;
            hi = 0;
            for (r = 0; r < MT9V03X_H; r += 8)
                for (c = 0; c < MT9V03X_W; c += 8) {
                    pixel = mt9v03x_image[r][c];
                    if (pixel < lo) lo = pixel;
                    if (pixel > hi) hi = pixel;
                }
            mt9v03x_finish_flag = 0;
            report("32 FRAMES MIN/MAX ");
            hex_byte(lo);
            send_char('/');
            hex_byte(hi);
            status();
        } else mt9v03x_finish_flag = 0;
    }
}

