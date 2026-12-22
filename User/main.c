#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"
#include "app_config.h"
#include "app_mqtt.h"

/* ============================================================
 * 整合版总开关
 *  - ENABLE_BEEP = 0：蜂鸣器彻底不响（不建任务、不翻转、不响应串口命令）
 *    BEEP_Init() 仍会调用，把 PA8 固定输出低，保证硬件上不发声
 *  - USE_MONITOR = 1：液晶/触摸/温湿度双分屏模块（唯一主界面）
 * ============================================================ */
#define ENABLE_BEEP      0

#ifndef USE_MONITOR
#define USE_MONITOR  1
#endif
#if USE_MONITOR
#include "app_monitor.h"
#endif
#if USE_PEDOMETER
#include "app_pedometer.h"
#endif

/* 任务之间传递的命令码 */
#define CMD_LED_START    1
#define CMD_LED_STOP     2
#define CMD_LED_TOGGLE   3
#if ENABLE_BEEP
#define CMD_BEEP_ON      4
#define CMD_BEEP_OFF     5
#define CMD_BEEP_TOGGLE  6
#endif

static QueueHandle_t qLed;
#if ENABLE_BEEP
static QueueHandle_t qBeep;
#endif

static void UART_PrintStr(char *str)
{
    while (*str)
    {
        USART_SendByte(DEBUG_USARTx, *str++);
    }
}

static void UART_PrintNum(uint16_t num)
{
    char digit[5];
    uint8_t i = 0;

    if (num == 0)
    {
        USART_SendByte(DEBUG_USARTx, '0');
        return;
    }
    while (num)
    {
        digit[i++] = (char)('0' + num % 10);
        num /= 10;
    }
    while (i)
    {
        USART_SendByte(DEBUG_USARTx, digit[--i]);
    }
}

static void LED_SetPhase(uint8_t phase)
{
    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();
    switch (phase)
    {
        case 0: LED_R_ON(); break;
        case 2: LED_G_ON(); break;
        case 4: LED_B_ON(); break;
        default: break;
    }
}

/* LED 任务：500ms 红/灭/绿/灭/蓝/灭 循环，由队列命令控制 */
static void Task_LED(void *arg)
{
    uint8_t cmd;
    uint8_t running = 0;
    uint8_t phase = 0;

    (void)arg;
    for (;;)
    {
        if (xQueueReceive(qLed, &cmd, 0) == pdTRUE)
        {
            switch (cmd)
            {
                case CMD_LED_START:
                    running = 1;
                    phase = 0;
                    LED_SetPhase(phase);
                    break;
                case CMD_LED_STOP:
                    running = 0;
                    LED_SetPhase(6);
                    break;
                case CMD_LED_TOGGLE:
                    running = !running;
                    phase = 0;
                    LED_SetPhase(running ? phase : 6);
                    break;
                default:
                    break;
            }
        }

        if (running)
        {
            phase++;
            if (phase >= 6) phase = 0;
            LED_SetPhase(phase);
            vTaskDelay(500);
        }
        else
        {
            vTaskDelay(50);
        }
    }
}

#if ENABLE_BEEP
/* 蜂鸣器任务：由队列命令控制开/关/翻转（整合版默认不编译） */
static void Task_BEEP(void *arg)
{
    uint8_t cmd;
    uint8_t on = 0;

    (void)arg;
    for (;;)
    {
        if (xQueueReceive(qBeep, &cmd, 0) == pdTRUE)
        {
            switch (cmd)
            {
                case CMD_BEEP_ON:
                    on = 1;
                    BEEP_ON();
                    break;
                case CMD_BEEP_OFF:
                    on = 0;
                    BEEP_OFF();
                    break;
                case CMD_BEEP_TOGGLE:
                    on = !on;
                    if (on) BEEP_ON(); else BEEP_OFF();
                    break;
                default:
                    break;
            }
        }
        vTaskDelay(50);
    }
}
#endif  /* ENABLE_BEEP */

/* 按键任务：KEY1 翻转 LED；KEY2 由显示模块用于切屏（不再触发蜂鸣器） */
static void Task_KEY(void *arg)
{
    uint8_t cmd;

    (void)arg;
    for (;;)
    {
        if (KEY_ReadKey1())
        {
            cmd = CMD_LED_TOGGLE;
            xQueueSend(qLed, &cmd, 0);
        }
#if ENABLE_BEEP
        if (KEY_ReadKey2())
        {
            cmd = CMD_BEEP_TOGGLE;
            xQueueSend(qBeep, &cmd, 0);
        }
#else
        /* KEY2 仅由显示模块直接读 PC13 电平做切屏边沿检测，
           这里不读 EXTI 事件标志，也不产生任何蜂鸣器动作 */
#endif
        vTaskDelay(10);
    }
}

/* 串口任务：字符命令 1/2/3/4 */
static void Task_USART(void *arg)
{
    char ch;
    uint8_t cmd;

    (void)arg;
    for (;;)
    {
        ch = USART1_GetCommand();
        if (ch)
        {
            switch (ch)
            {
                case '1': cmd = CMD_LED_START;  xQueueSend(qLed, &cmd, 0); break;
                case '2': cmd = CMD_LED_STOP;   xQueueSend(qLed, &cmd, 0); break;
#if USE_PEDOMETER
                case '5': PEDO_ResetSteps(); UART_PrintStr("Steps cleared\r\n"); break;
#endif
#if ENABLE_BEEP
                case '3': cmd = CMD_BEEP_ON;    xQueueSend(qBeep, &cmd, 0); break;
                case '4': cmd = CMD_BEEP_OFF;   xQueueSend(qBeep, &cmd, 0); break;
#endif
                default: break;
            }
        }
        vTaskDelay(10);
    }
}

/* DHT11 任务：每 2 秒读取一次并通过串口打印。
   进入临界区保护单总线时序，防止被其他任务打断。 */
static void Task_DHT11(void *arg)
{
    DHT11_Data data;
    uint8_t ret;

    (void)arg;
    vTaskDelay(2000);   /* 上电后等待传感器稳定 */

    for (;;)
    {
#if USE_MONITOR
        /* abort 虚拟按键：暂停采样，back 后自动恢复 */
        if (MONITOR_IsAborted())
        {
            vTaskDelay(2000);
            continue;
        }
#endif
        taskENTER_CRITICAL();
        ret = DHT11_ReadData(&data);
        taskEXIT_CRITICAL();

        if (ret == DHT11_OK)
        {
#if USE_MONITOR
            MONITOR_SetSensor(&data, 1);   /* 推送数据给液晶显示模块（不重复读总线） */
            MQTT_SetSensor(&data, 1);     /* 推送数据给物联网任务，由它发布到 MQTT */
#endif
            UART_PrintStr("Temp: ");
            if (data.temp_neg) USART_SendByte(DEBUG_USARTx, '-');
            UART_PrintNum(data.temp_int);
            USART_SendByte(DEBUG_USARTx, '.');
            UART_PrintNum(data.temp_dec);
            UART_PrintStr(" C, Humi: ");
            UART_PrintNum(data.humi_int);
            USART_SendByte(DEBUG_USARTx, '.');
            UART_PrintNum(data.humi_dec);
            UART_PrintStr(" %RH\r\n");
        }
        else
        {
#if USE_MONITOR
            MONITOR_SetSensor(&data, 0);   /* 读取失败，通知显示模块标记异常 */
            MQTT_SetSensor(&data, 0);      /* 读取失败时不发布无效数据 */
#endif
            UART_PrintStr("DHT11 error: ");
            UART_PrintNum(ret);
            UART_PrintStr("\r\n");
        }

        vTaskDelay(2000);   /* DHT11 最小采样间隔 */
    }
}

int main(void)
{
    /* FreeRTOS 在 Cortex-M3 上要求使用优先级分组 4 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    LED_Init();
    BEEP_Init();
    KEY_Init();
    USART1_Init(USART1_BAUDRATE);
    DHT11_Init();

    qLed  = xQueueCreate(4, sizeof(uint8_t));
    MQTT_SetLedQueue(qLed);          /* MQTT 下行命令复用 LED 队列 */
#if ENABLE_BEEP
    qBeep = xQueueCreate(4, sizeof(uint8_t));
#endif

    xTaskCreate(Task_LED,   "LED",   256, NULL, 2, NULL);
#if ENABLE_BEEP
    xTaskCreate(Task_BEEP,  "BEEP",  128, NULL, 2, NULL);
#endif
    xTaskCreate(Task_KEY,   "KEY",   128, NULL, 3, NULL);
    xTaskCreate(Task_USART, "USART", 192, NULL, 3, NULL);
    xTaskCreate(Task_DHT11, "DHT11", 256, NULL, 2, NULL);

#if USE_MONITOR
    /* 温湿度双分屏液晶显示任务（独立模块，KEY2 高电平有效切换分屏） */
    xTaskCreate(MONITOR_Task, "LCD", 512, NULL, 2, NULL);
#endif
    /* 物联网任务：ESP8266 透传 MQTT，上报温湿度并接收远程控制 */
    xTaskCreate(MQTT_Task, "MQTT", 512, NULL, 2, NULL);

#if USE_PEDOMETER
    /* MPU-6050 计步任务：50Hz 采样，优先级高于显示任务保证采样节拍 */
    xTaskCreate(PEDO_Task, "PEDO", 256, NULL, 3, NULL);
#endif

    vTaskStartScheduler();

    for (;;)
    {
    }
}
