#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/*
 * 野火指南者原理图：板载 RGB 三色 LED
 *   R -> PB5
 *   G -> PB0
 *   B -> PB1
 *
 * 接法：共阳（公共端接 3.3V），IO 输出低电平点亮、高电平熄灭。
 * ------------------------------------------------------------------
 * 如果你的板子是共阴（公共端接 GND），只需把下面两个宏对调即可：
 *   #define LED_ON(port, pin)    GPIO_SetBits(port, pin)
 *   #define LED_OFF(port, pin)   GPIO_ResetBits(port, pin)
 * 应用层代码完全不用改。
 */
#define LED_R_GPIO_PORT   GPIOB
#define LED_R_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_R_GPIO_PIN    GPIO_Pin_5

#define LED_G_GPIO_PORT   GPIOB
#define LED_G_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_G_GPIO_PIN    GPIO_Pin_0

#define LED_B_GPIO_PORT   GPIOB
#define LED_B_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_B_GPIO_PIN    GPIO_Pin_1

/* 共阳：低电平点亮；若改共阴，把下面两行对调 */
#define LED_ON(port, pin)    GPIO_ResetBits((port), (pin))
#define LED_OFF(port, pin)   GPIO_SetBits((port), (pin))

/* 7 色定义：R/G/B 三个 bit，1 表示该颜色点亮 */
#define LED_COLOR_RED      0x01
#define LED_COLOR_GREEN    0x02
#define LED_COLOR_BLUE     0x04
#define LED_COLOR_YELLOW   (LED_COLOR_RED  | LED_COLOR_GREEN)   /* 红+绿 */
#define LED_COLOR_CYAN     (LED_COLOR_GREEN| LED_COLOR_BLUE)    /* 绿+蓝 */
#define LED_COLOR_MAGENTA  (LED_COLOR_RED  | LED_COLOR_BLUE)    /* 红+蓝 */
#define LED_COLOR_WHITE    (LED_COLOR_RED  | LED_COLOR_GREEN | LED_COLOR_BLUE)

/* 七色循环参数 */
#define LED_CYCLE_PERIOD_MS   500    /* 每种颜色点亮时长 */

void LED_Init(void);
void LED_Red_On(void);
void LED_Green_On(void);
void LED_Blue_On(void);
void LED_All_Off(void);
void LED_SetColor(uint8_t color);

/* 七色循环控制（软件时基：由主循环每轮调用一次 Process 累加，不占定时器） */
void LED_Cycle_Start(void);    /* 启动循环：立即显示第一种颜色(红) */
void LED_Cycle_Stop(void);     /* 停止循环并熄灭 LED */
uint8_t LED_Cycle_IsOn(void);  /* 返回循环是否在运行 */
void LED_Cycle_Process(void);  /* 放到 while(1) 中周期调用，配合软件1ms时基换色 */

#endif /* __BSP_LED_H */
