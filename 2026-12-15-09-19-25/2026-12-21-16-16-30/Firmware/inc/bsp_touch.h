#ifndef __BSP_TOUCH_H
#define __BSP_TOUCH_H

#include "stm32f10x.h"

/* XPT2046 引脚（与 LCD 共用 JP8 排针，非硬件 SPI1） */
#define TP_CLK_PORT   GPIOE
#define TP_CLK_PIN    GPIO_Pin_0   /* PE0 - DCLK */
#define TP_DIN_PORT   GPIOE
#define TP_DIN_PIN    GPIO_Pin_2   /* PE2 - DIN  (MCU -> XPT2046) */
#define TP_DOUT_PORT  GPIOE
#define TP_DOUT_PIN   GPIO_Pin_3   /* PE3 - DOUT (XPT2046 -> MCU) */
#define TP_CS_PORT    GPIOD
#define TP_CS_PIN     GPIO_Pin_13  /* PD13 - CS# */
#define TP_IRQ_PORT   GPIOE
#define TP_IRQ_PIN    GPIO_Pin_4   /* PE4 - PENIRQ */

#define TP_CLK_LOW()  GPIO_ResetBits(TP_CLK_PORT, TP_CLK_PIN)
#define TP_CLK_HIGH() GPIO_SetBits(TP_CLK_PORT, TP_CLK_PIN)
#define TP_DIN_LOW()  GPIO_ResetBits(TP_DIN_PORT, TP_DIN_PIN)
#define TP_DIN_HIGH() GPIO_SetBits(TP_DIN_PORT, TP_DIN_PIN)
#define TP_CS_LOW()   GPIO_ResetBits(TP_CS_PORT, TP_CS_PIN)
#define TP_CS_HIGH()  GPIO_SetBits(TP_CS_PORT, TP_CS_PIN)
#define TP_DOUT()     GPIO_ReadInputDataBit(TP_DOUT_PORT, TP_DOUT_PIN)
#define TP_PRESSED()  (GPIO_ReadInputDataBit(TP_IRQ_PORT, TP_IRQ_PIN) == 0)

/* 校准参数：raw 值 -> 屏幕像素 */
typedef struct {
    uint16_t x_min, x_max;
    uint16_t y_min, y_max;
    uint8_t  swap_xy;     /* 1 = 交换 X/Y 通道 */
    uint8_t  invert_x;    /* 1 = X 方向翻转 */
    uint8_t  invert_y;    /* 1 = Y 方向翻转 */
} TouchCal_t;

typedef struct {
    uint16_t x;
    uint16_t y;
    uint8_t  pressed;
} TouchPos_t;

void     Touch_Init(void);
uint8_t  Touch_IsPressed(void);
uint8_t  Touch_ReadRaw(uint16_t *x, uint16_t *y);   /* 1=成功 */
uint8_t  Touch_GetPos(TouchPos_t *pos);             /* 滤波+校准后坐标 */
void     Touch_SetCal(const TouchCal_t *cal);
void     Touch_GetCal(TouchCal_t *cal);

#endif /* __BSP_TOUCH_H */
