#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

/* command codes exchanged between tasks */
#define CMD_LED_START    1
#define CMD_LED_STOP     2
#define CMD_LED_TOGGLE   3
#define CMD_BEEP_ON      4
#define CMD_BEEP_OFF     5
#define CMD_BEEP_TOGGLE  6

static QueueHandle_t qLed;
static QueueHandle_t qBeep;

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

/* LED task: 500ms R/off/G/off/B/off sequence, controlled by commands */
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

/* BEEP task: on/off/toggle by commands */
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

/* KEY task: KEY1 toggles LED, KEY2 toggles buzzer */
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
        if (KEY_ReadKey2())
        {
            cmd = CMD_BEEP_TOGGLE;
            xQueueSend(qBeep, &cmd, 0);
        }
        vTaskDelay(10);
    }
}

/* USART task: char commands 1/2/3/4 */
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
                case '3': cmd = CMD_BEEP_ON;    xQueueSend(qBeep, &cmd, 0); break;
                case '4': cmd = CMD_BEEP_OFF;   xQueueSend(qBeep, &cmd, 0); break;
                default: break;
            }
        }
        vTaskDelay(10);
    }
}

/* DHT11 task: read every 2s and print to serial. Critical section protects
   the single-wire timing from preemption by other tasks. */
static void Task_DHT11(void *arg)
{
    DHT11_Data data;
    uint8_t ret;

    (void)arg;
    vTaskDelay(2000);   /* sensor stabilization after power-on */

    for (;;)
    {
        taskENTER_CRITICAL();
        ret = DHT11_ReadData(&data);
        taskEXIT_CRITICAL();

        if (ret == DHT11_OK)
        {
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
            UART_PrintStr("DHT11 error: ");
            UART_PrintNum(ret);
            UART_PrintStr("\r\n");
        }

        vTaskDelay(2000);   /* DHT11 minimum sampling interval */
    }
}

int main(void)
{
    /* FreeRTOS Cortex-M3 requires priority group 4 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    LED_Init();
    BEEP_Init();
    KEY_Init();
    USART1_Init(USART1_BAUDRATE);
    DHT11_Init();

    qLed  = xQueueCreate(4, sizeof(uint8_t));
    qBeep = xQueueCreate(4, sizeof(uint8_t));

    xTaskCreate(Task_LED,   "LED",   256, NULL, 2, NULL);
    xTaskCreate(Task_BEEP,  "BEEP",  128, NULL, 2, NULL);
    xTaskCreate(Task_KEY,   "KEY",   128, NULL, 3, NULL);
    xTaskCreate(Task_USART, "USART", 192, NULL, 3, NULL);
    xTaskCreate(Task_DHT11, "DHT11", 256, NULL, 2, NULL);

    vTaskStartScheduler();

    for (;;)
    {
    }
}
