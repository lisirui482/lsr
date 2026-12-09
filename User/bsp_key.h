#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者原理图第 2 页“按键”区块（已放大核对）：
 *   KEY1 -> PA0，KEY2 -> PC13
 *   R4/R5 4.7K 下拉到 GND，按键 K1/K2 另一端接 3V3，C6/C14 为并联消抖电容
 *   => 未按下 = 低电平(0)，按下 = 高电平(1)，即【高电平有效】
 *
 * 注意：这与很多“按键接地 + 上拉”的板子相反，本板按下读到的是高电平。
 * ------------------------------------------------------------------
 * 若你的实际板子是“按键接地 + 4.7K 上拉到 3V3”（按下为低），
 * 只需把 KEY_PRESSED 由 1 改为 0，并把 .c 中的 GPIO_Mode 改为 IPU，
 * 其余代码不用动。
 */
#define KEY1_GPIO_PORT    GPIOA
#define KEY1_GPIO_CLK     RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN     GPIO_Pin_0

#define KEY2_GPIO_PORT    GPIOC
#define KEY2_GPIO_CLK     RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN     GPIO_Pin_13

/* 按下时的有效电平：1 = 高电平（本板下拉到GND，按下接3V3）；0 = 低电平 */
#define KEY_PRESSED       1

/* 软件消抖短延时（ms） */
#define KEY_DEBOUNCE_MS   20

void KEY_Init(void);
uint8_t KEY1_PressEvent(void);   /* 返回 1 表示本次扫描到一次新的“按下沿” */
uint8_t KEY2_PressEvent(void);

#endif /* __BSP_KEY_H */
