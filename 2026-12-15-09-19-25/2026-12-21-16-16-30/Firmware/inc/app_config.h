#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

/* ============================================================
 * 阶段选择：1=LCD基础显示  2=+触摸  3=+DHT11  4=+分屏
 * 修改这里后重新编译下载即可，阶段 3/4 会自动包含前面阶段功能
 * ============================================================ */
#ifndef DEMO_PHASE
#define DEMO_PHASE        1
#endif

/* 电容按键拓展（PA0 / TIM2_CH1），非强制 */
#ifndef USE_TPAD
#define USE_TPAD          0
#endif

/* 蜂鸣器提示音：默认关闭，改为 1 可重新启用（PA8） */
#ifndef USE_BEEP
#define USE_BEEP          0
#endif

/* 温湿度双分屏监测模块（来自独立工程，模块化接入）：
 * 0 = 关闭（保持原工程 Phase1~4 行为不变）
 * 1 = 启用：中文字库 + 温湿度双分屏，KEY2(PC13) 切换
 * 注意：启用时建议把 DEMO_PHASE 设为 3 或 4，由本模块接管主显示 */
#ifndef USE_MONITOR
#define USE_MONITOR       0
#endif

/* ---- 由 DEMO_PHASE 推导的功能开关，一般不用改 ---- */
#if (DEMO_PHASE >= 2)
  #define USE_TOUCH       1
#else
  #define USE_TOUCH       0
#endif

#if (DEMO_PHASE >= 3)
  #define USE_DHT11       1
#else
  #define USE_DHT11       0
#endif

#if (DEMO_PHASE >= 4)
  #define USE_SPLIT       1
#else
  #define USE_SPLIT       0
#endif

/* 屏幕方向：0=竖屏 240x320（默认），1=横屏 320x240 */
#ifndef LCD_LANDSCAPE
#define LCD_LANDSCAPE     0
#endif

/* 触摸坐标校准参数位于 bsp_touch.c 的 s_cal 结构体：
 * 若坐标方向不对，修改 swap_xy / invert_x / invert_y；
 * 若坐标范围不准，修改 x_min/x_max/y_min/y_max（可用串口打印 raw 值后填入）。*/

#endif /* __APP_CONFIG_H */
