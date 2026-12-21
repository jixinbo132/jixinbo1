#ifndef __APP_H
#define __APP_H

#include "stm32f10x.h"
#include "dht11.h"

/* 温湿度全局数据（DHT11 采集结果） */
extern DHT11_Data g_th;
extern uint8_t    g_sensor_ok;      /* 1=传感器正常, 0=异常 */
extern uint32_t   g_sample_count;   /* 成功采样次数 */
extern uint32_t   g_run_sec;        /* 运行秒数 */

/* 历史极值 */
extern int16_t  g_temp_max, g_temp_min;   /* 温度 x10, 如 312 = 31.2C */
extern uint16_t g_humi_max, g_humi_min;   /* 湿度 x10, 如 720 = 72.0% */

void APP_Init(void);
void APP_ShowSplash(void);
void APP_RefreshScreen(uint8_t screen);   /* 0=实时监测, 1=数据统计 */
void APP_UpdateData(void);                /* 更新极值与计数 */

#endif
