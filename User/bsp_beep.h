#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 野火指南者原理图：蜂鸣器网络 BEEP 接到 PA8 */
#define BEEP_GPIO_PORT   GPIOA
#define BEEP_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN    GPIO_Pin_8

/*
 * 指南者板载蜂鸣器经 NPN 三极管驱动：
 *   PA8 输出高电平 -> 三极管导通 -> 蜂鸣器响
 *   PA8 输出低电平 -> 三极管截止 -> 蜂鸣器不响
 * 若换成别的板子（PNP 低电平驱动），只需把下面两个宏对调即可。
 */
#define BEEP_ON()    GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()   GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Init(void);

#endif /* __BSP_BEEP_H */
