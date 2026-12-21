/**
 * @file    bsp_lcd.c
 * @brief   ILI9341 驱动（STM32F103VET6 FSMC Bank1/NE1，16 位并口）
 *          引脚：D0-D15=PD14/PD15/PD0/PD1/PE7-PE15/PD8-PD10
 *                RS=PD11(A16) CS=PD7(NE1) RD=PD4(NOE) WR=PD5(NWE)
 *                RST=PE1  BL=PD12
 */
#include "bsp_lcd.h"

/* 72MHz 下的粗略毫秒延时（不占用 SysTick，避免与模板的 SysTick_Handler 冲突） */
void LCD_Delay_ms(uint32_t ms)
{
    volatile uint32_t i;
    while (ms--) {
        for (i = 0; i < 18000; i++) {
            __asm volatile ("nop");
        }
    }
}

/* ---------------- 底层 GPIO / FSMC ---------------- */
static void LCD_FSMC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    FSMC_NORSRAMInitTypeDef FSMC_InitStructure;
    FSMC_NORSRAMTimingInitTypeDef Timing;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_AFIO, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);

    /* 数据/控制线：推挽复用 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_4 |
                                  GPIO_Pin_5 | GPIO_Pin_7 | GPIO_Pin_8 |
                                  GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 |
                                  GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9 |
                                  GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_12 |
                                  GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    /* 背光 PD12：普通推挽输出 */
    GPIO_InitStructure.GPIO_Pin = LCD_BL_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LCD_BL_PORT, &GPIO_InitStructure);
    LCD_BL_OFF();

    /* 复位 PE1：普通推挽输出 */
    GPIO_InitStructure.GPIO_Pin = LCD_RST_PIN;
    GPIO_Init(LCD_RST_PORT, &GPIO_InitStructure);
    LCD_RST_HIGH();

    /* FSMC 读时序：ILI9341 在 72MHz 下留足建立时间 */
    Timing.FSMC_AddressSetupTime      = 0x02;
    Timing.FSMC_AddressHoldTime       = 0x00;
    Timing.FSMC_DataSetupTime         = 0x05;
    Timing.FSMC_BusTurnAroundDuration = 0x00;
    Timing.FSMC_CLKDivision           = 0x00;
    Timing.FSMC_DataLatency           = 0x00;
    Timing.FSMC_AccessMode            = FSMC_AccessMode_B;

    FSMC_InitStructure.FSMC_Bank                  = FSMC_Bank1_NORSRAM1;
    FSMC_InitStructure.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    FSMC_InitStructure.FSMC_MemoryType            = FSMC_MemoryType_SRAM;
    FSMC_InitStructure.FSMC_MemoryDataWidth       = FSMC_MemoryDataWidth_16b;
    FSMC_InitStructure.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    FSMC_InitStructure.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    FSMC_InitStructure.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    FSMC_InitStructure.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    FSMC_InitStructure.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    FSMC_InitStructure.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    FSMC_InitStructure.FSMC_ExtendedMode          = FSMC_ExtendedMode_Disable;
    FSMC_InitStructure.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    FSMC_InitStructure.FSMC_ReadWriteTimingStruct = &Timing;
    FSMC_InitStructure.FSMC_WriteTimingStruct     = &Timing;

    FSMC_NORSRAMInit(&FSMC_InitStructure);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

/* ---------------- 寄存器访问 ---------------- */
void LCD_WriteCmd(uint16_t cmd)
{
    *LCD_CMD_ADDR = cmd;
}

void LCD_WriteData(uint16_t data)
{
    *LCD_DATA_ADDR = data;
}

void LCD_WriteData16(uint16_t data)
{
    LCD_WriteData(data);
}

/* ---------------- ILI9341 初始化序列 ---------------- */
static void LCD_InitRegisters(void)
{
    LCD_WriteCmd(0xCF);
    LCD_WriteData(0x00); LCD_WriteData(0x83); LCD_WriteData(0x30);

    LCD_WriteCmd(0xED);
    LCD_WriteData(0x64); LCD_WriteData(0x03); LCD_WriteData(0x12); LCD_WriteData(0x81);

    LCD_WriteCmd(0xE8);
    LCD_WriteData(0x85); LCD_WriteData(0x01); LCD_WriteData(0x00);

    LCD_WriteCmd(0xCB);
    LCD_WriteData(0x39); LCD_WriteData(0x2C); LCD_WriteData(0x00);
    LCD_WriteData(0x34); LCD_WriteData(0x02);

    LCD_WriteCmd(0xF7);
    LCD_WriteData(0x20);

    LCD_WriteCmd(0xEA);
    LCD_WriteData(0x00); LCD_WriteData(0x00);

    /* 电源控制 */
    LCD_WriteCmd(0xC0);  /* PWCTR1 */
    LCD_WriteData(0x21); LCD_WriteData(0x10);
    LCD_WriteCmd(0xC1);  /* PWCTR2 */
    LCD_WriteData(0x01);
    LCD_WriteCmd(0xC5);  /* VMCTR1 */
    LCD_WriteData(0x00); LCD_WriteData(0x00);
    LCD_WriteData(0x30); LCD_WriteData(0x30);
    LCD_WriteCmd(0xC7);  /* VMCTR2 */
    LCD_WriteData(0xB7);

    /* 方向、色深 */
    LCD_WriteCmd(0x36);
    LCD_WriteData(LCD_MADCTL);
    LCD_WriteCmd(0x3A);
    LCD_WriteData(0x55);   /* 16bpp */

    LCD_WriteCmd(0xB1);
    LCD_WriteData(0x00); LCD_WriteData(0x1A);
    LCD_WriteCmd(0xB6);  /* 显示功能控制 */
    LCD_WriteData(0x08); LCD_WriteData(0x82); LCD_WriteData(0x27);

    LCD_WriteCmd(0xF2); LCD_WriteData(0x00);
    LCD_WriteCmd(0xF1); LCD_WriteData(0x00);
    LCD_WriteCmd(0x26); LCD_WriteData(0x01);

    /* Gamma */
    LCD_WriteCmd(0xE0);
    LCD_WriteData(0x0F); LCD_WriteData(0x1A); LCD_WriteData(0x17);
    LCD_WriteData(0x0B); LCD_WriteData(0x0D); LCD_WriteData(0x09);
    LCD_WriteData(0x45); LCD_WriteData(0x47); LCD_WriteData(0x08);
    LCD_WriteData(0x0E); LCD_WriteData(0x0D); LCD_WriteData(0x19);
    LCD_WriteData(0x26); LCD_WriteData(0x33);
    LCD_WriteCmd(0xE1);
    LCD_WriteData(0x0F); LCD_WriteData(0x1B); LCD_WriteData(0x17);
    LCD_WriteData(0x0B); LCD_WriteData(0x0D); LCD_WriteData(0x0A);
    LCD_WriteData(0x44); LCD_WriteData(0x47); LCD_WriteData(0x09);
    LCD_WriteData(0x0F); LCD_WriteData(0x0E); LCD_WriteData(0x1A);
    LCD_WriteData(0x25); LCD_WriteData(0x33);

    /* 退出睡眠 + 开启显示 */
    LCD_WriteCmd(0x11);
    LCD_Delay_ms(120);
    LCD_WriteCmd(0x29);
    LCD_Delay_ms(20);
}

void LCD_Init(void)
{
    LCD_FSMC_Init();

    /* 硬件复位：低 > 10ms，拉高后 > 120ms */
    LCD_RST_LOW();
    LCD_Delay_ms(20);
    LCD_RST_HIGH();
    LCD_Delay_ms(120);

    LCD_InitRegisters();
    LCD_Clear(LCD_COLOR_BLACK);
    LCD_BL_ON();
}

/* ---------------- 绘图 ---------------- */
void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    LCD_WriteCmd(0x2A);            /* 列地址 */
    LCD_WriteData(x0 >> 8); LCD_WriteData(x0 & 0xFF);
    LCD_WriteData(x1 >> 8); LCD_WriteData(x1 & 0xFF);

    LCD_WriteCmd(0x2B);            /* 页地址 */
    LCD_WriteData(y0 >> 8); LCD_WriteData(y0 & 0xFF);
    LCD_WriteData(y1 >> 8); LCD_WriteData(y1 & 0xFF);

    LCD_WriteCmd(0x2C);            /* 写 RAM */
}

void LCD_Fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    uint32_t n;

    if (x0 > x1) { uint16_t t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { uint16_t t = y0; y0 = y1; y1 = t; }
    if (x1 >= LCD_WIDTH)  x1 = LCD_WIDTH  - 1;
    if (y1 >= LCD_HEIGHT) y1 = LCD_HEIGHT - 1;

    LCD_SetWindow(x0, y0, x1, y1);
    n = ((uint32_t)(x1 - x0 + 1)) * ((uint32_t)(y1 - y0 + 1));
    while (n--) {
        *LCD_DATA_ADDR = color;
    }
}

void LCD_Clear(uint16_t color)
{
    LCD_Fill(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1, color);
}

void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    LCD_SetWindow(x, y, x, y);
    LCD_WriteData(color);
}

void LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int16_t dx, dy, sx, sy, err, e2;
    int16_t cx = x0, cy = y0;

    dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    for (;;) {
        LCD_DrawPoint((uint16_t)cx, (uint16_t)cy, color);
        if (cx == x1 && cy == y1) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; cx += sx; }
        if (e2 <  dx) { err += dx; cy += sy; }
    }
}

void LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    LCD_DrawLine(x0, y0, x1, y0, color);
    LCD_DrawLine(x0, y1, x1, y1, color);
    LCD_DrawLine(x0, y0, x0, y1, color);
    LCD_DrawLine(x1, y0, x1, y1, color);
}

void LCD_FillRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    LCD_Fill(x0, y0, x1, y1, color);
}

void LCD_DrawCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color)
{
    int16_t x = r, y = 0, err = 0;
    while (x >= y) {
        LCD_DrawPoint(cx + x, cy + y, color);
        LCD_DrawPoint(cx + y, cy + x, color);
        LCD_DrawPoint(cx - y, cy + x, color);
        LCD_DrawPoint(cx - x, cy + y, color);
        LCD_DrawPoint(cx - x, cy - y, color);
        LCD_DrawPoint(cx - y, cy - x, color);
        LCD_DrawPoint(cx + y, cy - x, color);
        LCD_DrawPoint(cx + x, cy - y, color);
        y++;
        if (err >= 0) { x--; err += 1 + 2 * (y - x); }
        else          { err += 1 + 2 * y; }
    }
}
