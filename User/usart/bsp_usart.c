#include "bsp_usart.h"

/* 由接收中断填充的 char 命令缓存 */
static volatile char s_cmdByte = 0;

/**
  * @brief  配置 USART1：PA9=TX，PA10=RX，使能接收中断
  * @param  baudRate：波特率（例如 USART1_BAUDRATE）
  * @retval 无
  */
void USART1_Init(uint32_t baudRate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 使能 GPIOA 与 USART1 时钟 */
    DEBUG_USART_GPIO_APBxClkCmd(DEBUG_USART_GPIO_CLK, ENABLE);
    DEBUG_USART_APBxClkCmd(DEBUG_USART_CLK, ENABLE);

    /* PA9：复用功能推挽输出（TX） */
    GPIO_InitStructure.GPIO_Pin = DEBUG_USART_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStructure);

    /* PA10：浮空输入（RX） */
    GPIO_InitStructure.GPIO_Pin = DEBUG_USART_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStructure);

    /* USART 参数：8 数据位，1 停止位，无校验，无硬件流控 */
    USART_InitStructure.USART_BaudRate = baudRate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USARTx, &USART_InitStructure);

    /* USART1 接收中断 NVIC：优先级低于按键 EXTI（0/0） */
    NVIC_InitStructure.NVIC_IRQChannel = DEBUG_USART_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);
    USART_Cmd(DEBUG_USARTx, ENABLE);

    s_cmdByte = 0;
}

/**
  * @brief  使用默认波特率初始化 USART（旧版兼容封装）
  */
void USART_Config(void)
{
    USART1_Init(DEBUG_USART_BAUDRATE);
}

/**
  * @brief  通过 USART1 发送一个 char（阻塞等待发送缓冲区为空）
  */
void USART_SendByte(USART_TypeDef* pUSARTx, char data)
{
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(pUSARTx, data);
}

/**
  * @brief  取出一个接收到的命令字符（0 表示暂无新命令）
  */
char USART1_GetCommand(void)
{
    char cmd = s_cmdByte;
    s_cmdByte = 0;
    return cmd;
}

/**
  * @brief  USART1 中断服务函数：把收到的每个字符回显，
  *         同时缓存为命令供任务读取
  */
void DEBUG_USART_IRQHandler(void)
{
    char ch;

    if (USART_GetITStatus(DEBUG_USARTx, USART_IT_RXNE) != RESET)
    {
        ch = (char)USART_ReceiveData(DEBUG_USARTx);
        s_cmdByte = ch;
        /* 仅 char 反馈：把同一字符发回电脑 */
        USART_SendData(DEBUG_USARTx, ch);
    }
}
