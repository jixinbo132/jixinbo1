#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/* ============================================================
 * LCD / 触摸 / 温湿度 统一模块配置
 * 整合版：所有功能编译进同一个固件，无需再按阶段切换 hex
 * ============================================================ */

/* 屏幕方向：0=竖屏 240x320（默认，指南者常见接法），1=横屏 320x240 */
#ifndef LCD_LANDSCAPE
#define LCD_LANDSCAPE     0
#endif

/* 温湿度双分屏监测主界面 */
#ifndef USE_MONITOR
#define USE_MONITOR       1
#endif

/* XPT2046 电阻触摸 + back/abort 虚拟按键 */
#ifndef USE_TOUCH
#define USE_TOUCH         1
#endif

/* DHT11 数据（由原 Task_DHT11 推送） */
#ifndef USE_DHT11
#define USE_DHT11         1
#endif

/* 分屏布局 */
#ifndef USE_SPLIT
#define USE_SPLIT         1
#endif

/* 蜂鸣器提示音：恒为 0 —— 本工程不允许蜂鸣器发声 */
#undef  USE_BEEP
#define USE_BEEP          0

/* MPU-6050 计步（PB6=SCL / PB7=SDA，软件 I2C） */
#ifndef USE_PEDOMETER
#define USE_PEDOMETER     1
#endif

/* 板载电容按键拓展（PA0 / TIM2_CH1）：
 * 默认关闭，因为 PA0 已被原工程 KEY1(EXTI 上升沿)占用，二者硬件冲突。
 * 需要启用时改为 1，并放弃 KEY1 功能（详见 README）。 */
#ifndef USE_TPAD
#define USE_TPAD          0
#endif

#endif /* __APP_CONFIG_H */
