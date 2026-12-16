#include "stm32f10x.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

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

int main(void)
{
    DHT11_Data data;
    uint8_t ret;

    USART1_Init(USART1_BAUDRATE);
    DHT11_Init();

    DHT11_DelayMs(2000);   /* sensor needs 2s to stabilize after power-on */

    UART_PrintStr("DHT11 ready\r\n");

    while (1)
    {
        ret = DHT11_ReadData(&data);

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

        DHT11_DelayMs(2000);   /* DHT11 minimum sampling interval 2s */
    }
}
