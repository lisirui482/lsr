#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/*
 * DHT11 温湿度传感器（单总线）驱动
 * ------------------------------------------------------------------
 * 数据线(DATA)引脚：默认 PB12
 *   >>> 如果你的橙色 DATA 线接在别的引脚，只改下面这一行即可 <<<
 *   接线：VCC(红线)->3.3V，GND(棕/黑线)->GND，DATA(橙线)->PB12
 *   注意：DATA 最好在 VCC 与 DATA 之间加一个 4.7K 上拉电阻；
 *        若模块自带上拉则无需外接。
 *
 * 说明：用纯软件延时产生时序，不使用任何定时器，符合本实验“不用定时器”的约束。
 */
#define DHT11_GPIO_PORT    GPIOB
#define DHT11_GPIO_CLK     RCC_APB2Periph_GPIOB
#define DHT11_GPIO_PIN     GPIO_Pin_12

/* 返回值：0 = 读取成功，1 = 读取失败/无响应/校验错误 */
uint8_t DHT11_Init(void);
uint8_t DHT11_Read(uint8_t *temperature, uint8_t *humidity);

#endif /* __BSP_DHT11_H */
