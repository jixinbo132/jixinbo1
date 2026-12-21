/**
 * @file    gfx.c
 * @brief   基于 bsp_lcd 的高级显示：ASCII 文本、数字、虚拟按键外观
 */
#include "gfx.h"
#include <string.h>

static uint16_t GFX_CharWidth(uint8_t scale)
{
    return (uint16_t)(6 * scale);
}

void GFX_ShowChar(uint16_t x, uint16_t y, char ch,
                  uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint8_t row, col, sx, sy;
    const uint8_t *glyph;

    if (scale == 0) scale = 1;
    if (ch < 0x20 || ch > 0x7E) ch = '?';
    glyph = g_font_5x7[(uint8_t)(ch - 0x20)];

    LCD_SetWindow(x, y,
                  (uint16_t)(x + 6 * scale - 1),
                  (uint16_t)(y + 8 * scale - 1));

    for (row = 0; row < 8; row++) {
        for (col = 0; col < 6; col++) {
            uint16_t c = bg;
            if (col < 5 && row < 7 && ((glyph[col] >> row) & 0x01)) {
                c = fg;
            }
            for (sy = 0; sy < scale; sy++) {
                for (sx = 0; sx < scale; sx++) {
                    LCD_WriteData(c);
                }
            }
        }
    }
}

void GFX_ShowString(uint16_t x, uint16_t y, const char *str,
                    uint16_t fg, uint16_t bg, uint8_t scale)
{
    while (*str) {
        if (*str == '\n') {
            y = (uint16_t)(y + 8 * scale);
        } else {
            GFX_ShowChar(x, y, *str, fg, bg, scale);
            x = (uint16_t)(x + GFX_CharWidth(scale));
        }
        str++;
    }
}

void GFX_ShowNum(uint16_t x, uint16_t y, int32_t num, uint8_t len,
                 uint16_t fg, uint16_t bg, uint8_t scale)
{
    char buf[12];
    uint8_t i = 0, neg = 0;
    uint32_t v;

    if (num < 0) { neg = 1; v = (uint32_t)(-num); }
    else         { v = (uint32_t)num; }

    /* 不足 len 位时高位补 0，负数占用一位符号 */
    if (len == 0 || len > 10) len = 10;
    if (neg) {
        buf[i++] = '-';
        if (len > 1) len--;
    }
    {
        uint8_t start = i;
        while (v || i < (uint8_t)(start + len)) {
            buf[i++] = (char)('0' + (v % 10));
            v /= 10;
            if (i - start >= len) break;
        }
        /* 反转数字部分 */
        {
            uint8_t a = start, b = (uint8_t)(i - 1);
            while (a < b) {
                char t = buf[a]; buf[a] = buf[b]; buf[b] = t;
                a++; b--;
            }
        }
    }
    buf[i] = '\0';
    GFX_ShowString(x, y, buf, fg, bg, scale);
}

void GFX_ShowDecimal(uint16_t x, uint16_t y, int16_t intpart, uint8_t decpart,
                     uint8_t intlen, uint8_t declen,
                     uint16_t fg, uint16_t bg, uint8_t scale)
{
    GFX_ShowNum(x, y, intpart, intlen, fg, bg, scale);
    if (declen) {
        uint16_t nx = (uint16_t)(x + GFX_CharWidth(scale) * intlen);
        GFX_ShowChar(nx, y, '.', fg, bg, scale);
        GFX_ShowNum((uint16_t)(nx + GFX_CharWidth(scale)), y,
                    decpart, declen, fg, bg, scale);
    }
}

void GFX_DrawButton(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
                    const char *label, uint8_t pressed)
{
    uint16_t fill   = pressed ? LCD_COLOR_RED     : LCD_COLOR_BLUE;
    uint16_t border = pressed ? LCD_COLOR_YELLOW  : LCD_COLOR_CYAN;
    uint16_t fg     = pressed ? LCD_COLOR_WHITE   : LCD_COLOR_WHITE;
    uint16_t len, tx, ty, tw;

    LCD_FillRect(x0, y0, x1, y1, fill);
    LCD_DrawRect(x0, y0, x1, y1, border);
    LCD_DrawRect((uint16_t)(x0 + 2), (uint16_t)(y0 + 2),
                 (uint16_t)(x1 - 2), (uint16_t)(y1 - 2), border);

    if (!label) return;
    len = (uint16_t)strlen(label);
    tw  = (uint16_t)(len * 6 * 2);          /* scale = 2 */
    if (tw > (uint16_t)(x1 - x0)) return;
    tx = (uint16_t)(x0 + ((x1 - x0) - tw) / 2);
    ty = (uint16_t)(y0 + ((y1 - y0) - 16) / 2);
    GFX_ShowString(tx, ty, label, fg, fill, 2);
}
