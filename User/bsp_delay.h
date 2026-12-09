#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/*
 * 纯软件延时（不使用 SysTick，也不使用任何定时器）
 * 原理：让 CPU 空转执行指令消耗时间，靠循环次数粗略换算时间。
 * 精度不高，仅用于按键消抖和主循环的软件时基，满足本实验要求。
 */
void Delay_ms(uint32_t ms);

#endif /* __BSP_DELAY_H */
