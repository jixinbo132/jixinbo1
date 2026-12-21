/**
 * @file    bsp_touch.c
 * @brief   XPT2046 电阻触摸屏驱动（GPIO 模拟 SPI，12 位转换）
 *          电阻屏通过按压改变接触点分压，XPT2046 把电压 ADC 化为坐标。
 */
#include "bsp_touch.h"
#include "bsp_lcd.h"

/* XPT2046 命令字 */
#define CMD_READ_X   0x90   /* START | A2A1A0=001 | 12bit | 单端 | 省电 */
#define CMD_READ_Y   0xD0   /* START | A2A1A0=101 | 12bit | 单端 | 省电 */

static TouchCal_t s_cal = {
    /* 典型 3.2 寸电阻屏 raw 范围（可用 Touch_Calibrate 修正） */
    200, 3900,
    200, 3900,
    0,   /* swap_xy */
    0,   /* invert_x */
    0    /* invert_y */
};

static void TP_Delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 5; i++) { __asm volatile ("nop"); }
}

/* ---------------- GPIO 模拟 SPI ---------------- */
static void TP_SPI_WriteByte(uint8_t byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        TP_CLK_LOW();
        if (byte & 0x80) TP_DIN_HIGH();
        else             TP_DIN_LOW();
        byte <<= 1;
        TP_Delay();
        TP_CLK_HIGH();       /* XPT2046 在上升沿锁存 DIN */
        TP_Delay();
    }
    TP_CLK_LOW();
}

/* 读 16 个 bit：第 1 位是前导 0，随后 12 位为转换结果，末 3 位为填充 */
static uint16_t TP_SPI_Read16(void)
{
    uint16_t v = 0;
    uint8_t i;
    for (i = 0; i < 16; i++) {
        TP_CLK_LOW();
        TP_Delay();
        TP_CLK_HIGH();
        v <<= 1;
        if (TP_DOUT()) v |= 0x0001;
        TP_Delay();
    }
    TP_CLK_LOW();
    return (uint16_t)((v >> 3) & 0x0FFF);
}

void Touch_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE | RCC_APB2Periph_GPIOD, ENABLE);

    /* CLK / DIN / CS 推挽输出 */
    GPIO_InitStructure.GPIO_Pin = TP_CLK_PIN | TP_DIN_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(TP_CLK_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = TP_CS_PIN;
    GPIO_Init(TP_CS_PORT, &GPIO_InitStructure);
    TP_CS_HIGH();
    TP_CLK_LOW();

    /* DOUT、PENIRQ 上拉输入 */
    GPIO_InitStructure.GPIO_Pin = TP_DOUT_PIN | TP_IRQ_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(TP_DOUT_PORT, &GPIO_InitStructure);
}

uint8_t Touch_IsPressed(void)
{
    return TP_PRESSED() ? 1 : 0;
}

uint8_t Touch_ReadRaw(uint16_t *x, uint16_t *y)
{
    uint16_t rx, ry;

    if (!TP_PRESSED()) return 0;

    TP_CS_LOW();
    TP_SPI_WriteByte(CMD_READ_X);
    rx = TP_SPI_Read16();
    TP_SPI_WriteByte(CMD_READ_Y);
    ry = TP_SPI_Read16();
    TP_CS_HIGH();

    /* 剔除明显无效值（PENIRQ 已按下但 ADC 读数接近 0 视为漂移） */
    if (rx < 10 || ry < 10) return 0;

    *x = rx;
    *y = ry;
    return 1;
}

uint8_t Touch_GetPos(TouchPos_t *pos)
{
    uint16_t rx, ry, i, cnt = 0;
    uint32_t sx = 0, sy = 0;
    int32_t px, py;
    uint16_t tmp;

    pos->pressed = 0;
    if (!TP_PRESSED()) return 0;

    /* 连续采样 5 次取平均，抑制抖动 */
    for (i = 0; i < 5; i++) {
        if (Touch_ReadRaw(&rx, &ry)) {
            sx += rx;
            sy += ry;
            cnt++;
        }
        LCD_Delay_ms(2);
    }
    if (cnt == 0) return 0;

    rx = (uint16_t)(sx / cnt);
    ry = (uint16_t)(sy / cnt);

    if (s_cal.swap_xy) { tmp = rx; rx = ry; ry = tmp; }
    if (s_cal.invert_x) rx = (uint16_t)(4095 - rx);
    if (s_cal.invert_y) ry = (uint16_t)(4095 - ry);

    px = (int32_t)(rx - s_cal.x_min) * LCD_WIDTH;
    py = (int32_t)(ry - s_cal.y_min) * LCD_HEIGHT;
    if (s_cal.x_max > s_cal.x_min) px /= (int32_t)(s_cal.x_max - s_cal.x_min);
    if (s_cal.y_max > s_cal.y_min) py /= (int32_t)(s_cal.y_max - s_cal.y_min);

    if (px < 0) px = 0;
    if (py < 0) py = 0;
    if (px >= LCD_WIDTH)  px = LCD_WIDTH  - 1;
    if (py >= LCD_HEIGHT) py = LCD_HEIGHT - 1;

    pos->x = (uint16_t)px;
    pos->y = (uint16_t)py;
    pos->pressed = 1;
    return 1;
}

void Touch_SetCal(const TouchCal_t *cal)
{
    if (cal) s_cal = *cal;
}

void Touch_GetCal(TouchCal_t *cal)
{
    if (cal) *cal = s_cal;
}
