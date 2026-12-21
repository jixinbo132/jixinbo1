#ifndef __BSP_LCD_H
#define __BSP_LCD_H

#include "stm32f10x.h"
#include "app_config.h"

/* ---------- FSMC Bank1 NE1 地址（16 位总线，A16 对应 HADDR[17]） ---------- */
#define LCD_CMD_ADDR        ((volatile uint16_t *)0x60000000UL)   /* RS=0 */
#define LCD_DATA_ADDR       ((volatile uint16_t *)0x60020000UL)   /* RS=1 */

/* ---------- 屏幕尺寸 ---------- */
#if LCD_LANDSCAPE
  #define LCD_WIDTH         320
  #define LCD_HEIGHT        240
  #define LCD_MADCTL        0x28   /* MV=1, BGR=1 */
#else
  #define LCD_WIDTH         240
  #define LCD_HEIGHT        320
  #define LCD_MADCTL        0x08   /* 竖屏, BGR=1 */
#endif

/* ---------- RGB565 ---------- */
#define RGB565(r,g,b)   ((uint16_t)((((uint16_t)(r) & 0xF8) << 8) | \
                                    (((uint16_t)(g) & 0xFC) << 3) | \
                                    (((uint16_t)(b) & 0xF8) >> 3)))

#define LCD_COLOR_BLACK   0x0000
#define LCD_COLOR_WHITE   0xFFFF
#define LCD_COLOR_RED     0xF800
#define LCD_COLOR_GREEN   0x07E0
#define LCD_COLOR_BLUE    0x001F
#define LCD_COLOR_YELLOW  0xFFE0
#define LCD_COLOR_CYAN    0x07FF
#define LCD_COLOR_MAGENTA 0xF81F
#define LCD_COLOR_GRAY    0x8410
#define LCD_COLOR_DARK    0x000F
#define LCD_COLOR_ORANGE  0xFC00

/* ---------- 引脚（见 Doc/硬件引脚说明.md） ---------- */
#define LCD_RST_PORT      GPIOE
#define LCD_RST_PIN       GPIO_Pin_1    /* PE1 */
#define LCD_BL_PORT       GPIOD
#define LCD_BL_PIN        GPIO_Pin_12   /* PD12，低电平点亮（野火指南者官方接法） */
#define LCD_BL_ON()       GPIO_ResetBits(LCD_BL_PORT, LCD_BL_PIN)
#define LCD_BL_OFF()      GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN)
#define LCD_RST_LOW()     GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN)
#define LCD_RST_HIGH()    GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN)

/* ---------- API ---------- */
void LCD_Init(void);
void LCD_WriteCmd(uint16_t cmd);
void LCD_WriteData(uint16_t data);
void LCD_WriteData16(uint16_t data);

void LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void LCD_Clear(uint16_t color);
void LCD_Fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_FillRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void LCD_DrawCircle(uint16_t cx, uint16_t cy, uint16_t r, uint16_t color);

void LCD_Delay_ms(uint32_t ms);

#endif /* __BSP_LCD_H */
