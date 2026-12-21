#ifndef __LCD_H
#define __LCD_H

#include "stm32f10x.h"
#include "font.h"

/* 屏幕分辨率（ILI9341 横屏 320x240） */
#define LCD_WIDTH   320
#define LCD_HEIGHT  240

/* 常用颜色 RGB565 */
#define WHITE   0xFFFF
#define BLACK   0x0000
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define GRAY    0x8410
#define DK_BLUE 0x0010
#define ORANGE  0xFC08

/* 背光控制：野火指南者背光由滑动变阻器硬件调节，上电即亮；
   若需要软件关断，可接 PB15(LCD_BL) 控制，此处留出接口 */
void LCD_Init(void);
void LCD_Clear(uint16_t color);
void LCD_DisplayOn(void);

void LCD_SetCursor(uint16_t x, uint16_t y);
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void LCD_DrawRect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);

/* 字符 / 字符串显示 */
void LCD_ShowChar8x16(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg);
void LCD_ShowString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg);
void LCD_ShowNum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint16_t color, uint16_t bg);
void LCD_ShowChinese(uint16_t x, uint16_t y, uint16_t index, uint16_t color, uint16_t bg);
void LCD_ShowBigChar(uint16_t x, uint16_t y, char ch, uint16_t color, uint16_t bg);
void LCD_ShowBigString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg);

#endif
