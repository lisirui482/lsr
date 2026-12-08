#include "stm32f10x.h"
#include "bsp_systick.h"
#include "beep_pattern.h"

/**
 * @brief  指南者开发板：蜂鸣器“两短一长”循环提示音
 * @note   STM32F103VET6 + 标准外设库（STD 库）
 *         时序：短响 150ms - 停 150ms - 短响 150ms - 停 150ms
 *               - 长响 500ms - 停 800ms，然后循环
 */
int main(void)
{
    /* SystemInit() 由启动文件在 main 之前调用，系统时钟已配为 72MHz */
    SysTick_Init();        /* 滴答定时器：1ms 时基 */

    BeepPattern_Init();    /* 蜂鸣器 PA8 初始化 */
    BeepPattern_Start();   /* 启动“两短一长”状态机 */

    while (1) {
        BeepPattern_Process();   /* 非阻塞轮询，不要在此加长延时 */

        /* 其他任务放在这里，例如按键扫描、传感器采集等 */
    }
}
