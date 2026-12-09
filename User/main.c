#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_beep.h"

/*
 * 指南者开发板综合实验：RGB 七色灯 + 双按键控制
 * ------------------------------------------------------------------
 * 硬件（已按原理图第 2 页确认）：
 *   RGB LED：R=PB5、G=PB0、B=PB1，共阳(低电平点亮)
 *   KEY1   ：PA0，4.7K 下拉到 GND、按键接 3V3，按下为高电平
 *   KEY2   ：PC13，4.7K 下拉到 GND、按键接 3V3，按下为高电平
 *   蜂鸣器 ：PA8，有源蜂鸣器，沿用 BEEP_ON / BEEP_OFF
 *
 * 关键约束：不使用任何定时器（无 SysTick 定时中断、无定时器中断）。
 *   时基全部由主循环 + bsp_delay 的纯软件延时产生。
 *
 * 功能：
 *   K1：按一次 -> 点亮(启动七色循环：红绿蓝黄青紫白，每色约500ms)；
 *       再按一次 -> 熄灭(停止循环并全灭)。
 *   K2：按一次 -> 蜂鸣器响；再按一次 -> 蜂鸣器停。
 *   七色闪烁与按键控制并行运行，互不阻塞。
 */
int main(void)
{
    /* 状态变量：记录当前亮/灭、响/停（C90 要求声明放在函数开头） */
    uint8_t led_on  = 0;    /* 0=灭，1=七色循环亮 */
    uint8_t beep_on = 0;    /* 0=停，1=响 */

    /* SystemInit() 由启动文件在 main 之前调用，系统时钟已配为 72MHz */
    /* 注意：这里不调用 SysTick_Init()，本程序不使用任何定时器 */

    LED_Init();         /* PB5/PB0/PB1 推挽输出，初始全灭 */
    KEY_Init();         /* PA0/PC13 下拉输入，按下为高电平 */
    BEEP_Init();        /* PA8 推挽输出，初始关闭 */

    while (1) {
        /* ---- K1：按一次翻转一次 LED（按下沿才触发，按住不连跳） ---- */
        if (KEY1_PressEvent()) {
            led_on = !led_on;
            if (led_on) {
                LED_Cycle_Start();      /* 点亮：启动七色循环 */
            } else {
                LED_Cycle_Stop();       /* 熄灭：停止并全灭 */
            }
        }

        /* ---- K2：按一次翻转一次蜂鸣器 ---- */
        if (KEY2_PressEvent()) {
            beep_on = !beep_on;
            if (beep_on) {
                BEEP_ON();              /* 响 */
            } else {
                BEEP_OFF();             /* 停 */
            }
        }

        /* ---- 软件时基：推进七色循环换色 ---- */
        LED_Cycle_Process();

        /* ---- 软件 1ms 延时：作为主循环的软件时基，不用定时器 ---- */
        /* 主循环每轮约 1ms，LED_Cycle_Process 累加 500 次约 500ms 换色 */
        Delay_ms(1);
    }
}
