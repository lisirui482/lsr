#include "bsp_delay.h"

/*
 * 软件延时校准说明：
 *   SystemInit() 把系统时钟配为 72MHz。下面内层循环每循环一次大约消耗
 *   8 个指令周期，故 9000 次 ≈ 72000 周期 ≈ 1ms。
 *   这是粗略估算，精度受优化等级影响，用于消抖和 UI 时基完全够用。
 *   如果实测偏差较大，只需调整 SOFT_DELAY_COUNT 即可。
 */
#define SOFT_DELAY_COUNT   9000

/**
 * @brief  毫秒级软件延时（空循环，不占用任何定时器）
 * @param  ms : 延时的毫秒数（粗略）
 * @note   不使用 SysTick、不使用通用定时器；纯靠指令空转。
 */
void Delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms--) {
        i = SOFT_DELAY_COUNT;
        while (i--) {
            /* 空循环，消耗 CPU 时间 */
        }
    }
}
