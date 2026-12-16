#include "bsp_systick.h"

/* 毫秒计数器，由 SysTick 中断每 1ms 加 1 */
static volatile uint32_t s_tick_ms = 0;

/**
 * @brief  滴答定时器初始化
 * @note   野火指南者（STM32F103VET6）外部晶振 8MHz，
 *         SystemInit() 已把系统时钟倍频到 72MHz，SystemCoreClock = 72000000。
 *         SysTick_Config() 参数填 SystemCoreClock/1000 即 1ms 中断一次。
 * @retval 无
 */
void SysTick_Init(void)
{
    /* 若配置失败（返回非 0）则停在此处，便于调试 */
    if (SysTick_Config(SystemCoreClock / 1000) != 0) {
        while (1);
    }
}

/**
 * @brief  SysTick 中断服务函数
 * @note   【FreeRTOS】SysTick 已由内核 xPortSysTickHandler 接管
 *         （在 FreeRTOSConfig.h 中映射为 SysTick_Handler），此处必须保持注释，
 *         否则一旦本文件被加入工程就会出现 SysTick_Handler 重复定义。
 *         本 bsp_systick.c 当前未加入工程；保留其余函数仅为兼容旧代码。
 */
/* void SysTick_Handler(void)
{
    s_tick_ms++;
} */

uint32_t SysTick_GetTick(void)
{
    return s_tick_ms;
}

/**
 * @brief  毫秒延时
 * @note   用“当前值 - 起始值”的差值判断，天然兼容 uint32_t 溢出回绕。
 */
void Delay_ms(uint32_t ms)
{
    uint32_t start = SysTick_GetTick();
    while ((SysTick_GetTick() - start) < ms) {
        /* 等待滴答中断递增计数器 */
    }
}
