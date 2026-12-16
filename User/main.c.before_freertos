#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_usart.h"
#include "bsp_dht11.h"

/*
 * 指南者开发板：七色灯 + 双按键(外部中断) + DHT11 温湿度串口显示
 * ------------------------------------------------------------------
 * 硬件：
 *   RGB LED：R=PB5、G=PB0、B=PB1，共阳(低电平点亮)
 *   K1=PA0、K2=PC13，高电平有效，外部中断上升沿触发
 *   蜂鸣器：PA8
 *   DHT11 ：VCC->3.3V，GND->GND，DATA->PB12（见 bsp_dht11.h 宏）
 *   串口  ：USART1 TX=PA9/RX=PA10，115200 8N1 -> 串口调试助手
 *
 * 功能：
 *   K1：启动/停止七色循环；K2：蜂鸣器开/关（均走外部中断）
 *   每约 2 秒读取一次 DHT11，并通过串口打印温度、湿度。
 *   不使用任何定时器/定时中断，延时全部由软件产生。
 */

/* 把 0~255 整数转成十进制字符串（不依赖 printf），返回长度 */
static uint8_t NumToStr(uint8_t num, char *buf)
{
    char tmp[4];
    uint8_t i = 0;
    uint8_t len = 0;

    if (num == 0) {
        buf[0] = '0';
        return 1;
    }
    while (num > 0) {
        tmp[i++] = (char)('0' + (num % 10));
        num /= 10;
    }
    while (i > 0) {
        buf[len++] = tmp[--i];
    }
    return len;
}

/* 拼接并发送一行：Temperature: XX C   Humidity: YY % */
static void PrintEnv(uint8_t temperature, uint8_t humidity)
{
    char line[64];
    uint8_t n = 0;
    const char *s;

    s = "Temperature: ";
    while (*s) { line[n++] = *s++; }
    n += NumToStr(temperature, &line[n]);

    s = " C   Humidity: ";
    while (*s) { line[n++] = *s++; }
    n += NumToStr(humidity, &line[n]);

    s = " %\r\n";
    while (*s) { line[n++] = *s++; }
    line[n] = '\0';

    USART1_SendString(line);
}

int main(void)
{
    /* C90：变量声明集中在函数开头 */
    uint8_t led_on  = 0;    /* 0=灭，1=七色循环亮 */
    uint8_t beep_on = 0;    /* 0=停，1=响 */
    uint8_t temperature = 0;
    uint8_t humidity = 0;
    uint8_t ret;
    uint16_t tick = 0;      /* 主循环软件计数，每轮约 1ms */

    LED_Init();
    KEY_EXTI_Init();        /* PA0/PC13 外部中断初始化 */
    BEEP_Init();
    USART1_Init();          /* USART1 115200 8N1 */
    DHT11_Init();           /* DHT11 DATA = PB12 */

    USART1_SendString("\r\n=== DHT11 Monitor (DATA=PB12) ===\r\n");

    while (1) {
        /* ---- K1：外部中断捕获按下沿，主循环执行动作 ---- */
        if (KEY1_PressEvent()) {
            led_on = !led_on;
            if (led_on) {
                LED_Cycle_Start();
            } else {
                LED_Cycle_Stop();
            }
        }

        /* ---- K2：外部中断捕获按下沿 ---- */
        if (KEY2_PressEvent()) {
            beep_on = !beep_on;
            if (beep_on) {
                BEEP_ON();
            } else {
                BEEP_OFF();
            }
        }

        /* 消抖锁定倒计时 */
        KEY_Debounce_Process();

        /* 七色循环时基 */
        LED_Cycle_Process();

        /* ---- 每约 2 秒读取并打印一次温湿度 ---- */
        if (++tick >= 2000) {
            tick = 0;
            ret = DHT11_Read(&temperature, &humidity);
            if (ret == 0) {
                PrintEnv(temperature, humidity);
            } else {
                USART1_SendString("DHT11 read error!\r\n");
            }
        }

        /* 软件 1ms 时基 */
        Delay_ms(1);
    }
}
