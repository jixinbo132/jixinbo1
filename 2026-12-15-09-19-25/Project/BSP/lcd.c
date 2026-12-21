/**
  ******************************************************************************
  * @file    lcd.c
  * @brief   ILI9341 液晶驱动（FSMC 8080 并口，野火指南者）
  *          NE1 片选 / A16 作 RS / D0-D15 数据线 / 横屏 320x240
  ******************************************************************************
  */
#include "lcd.h"
#include "systick.h"

/* ---------- FSMC 底层：写命令/写数据/读数据 ---------- */
static __inline void LCD_WR_REG(uint16_t reg)   { *FSMC_LCD_CMD  = reg; }
static __inline void LCD_WR_DATA(uint16_t data) { *FSMC_LCD_DATA = data; }

static void LCD_WR_REG_DATA(uint16_t reg, uint16_t data)
{
    LCD_WR_REG(reg);
    LCD_WR_DATA(data);
}

/**
  * FSMC GPIO 初始化（野火指南者实际硬件连接）：
  *   控制: CS=PD7(NE1)  RS=PD11(A16)  WR=PD5(NWE)  RD=PD4(NOE)
  *   数据: D0=PD14 D1=PD15 D2=PD0 D3=PD1 D4..D12=PE7..PE15 D13=PD8 D14=PD9 D15=PD10
  *   复位: RST=PE1   背光: BK=PD12（低电平点亮，本应用固定常亮，不做亮灭控制）
  */
static void LCD_FSMC_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPDEN | RCC_APB2ENR_IOPEEN | RCC_APB2ENR_AFIOEN;
    RCC->AHBENR  |= RCC_AHBENR_FSMCEN;

    /* ---- GPIOD ---- */
    /* CRL: PD0=D2, PD1=D3, PD4=RD, PD5=WR, PD7=CS -> 复用推挽50MHz(0xB)
             PD2/PD3/PD6 保留输入 */
    GPIOD->CRL = 0x00000000;
    GPIOD->CRL |= (0xBUL << (0 * 4)) | (0xBUL << (1 * 4)) |
                  (0xBUL << (4 * 4)) | (0xBUL << (5 * 4)) |
                  (0xBUL << (7 * 4));
    /* CRH: PD8=D13 PD9=D14 PD10=D15 PD11=A16(RS) -> 复用推挽50MHz
             PD12=BK -> 通用推挽50MHz(0x3)，输出低常亮；PD13 保留；PD14=D0 PD15=D1 */
    /* CRH 管 PD8~PD15，各引脚偏移 = (引脚号 - 8) * 4，不是 引脚号*4 */
    GPIOD->CRH = 0x00000000;
    GPIOD->CRH |= (0xBUL << 0)   |   /* PD8  = D13  复用推挽 */
                  (0xBUL << 4)   |   /* PD9  = D14  复用推挽 */
                  (0xBUL << 8)   |   /* PD10 = D15  复用推挽 */
                  (0xBUL << 12)  |   /* PD11 = RS   复用推挽 */
                  (0x3UL << 16)  |   /* PD12 = 背光 通用推挽输出 */
                  (0xBUL << 24)  |   /* PD14 = D0   复用推挽 */
                  (0xBUL << 28);     /* PD15 = D1   复用推挽 */
    GPIOD->BRR = (1UL << 12);            /* PD12 输出低 -> 背光常亮 */

    /* ---- GPIOE ---- */
    /* CRL: PE1=RST -> 通用推挽50MHz, 先输出高; PE7=D4 -> 复用推挽 */
    GPIOE->CRL = 0x00000000;
    GPIOE->CRL |= (0x3UL << (1 * 4)) | (0xBUL << (7 * 4));
    GPIOE->BSRR = (1UL << 1);            /* RST 空闲高 */
    /* CRH: PE8..PE15 = D5..D12 -> 复用推挽50MHz */
    GPIOE->CRH = 0xBBBBBBBB;

    /* ---- FSMC Bank1 区1(NE1)：模式B, 16位, 非复用 SRAM ----
       对齐野火官方例程：EXTMOD 关闭，读写共用 BTR1；ACCMOD 在 BTR[29:28]=01 */
    FSMC_Bank1->BTCR[0] = 0;
    FSMC_Bank1->BTCR[0] |= (1UL << 0);   /* MBKEN : 使能 Bank1 */
                                          /* MUXEN(bit1)=0: 非复用 */
                                          /* MTYPE(bit2)=0: SRAM */
                                          /* EXTMOD(bit7)=0: 读写都用 BTR1 */
    FSMC_Bank1->BTCR[0] |= (1UL << 9);   /* WREN  : 写使能 */

    /* BTR1 时序(模式B): ADDSET=1, ADDHLD=0, DATAST=4, ACCMOD(bits29:28)=01 */
    FSMC_Bank1->BTCR[1] = (1UL << 0) | (4UL << 8) | (1UL << 28);
}

/** 硬件复位 ILI9341：RST=PE1，低电平 >=10us，尽量缩短以加快上电点亮 */
static void LCD_Reset(void)
{
    GPIOE->BRR  = (1UL << 1);   /* RST 拉低 */
    Delay_ms(1);                /* 复位脉冲 >=10us 即可，1ms 足够（原 20ms） */
    GPIOE->BSRR = (1UL << 1);   /* RST 拉高 */
    Delay_ms(30);               /* 复位后短暂等待即可（原 150ms） */
}

/* ---------- ILI9341 初始化序列 ---------- */
static void ILI9341_InitSeq(void)
{
    /* 去掉原开头 50ms 延时：复位里已等待，直接发命令 */

    LCD_WR_REG(0xCF);
    LCD_WR_DATA(0x00); LCD_WR_DATA(0xD9); LCD_WR_DATA(0X30);

    LCD_WR_REG(0xED);
    LCD_WR_DATA(0x64); LCD_WR_DATA(0x03); LCD_WR_DATA(0X12); LCD_WR_DATA(0X81);

    LCD_WR_REG(0xE8);
    LCD_WR_DATA(0x85); LCD_WR_DATA(0x10); LCD_WR_DATA(0x7A);

    LCD_WR_REG(0xCB);
    LCD_WR_DATA(0x39); LCD_WR_DATA(0x2C); LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x34); LCD_WR_DATA(0x02);

    LCD_WR_REG(0xF7);
    LCD_WR_DATA(0x20);

    LCD_WR_REG(0xEA);
    LCD_WR_DATA(0x00); LCD_WR_DATA(0x00);

    LCD_WR_REG(0xC0);      /* Power control */
    LCD_WR_DATA(0x1B);     /* VRH[5:0] */

    LCD_WR_REG(0xC1);      /* Power control */
    LCD_WR_DATA(0x12);     /* SAP[2:0];BT[3:0] */

    LCD_WR_REG(0xC5);      /* VCM control */
    LCD_WR_DATA(0x32); LCD_WR_DATA(0x3C);

    LCD_WR_REG(0xC7);      /* VCM control2 */
    LCD_WR_DATA(0X91);

    LCD_WR_REG(0x36);      /* Memory Access Control */
    LCD_WR_DATA(0x60);     /* 横屏 320x240(MV=1), RGB 顺序(BGR=0)
                              若显示方向/颜色不对, 可尝试 0x28/0x68/0xE0 等组合 */

    LCD_WR_REG(0x3A);      /* Pixel Format */
    LCD_WR_DATA(0x55);     /* 16bit/pixel */

    LCD_WR_REG(0xB1);
    LCD_WR_DATA(0x00); LCD_WR_DATA(0x1B);

    LCD_WR_REG(0xB6);      /* Display Function */
    LCD_WR_DATA(0x0A); LCD_WR_DATA(0xA2);

    LCD_WR_REG(0xF2);      /* 3Gamma Function Disable */
    LCD_WR_DATA(0x00);

    LCD_WR_REG(0x26);      /* Gamma curve selected */
    LCD_WR_DATA(0x01);

    LCD_WR_REG(0xE0);      /* Positive Gamma */
    LCD_WR_DATA(0x0F); LCD_WR_DATA(0x2A); LCD_WR_DATA(0x28); LCD_WR_DATA(0x08);
    LCD_WR_DATA(0x0E); LCD_WR_DATA(0x08); LCD_WR_DATA(0x54); LCD_WR_DATA(0XA9);
    LCD_WR_DATA(0x43); LCD_WR_DATA(0x0A); LCD_WR_DATA(0x0F); LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x0F); LCD_WR_DATA(0x14); LCD_WR_DATA(0x0F);

    LCD_WR_REG(0xE1);      /* Negative Gamma */
    LCD_WR_DATA(0x00); LCD_WR_DATA(0x15); LCD_WR_DATA(0x17); LCD_WR_DATA(0x07);
    LCD_WR_DATA(0x11); LCD_WR_DATA(0x06); LCD_WR_DATA(0x2B); LCD_WR_DATA(0x56);
    LCD_WR_DATA(0x3C); LCD_WR_DATA(0x05); LCD_WR_DATA(0x10); LCD_WR_DATA(0x0F);
    LCD_WR_DATA(0x3F); LCD_WR_DATA(0x3F); LCD_WR_DATA(0x0F);

    LCD_WR_REG(0x11);      /* Exit Sleep */
    Delay_ms(120);
    LCD_WR_REG(0x29);      /* Display ON */
}

void LCD_Init(void)
{
    LCD_FSMC_Init();
    LCD_Reset();          /* 硬件复位（PE1），屏幕不亮最常见的遗漏点 */
    ILI9341_InitSeq();
    LCD_Clear(BLACK);
}

/** 设置光标/窗口起始点 */
void LCD_SetCursor(uint16_t x, uint16_t y)
{
    LCD_WR_REG(0x2A);
    LCD_WR_DATA(x >> 8); LCD_WR_DATA(x & 0xFF);
    LCD_WR_DATA(x >> 8); LCD_WR_DATA(x & 0xFF);
    LCD_WR_REG(0x2B);
    LCD_WR_DATA(y >> 8); LCD_WR_DATA(y & 0xFF);
    LCD_WR_DATA(y >> 8); LCD_WR_DATA(y & 0xFF);
}

void LCD_DisplayOn(void)
{
    LCD_WR_REG(0x29);
}

/* ---------- 绘图函数 ---------- */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    LCD_SetCursor(x, y);
    LCD_WR_REG(0x2C);
    LCD_WR_DATA(color);
}

void LCD_Clear(uint16_t color)
{
    LCD_Fill(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1, color);
}

void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint32_t n, total;
    if (x1 > x2 || y1 > y2) return;

    LCD_WR_REG(0x2A);
    LCD_WR_DATA(x1 >> 8); LCD_WR_DATA(x1 & 0xFF);
    LCD_WR_DATA(x2 >> 8); LCD_WR_DATA(x2 & 0xFF);
    LCD_WR_REG(0x2B);
    LCD_WR_DATA(y1 >> 8); LCD_WR_DATA(y1 & 0xFF);
    LCD_WR_DATA(y2 >> 8); LCD_WR_DATA(y2 & 0xFF);
    LCD_WR_REG(0x2C);

    total = (uint32_t)(x2 - x1 + 1) * (uint32_t)(y2 - y1 + 1);
    for (n = 0; n < total; n++) {
        *FSMC_LCD_DATA = color;
    }
}

/** 画矩形边框 */
void LCD_DrawRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    LCD_Fill(x1, y1, x2, y1, color);
    LCD_Fill(x1, y2, x2, y2, color);
    LCD_Fill(x1, y1, x1, y2, color);
    LCD_Fill(x2, y1, x2, y2, color);
}

/** Bresenham 直线 */
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    int16_t dx, dy, err, e2, sx, sy;
    int16_t X1 = x1, Y1 = y1, X2 = x2, Y2 = y2;

    dx = (X2 > X1) ? (X2 - X1) : (X1 - X2);
    dy = (Y2 > Y1) ? (Y2 - Y1) : (Y1 - Y2);
    sx = (X1 < X2) ? 1 : -1;
    sy = (Y1 < Y2) ? 1 : -1;
    err = dx - dy;

    while (1) {
        LCD_DrawPoint((uint16_t)X1, (uint16_t)Y1, color);
        if (X1 == X2 && Y1 == Y2) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; X1 += sx; }
        if (e2 <  dx) { err += dx; Y1 += sy; }
    }
}

/* ---------- 字符显示（点阵来自 font.c） ---------- */
/** 显示 8x16 ASCII 字符 */
void LCD_ShowChar8x16(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg)
{
    uint8_t c = (uint8_t)ch;
    uint8_t col, row, bit;
    uint16_t index;
    if (c < 0x20 || c > 0x7E) c = ' ';
    index = (uint16_t)(c - 0x20) * 16;

    for (row = 0; row < 16; row++) {
        uint8_t line = ascii_8x16[index + row];
        for (col = 0; col < 8; col++) {
            bit = (line >> (7 - col)) & 0x01;
            LCD_DrawPoint(x + col, y + row, bit ? color : bg);
        }
    }
}

void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg)
{
    while (*str) {
        LCD_ShowChar8x16(x, y, *str, color, bg);
        x += 8;
        str++;
    }
}

/** 显示定长十进制数字（不足补前导0） */
void LCD_ShowNum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint16_t color, uint16_t bg)
{
    uint8_t i;
    uint32_t tmp;
    for (i = 0; i < len; i++) {
        tmp = num;
        for (uint8_t k = 0; k < (len - 1 - i); k++) tmp /= 10;
        LCD_ShowChar8x16(x + i * 8, y, (char)('0' + (tmp % 10)), color, bg);
    }
}

/** 显示 16x16 汉字（index 为 font.h 中的 HZ_xxx 宏） */
void LCD_ShowChinese(uint16_t x, uint16_t y, uint16_t index, uint16_t color, uint16_t bg)
{
    uint8_t col, row, bit;
    uint16_t base = index * 32;
    for (row = 0; row < 16; row++) {
        uint8_t h = hz_16x16[base + row * 2];
        uint8_t l = hz_16x16[base + row * 2 + 1];
        for (col = 0; col < 8; col++) {
            bit = (h >> (7 - col)) & 0x01;
            LCD_DrawPoint(x + col, y + row, bit ? color : bg);
            bit = (l >> (7 - col)) & 0x01;
            LCD_DrawPoint(x + 8 + col, y + row, bit ? color : bg);
        }
    }
}

/** 显示 16x32 大字符（数字/.-C%空格） */
void LCD_ShowBigChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg)
{
    uint8_t col, row, bit;
    uint8_t idx;
    if (ch >= '0' && ch <= '9') idx = ch - '0';
    else if (ch == '.') idx = 10;
    else if (ch == '-') idx = 11;
    else if (ch == 'C') idx = 12;
    else if (ch == '%') idx = 13;
    else idx = 14;   /* 空格 */

    for (row = 0; row < 32; row++) {
        uint8_t h = big_16x32[idx * 64 + row * 2];
        uint8_t l = big_16x32[idx * 64 + row * 2 + 1];
        for (col = 0; col < 8; col++) {
            bit = (h >> (7 - col)) & 0x01;
            LCD_DrawPoint(x + col, y + row, bit ? color : bg);
            bit = (l >> (7 - col)) & 0x01;
            LCD_DrawPoint(x + 8 + col, y + row, bit ? color : bg);
        }
    }
}

void LCD_ShowBigString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg)
{
    while (*str) {
        LCD_ShowBigChar(x, y, *str, color, bg);
        x += 16;
        str++;
    }
}
