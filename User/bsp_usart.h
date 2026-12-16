#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口驱动（用于把温湿度打印到串口调试助手）
 * ------------------------------------------------------------------
 * TX = PA9，RX = PA10；默认 115200bps、8 数据位、1 停止位、无校验
 * 与你截图里串口助手的设置一致（COM4 / 115200 / None / 8 / 1）。
 */
#define DEBUG_USART          USART1
#define DEBUG_USART_CLK      RCC_APB2Periph_USART1
#define DEBUG_USART_TX_PORT  GPIOA
#define DEBUG_USART_TX_CLK   RCC_APB2Periph_GPIOA
#define DEBUG_USART_TX_PIN   GPIO_Pin_9
#define DEBUG_USART_RX_PORT  GPIOA
#define DEBUG_USART_RX_PIN   GPIO_Pin_10

#define USART_BAUDRATE       115200

void USART1_Init(void);
void USART1_SendByte(uint8_t byte);
void USART1_SendString(const char *str);

#endif /* __BSP_USART_H */
