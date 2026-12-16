#include "bsp_usart.h"

/**
 * @brief  USART1 初始化：115200 8N1，PA9(TX)/PA10(RX)
 */
void USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    /* 开启 USART1、GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(DEBUG_USART_CLK | DEBUG_USART_TX_CLK, ENABLE);

    /* TX(PA9)：复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_TX_PORT, &GPIO_InitStructure);

    /* RX(PA10)：浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_RX_PORT, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(DEBUG_USART, &USART_InitStructure);

    USART_Cmd(DEBUG_USART, ENABLE);
}

/** @brief 发送单字节（等待发送完成） */
void USART1_SendByte(uint8_t byte)
{
    while (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_TXE) == RESET) {
        /* 等待发送数据寄存器空 */
    }
    USART_SendData(DEBUG_USART, byte);
}

/** @brief 发送字符串（以 '\0' 结束） */
void USART1_SendString(const char *str)
{
    while (*str) {
        USART1_SendByte((uint8_t)*str++);
    }
}
