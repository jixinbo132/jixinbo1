#ifndef __GFX_H
#define __GFX_H

#include "bsp_lcd.h"

extern const uint8_t g_font_5x7[95][5];

/* 字符区域宽 6*scale，高 8*scale（5x7 点阵 + 1 像素间距） */
void GFX_ShowChar(uint16_t x, uint16_t y, char ch,
                  uint16_t fg, uint16_t bg, uint8_t scale);
void GFX_ShowString(uint16_t x, uint16_t y, const char *str,
                    uint16_t fg, uint16_t bg, uint8_t scale);
void GFX_ShowNum(uint16_t x, uint16_t y, int32_t num, uint8_t len,
                 uint16_t fg, uint16_t bg, uint8_t scale);
/* 显示如 23.5：整数部分 intlen 位，小数 declen 位 */
void GFX_ShowDecimal(uint16_t x, uint16_t y, int16_t intpart, uint8_t decpart,
                     uint8_t intlen, uint8_t declen,
                     uint16_t fg, uint16_t bg, uint8_t scale);

/* 按钮：pressed=1 时使用按下配色 */
void GFX_DrawButton(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                    const char *label, uint8_t pressed);

#endif /* __GFX_H */
