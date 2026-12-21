#ifndef __APP_MONITOR_H
#define __APP_MONITOR_H

/**
 * @file    app_monitor.h
 * @brief   温湿度双分屏监测模块（适配 FreeRTOS 标准库根工程）
 * @details 作为独立任务 Task_LCD 运行；DHT11 数据由原 Task_DHT11 通过
 *          MONITOR_SetSensor() 推送，避免两个任务争抢单总线。
 *          分屏 0：实时监测（大字温度/湿度 + 状态 + 采样次数）
 *          分屏 1：数据统计（历史最高/最低 + 运行时间）
 *          按 KEY2(PC13，高电平有效) 切换分屏。
 */
#include "stm32f10x.h"
#include "bsp_dht11.h"

typedef struct {
    uint8_t  sensor_ok;
    uint32_t sample_count;
    uint32_t run_sec;
    int16_t  temp_max;     /* x10 */
    int16_t  temp_min;
    uint16_t humi_max;
    uint16_t humi_min;
} MonitorStats_t;

extern MonitorStats_t g_monitor;

void MONITOR_Init(void);                              /* 初始化 LCD/触摸/UI + 首屏显示 */
void MONITOR_SetSensor(const DHT11_Data *d, uint8_t ok); /* 由 Task_DHT11 推送数据 */
void MONITOR_Task(void *arg);                         /* FreeRTOS 任务入口 */
uint8_t MONITOR_GetScreen(void);
uint8_t MONITOR_IsAborted(void);                      /* abort 虚拟按键暂停采集 */

#endif /* __APP_MONITOR_H */
