#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_beep.h"

/*
 * 指南者开发板综合实验：RGB 七色灯 + 双按键控制（外部中断版）
 * ------------------------------------------------------------------
 * 硬件（已按原理图第 2 页确认）：
 *   RGB LED：R=PB5、G=PB0、B=PB1，共阳(低电平点亮)
 *   KEY1   ：PA0，4.7K 下拉到 GND、按键接 3V3，按下为高电平
 *   KEY2   ：PC13，4.7K 下拉到 GND、按键接 3V3，按下为高电平
 *   蜂鸣器 ：PA8，有源蜂鸣器，沿用 BEEP_ON / BEEP_OFF
 *
 * 本次改动：K1/K2 由主循环轮询改为 EXTI 外部中断触发，按下瞬间即可响应，
 *   灵敏度更高；仍然不使用任何定时器/定时中断，七色循环继续用主循环软件时基。
 *
 * 功能保持不变：
 *   K1：按一次 -> 点亮(启动七色循环：红绿蓝黄青紫白，每色约500ms)；
 *       再按一次 -> 熄灭(停止循环并全灭)。
 *   K2：按一次 -> 蜂鸣器响；再按一次 -> 蜂鸣器停。
 */
int main(void)
{
    /* 状态变量：记录当前亮/灭、响/停（C90 要求声明放在函数开头） */
    uint8_t led_on  = 0;    /* 0=灭，1=七色循环亮 */
    uint8_t beep_on = 0;    /* 0=停，1=响 */

    LED_Init();         /* PB5/PB0/PB1 推挽输出，初始全灭 */
    KEY_EXTI_Init();    /* PA0/PC13 外部中断初始化，上升沿触发 */
    BEEP_Init();        /* PA8 推挽输出，初始关闭 */

    while (1) {
        /* ---- K1：外部中断捕获按下沿，主循环只做动作 ---- */
        if (KEY1_PressEvent()) {
            led_on = !led_on;
            if (led_on) {
                LED_Cycle_Start();      /* 点亮：启动七色循环 */
            } else {
                LED_Cycle_Stop();       /* 熄灭：停止并全灭 */
            }
        }

        /* ---- K2：外部中断捕获按下沿 ---- */
        if (KEY2_PressEvent()) {
            beep_on = !beep_on;
            if (beep_on) {
                BEEP_ON();              /* 响 */
            } else {
                BEEP_OFF();             /* 停 */
            }
        }

        /* ---- 消抖锁定倒计时（无定时器，靠主循环软件计数） ---- */
        KEY_Debounce_Process();

        /* ---- 软件时基：推进七色循环换色 ---- */
        LED_Cycle_Process();

        /* ---- 软件 1ms 延时：作为主循环的软件时基 ---- */
        Delay_ms(1);
    }
}
