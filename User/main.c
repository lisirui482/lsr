#include "stm32f10x.h"
#include "bsp_systick.h"
#include "bsp_led.h"

/*
 * @brief  指南者开发板：RGB 七彩流水灯
 * @note   STM32F103VET6 + 标准外设库
 *         循环顺序：红 -> 绿 -> 蓝 -> 黄 -> 青 -> 品红 -> 白
 *         每种颜色保持 500ms，延时由 bsp_systick 的 Delay_ms 提供。
 */
int main(void)
{
    /* SystemInit() 由启动文件在 main 之前调用，系统时钟已配为 72MHz */
    SysTick_Init();     /* 滴答定时器：1ms 时基 */

    LED_Init();         /* PB5(R)/PB0(G)/PB1(B) 推挽输出，初始全灭 */

    while (1) {
        LED_SetColor(LED_COLOR_RED);      Delay_ms(500);
        LED_SetColor(LED_COLOR_GREEN);    Delay_ms(500);
        LED_SetColor(LED_COLOR_BLUE);     Delay_ms(500);
        LED_SetColor(LED_COLOR_YELLOW);   Delay_ms(500);
        LED_SetColor(LED_COLOR_CYAN);     Delay_ms(500);
        LED_SetColor(LED_COLOR_MAGENTA);  Delay_ms(500);
        LED_SetColor(LED_COLOR_WHITE);    Delay_ms(500);
    }
}
