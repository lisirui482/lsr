#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者原理图第 2 页“按键”区块：
 *   KEY1 -> PA0，KEY2 -> PC13
 *   R4/R5 4.7K 下拉到 GND，按键另一端接 3V3，按下为高电平（高电平有效）。
 *
 * 本次改动：按键由原来的主循环轮询改为外部中断（EXTI）方式。
 *   KEY1 = PA0 -> EXTI0  -> EXTI0_IRQn
 *   KEY2 = PC13 -> EXTI13 -> EXTI15_10_IRQn
 *   上升沿触发（按下瞬间），中断里只置事件标志并加锁消抖，不做耗时操作。
 *
 * 注意：仍然不使用任何定时器 / 定时中断，消抖靠主循环软件计数完成，
 *       满足“不使用定时器”的实验约束。
 */
#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0
#define KEY1_PORT_SOURCE    GPIO_PortSourceGPIOA
#define KEY1_PIN_SOURCE     GPIO_PinSource0
#define KEY1_EXTI_LINE      EXTI_Line0
#define KEY1_IRQn           EXTI0_IRQn

#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13
#define KEY2_PORT_SOURCE    GPIO_PortSourceGPIOC
#define KEY2_PIN_SOURCE     GPIO_PinSource13
#define KEY2_EXTI_LINE      EXTI_Line13
#define KEY2_IRQn           EXTI15_10_IRQn

/* 消抖计数：主循环每轮减 1，配合 Delay_ms(1) 约为 20ms */
#define KEY_DEBOUNCE_LOOPS  20

void KEY_EXTI_Init(void);
uint8_t KEY1_PressEvent(void);   /* 返回 1 表示中断检测到一次新的按下 */
uint8_t KEY2_PressEvent(void);
void KEY_Debounce_Process(void); /* 放到 while(1) 中每轮调用一次 */

#endif /* __BSP_KEY_H */
