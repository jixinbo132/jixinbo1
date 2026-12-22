#ifndef __APP_MQTT_H
#define __APP_MQTT_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "bsp_dht11.h"

/* 注册 LED 命令队列，收到的远程控制命令会投递到该队列 */
void MQTT_SetLedQueue(QueueHandle_t q);

/* 由 DHT11 任务在读取成功后调用，MQTT 任务负责发布，二者不阻塞 */
void MQTT_SetSensor(const DHT11_Data *data, uint8_t valid);

/* FreeRTOS 任务入口：连 WiFi、建 TCP、跑 MQTT 协议、心跳与自动重连 */
void MQTT_Task(void *arg);

#endif /* __APP_MQTT_H */
