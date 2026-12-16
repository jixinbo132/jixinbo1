#include "bsp_dht11.h"

/* DWT cycle counter (Cortex-M3). Independent of SysTick, which FreeRTOS owns. */
#define DWT_CTRL      (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT    (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR         (*(volatile uint32_t *)0xE000EDFCUL)

static void DHT11_DelayInit(void)
{
    DEMCR |= (1UL << 24);        /* TRCENA: enable trace/DWT */
    DWT_CYCCNT = 0;
    DWT_CTRL |= (1UL << 0);      /* CYCCNTENA: run cycle counter */
}

static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start = DWT_CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000UL);
    while ((DWT_CYCCNT - start) < cycles)
    {
    }
}

void DHT11_DelayMs(uint32_t ms)
{
    while (ms--)
    {
        DHT11_DelayUs(1000);
    }
}

static void DHT11_ModeOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static void DHT11_ModeInput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin  = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

void DHT11_Init(void)
{
    DHT11_DelayInit();
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DHT11_ModeOutput();
    DHT11_DQ_HIGH();
}

uint8_t DHT11_ReadData(DHT11_Data *data)
{
    uint8_t buf[5] = {0};
    uint8_t i, j;
    uint16_t t;

    DHT11_ModeOutput();
    DHT11_DQ_LOW();
    DHT11_DelayUs(20000);          /* start signal: low 18~30ms */
    DHT11_DQ_HIGH();
    DHT11_DelayUs(30);             /* release: 10~35us */

    DHT11_ModeInput();

    t = 0;
    while (DHT11_DQ_READ() && ++t < 200) DHT11_DelayUs(1);   /* wait response low */
    if (t >= 200) return DHT11_ERR_NORESP;

    t = 0;
    while (!DHT11_DQ_READ() && ++t < 200) DHT11_DelayUs(1);  /* wait response high */
    if (t >= 200) return DHT11_ERR_NORESP;

    t = 0;
    while (DHT11_DQ_READ() && ++t < 200) DHT11_DelayUs(1);   /* wait data start low */
    if (t >= 200) return DHT11_ERR_NORESP;

    for (i = 0; i < 5; i++)
    {
        for (j = 0; j < 8; j++)
        {
            t = 0;
            while (!DHT11_DQ_READ() && ++t < 200) DHT11_DelayUs(1); /* 50us low */
            if (t >= 200) return DHT11_ERR_TIMEOUT;

            DHT11_DelayUs(40);     /* 0: high ~24us, 1: high ~71us */
            buf[i] <<= 1;
            if (DHT11_DQ_READ()) buf[i] |= 1;

            t = 0;
            while (DHT11_DQ_READ() && ++t < 200) DHT11_DelayUs(1); /* high end */
            if (t >= 200) return DHT11_ERR_TIMEOUT;
        }
    }

    if (buf[4] != (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]))
    {
        return DHT11_ERR_CHECKSUM;
    }

    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    data->temp_int = buf[2];
    data->temp_dec = buf[3] & 0x7F;
    data->temp_neg = (buf[3] & 0x80) ? 1 : 0;

    return DHT11_OK;
}
