#ifndef __APP_MONITOR_H
#define __APP_MONITOR_H

/**
 * @file    app_monitor.h
 * @brief   温湿度双分屏监测模块（模块化接入原有工程）
 * @details 依赖原有工程的 bsp_lcd / gfx / bsp_dht11 / font_cn / app_ui(UI_Millis)。
 *          由 app_config.h 的 USE_MONITOR 开关控制是否编译进工程。
 *
 *          分屏 0：实时监测 —— 大字温度/湿度 + 状态 + 采样次数（中文字库）
 *          分屏 1：数据统计 —— 历史最高/最低 + 运行时间（中文字库）
 *          按 KEY2(PC13) 切换分屏；DHT11 每 2 秒采集一次。
 */

#include "stm32f10x.h"
#include "app_config.h"
#include "bsp_dht11.h"

/* 运行数据（供外部读取，也可由模块内部维护） */
typedef struct {
    uint8_t  sensor_ok;      /* 1=传感器正常, 0=异常 */
    uint32_t sample_count;   /* 成功采样次数 */
    uint32_t run_sec;        /* 运行秒数 */
    int16_t  temp_max;       /* 温度 x10, 如 312 = 31.2C */
    int16_t  temp_min;
    uint16_t humi_max;       /* 湿度 x10 */
    uint16_t humi_min;
} MonitorStats_t;

extern MonitorStats_t g_monitor;

void MONITOR_Init(void);
void MONITOR_KeyScan(void);          /* 轮询 KEY2，切换分屏 */
void MONITOR_Tick(void);             /* 周期采集 + 刷新，非阻塞，主循环调用 */
uint8_t MONITOR_GetScreen(void);     /* 返回当前分屏 0/1 */

#endif /* __APP_MONITOR_H */
