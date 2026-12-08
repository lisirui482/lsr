#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

/* 滴答定时器初始化：1ms 一次中断，作为系统时基 */
void SysTick_Init(void);

/* 返回从开机至今的毫秒数（32 位溢出回绕不影响“差值”比较） */
uint32_t SysTick_GetTick(void);

/* 阻塞式毫秒延时（基于滴答计时器，不占用普通定时器） */
void Delay_ms(uint32_t ms);

#endif /* __BSP_SYSTICK_H */
