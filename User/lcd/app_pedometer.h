#ifndef __APP_PEDOMETER_H
#define __APP_PEDOMETER_H

/**
 * @file    app_pedometer.h
 * @brief   MPU-6050 三轴加速度计步模块（FreeRTOS 独立任务）
 *
 * 算法：合成加速度 → 滑动基线去重力 → 动态阈值 + 局部峰值检测
 *       + 250ms 最小步间隔 + 连续 3 峰确认，抗抖动误计步。
 */
#include "stm32f10x.h"

void     PEDO_Init(void);                 /* 初始化 MPU6050 与算法状态 */
void     PEDO_Task(void *arg);            /* 采样任务，20ms 一次（50Hz） */
uint32_t PEDO_GetSteps(void);             /* 累计步数 */
uint16_t PEDO_GetSpm(void);              /* 步频：步/分钟 */
uint8_t  PEDO_IsReady(void);             /* MPU6050 是否在线 */
uint8_t  PEDO_IsWalking(void);           /* 1=正在行走，0=静止 */
void     PEDO_ResetSteps(void);          /* 步数清零（串口命令 5） */
void     PEDO_SetPaused(uint8_t paused); /* abort 虚拟按键暂停计步 */

#endif /* __APP_PEDOMETER_H */
