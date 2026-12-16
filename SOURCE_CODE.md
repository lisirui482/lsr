# STM32 七色灯 + DHT11 温湿度监测 — 源代码汇总

> 仓库：`https://github.com/lisirui482/lsr.git`
>
> 本文件汇总了 Keil 工程中**全部用户级源代码**（不含 STM32 标准外设库），打开一个文件即可通读全部代码，便于查阅与作业提交。

## 一、功能概述

- **七色灯循环**：RGB LED 依次循环显示红、绿、蓝、黄、青、品红、白 7 种颜色。
- **K1 按键中断**：通过 EXTI0 外部中断控制七色灯的启动 / 停止，按键即时响应、带软件消抖。
- **K2 按键中断**：通过 EXTI13（EXTI15_10）外部中断控制蜂鸣器鸣叫 / 关闭。
- **DHT11 温湿度采集**：每约 2 秒通过单总线读取一次温度与湿度。
- **串口显示**：通过 USART1 以 115200-8-N-1 输出到串口助手，格式 `Temperature: 26 C   Humidity: 58 %`。

## 二、硬件接线

| 模块 | 引脚 | 说明 |
| --- | --- | --- |
| RGB LED | PB5 / PB0 / PB1 | 共阳（低电平点亮） |
| K1 | PA0 | 按键另一端接 GND，内部上拉，上升沿触发，控制七色灯启停 |
| K2 | PC13 | 按键另一端接 GND，内部上拉，上升沿触发，控制蜂鸣器 |
| 蜂鸣器 | 见 `bsp_beep.h` | 有源蜂鸣器 |
| DHT11 VCC | 3.3V | 红线 |
| DHT11 GND | GND | 棕 / 黑线 |
| DHT11 DATA | **PB12** | 橙线，建议 DATA 与 VCC 间并 4.7kΩ 上拉电阻（模块自带则无需） |
| USART1 TX | PA9 | 接 USB-TTL 的 RX |
| USART1 RX | PA10 | 接 USB-TTL 的 TX（本程序只发送，可不接） |

> 若 DHT11 数据线实际接在其他引脚，改 `bsp_dht11.h` 中的 `DHT11_GPIO_PORT` / `DHT11_GPIO_PIN` / 对应时钟宏后重新编译即可。

## 三、编译与烧录

1. 用 Keil MDK (uVision5) 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`。
2. 编译生成 HEX（工程已开启 `CreateHexFile`）。
3. 用 mcuisp / FlyMcu 将 HEX 烧录到单片机。
4. 打开串口助手，选择对应 COM 口，设置 **115200、8 数据位、1 停止位、无校验**，即可看到温湿度输出。

## 四、源代码清单

### 1. `User\main.c` — 主程序：七色灯循环 + 按键中断 + DHT11 采集 + 串口上报

```c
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
```

### 2. `User\bsp_led.h` — RGB 七色灯驱动头文件（引脚宏、颜色表、LED 宏）

```c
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
```

### 3. `User\bsp_led.c` — RGB 七色灯驱动实现

```c
#include "bsp_led.h"

/**
 * @brief  RGB LED GPIO 初始化
 * @note   PB5(R)/PB0(G)/PB1(B) 推挽输出，50MHz；初始化后立即全部熄灭。
 *         共阳接法下"熄灭"= 输出高电平。
 */
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOB 时钟（三个引脚同属 GPIOB） */
    RCC_APB2PeriphClockCmd(LED_R_GPIO_CLK | LED_G_GPIO_CLK | LED_B_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    LED_All_Off();
}

/**
 * @brief  设置 RGB 组合颜色
 * @param  color: LED_COLOR_RED / GREEN / BLUE / YELLOW / CYAN / MAGENTA / WHITE
 * @note   共阳接法用 LED_ON()=GPIO_ResetBits 点亮；共阴只需改头文件宏。
 */
void LED_SetColor(uint8_t color)
{
    if (color & LED_COLOR_RED)
        LED_ON(LED_R_GPIO_PORT, LED_R_GPIO_PIN);
    else
        LED_OFF(LED_R_GPIO_PORT, LED_R_GPIO_PIN);

    if (color & LED_COLOR_GREEN)
        LED_ON(LED_G_GPIO_PORT, LED_G_GPIO_PIN);
    else
        LED_OFF(LED_G_GPIO_PORT, LED_G_GPIO_PIN);

    if (color & LED_COLOR_BLUE)
        LED_ON(LED_B_GPIO_PORT, LED_B_GPIO_PIN);
    else
        LED_OFF(LED_B_GPIO_PORT, LED_B_GPIO_PIN);
}

void LED_Red_On(void)
{
    LED_SetColor(LED_COLOR_RED);
}

void LED_Green_On(void)
{
    LED_SetColor(LED_COLOR_GREEN);
}

void LED_Blue_On(void)
{
    LED_SetColor(LED_COLOR_BLUE);
}

void LED_All_Off(void)
{
    LED_SetColor(0);
}

/* ==================== 七色循环（软件时基，无定时器） ==================== */

/* 循环顺序：红 -> 绿 -> 蓝 -> 黄 -> 青 -> 紫(品红) -> 白 -> 回到红 */
static const uint8_t s_cycle_colors[] = {
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,
    LED_COLOR_CYAN,
    LED_COLOR_MAGENTA,
    LED_COLOR_WHITE
};
#define LED_CYCLE_COLOR_NUM  (sizeof(s_cycle_colors) / sizeof(s_cycle_colors[0]))

static uint8_t  s_cycle_on    = 0;    /* 循环运行标志 */
static uint8_t  s_color_index = 0;    /* 当前颜色序号 */
static uint32_t s_ms_count    = 0;    /* 软件毫秒计数：主循环每轮+1，满周期换色 */

void LED_Cycle_Start(void)
{
    s_cycle_on    = 1;
    s_color_index = 0;
    s_ms_count    = 0;
    LED_SetColor(s_cycle_colors[s_color_index]);   /* 立即显示红色 */
}

void LED_Cycle_Stop(void)
{
    s_cycle_on = 0;
    LED_All_Off();
}

uint8_t LED_Cycle_IsOn(void)
{
    return s_cycle_on;
}

/**
 * @brief  七色循环驱动（软件时基，不占用任何定时器）
 * @note   放到 while(1) 中每轮调用一次；主循环每轮用软件延时约 1ms，
 *         这里累加计数，满 500 次（约 500ms）切换到下一种颜色。
 *         主循环同时扫描按键、控制蜂鸣器，互不阻塞。
 */
void LED_Cycle_Process(void)
{
    if (!s_cycle_on) {
        return;
    }

    s_ms_count++;
    if (s_ms_count >= LED_CYCLE_PERIOD_MS) {
        s_ms_count = 0;
        s_color_index++;
        if (s_color_index >= LED_CYCLE_COLOR_NUM) {
            s_color_index = 0;                      /* 一轮结束，回到红 */
        }
        LED_SetColor(s_cycle_colors[s_color_index]);
    }
}
```

### 4. `User\bsp_key.h` — K1/K2 按键外部中断驱动头文件

```c
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者原理图第 2 页“按键”区块：
 *   KEY1 -> PA0，KEY2 -> PC13
 *   R4/R5 4.7K 下拉到 GND，按键另一端接 3V3，按下为高电平（高电平有效）。
 *
 * 本次改动：按键由原来的主循环轮询改为外部中断（EXTI）方式。
 *   KEY1 = PA0 -> EXTI0  -> EXTI0_IRQn
 *   KEY2 = PC13 -> EXTI13 -> EXTI15_10_IRQn
 *   上升沿触发（按下瞬间），中断里只置事件标志并加锁消抖，不做耗时操作。
 *
 * 注意：仍然不使用任何定时器 / 定时中断，消抖靠主循环软件计数完成，
 *       满足“不使用定时器”的实验约束。
 */
#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0
#define KEY1_PORT_SOURCE    GPIO_PortSourceGPIOA
#define KEY1_PIN_SOURCE     GPIO_PinSource0
#define KEY1_EXTI_LINE      EXTI_Line0
#define KEY1_IRQn           EXTI0_IRQn

#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13
#define KEY2_PORT_SOURCE    GPIO_PortSourceGPIOC
#define KEY2_PIN_SOURCE     GPIO_PinSource13
#define KEY2_EXTI_LINE      EXTI_Line13
#define KEY2_IRQn           EXTI15_10_IRQn

/* 消抖计数：主循环每轮减 1，配合 Delay_ms(1) 约为 20ms */
#define KEY_DEBOUNCE_LOOPS  20

void KEY_EXTI_Init(void);
uint8_t KEY1_PressEvent(void);   /* 返回 1 表示中断检测到一次新的按下 */
uint8_t KEY2_PressEvent(void);
void KEY_Debounce_Process(void); /* 放到 while(1) 中每轮调用一次 */

#endif /* __BSP_KEY_H */
```

### 5. `User\bsp_key.c` — K1/K2 按键外部中断驱动实现（EXTI0 / EXTI13）

```c
#include "bsp_key.h"

/*
 * 中断版按键驱动
 * ------------------------------------------------------------------
 * 按键动作不再靠主循环轮询，而是由 EXTI 外部中断即时捕获按下沿。
 * 中断服务函数只做两件事：置事件标志 + 加锁消抖，不做任何延时。
 * 主循环通过 KEYx_PressEvent() 取走事件，再执行 LED / 蜂鸣器动作。
 */
static volatile uint8_t s_key1Event = 0;
static volatile uint8_t s_key2Event = 0;
static volatile uint8_t s_key1Lock  = 0;   /* >0 表示处于消抖锁定，忽略新的按下沿 */
static volatile uint8_t s_key2Lock  = 0;

/**
 * @brief  配置单个按键的 GPIO + EXTI + NVIC
 */
static void KEY_InitOne(GPIO_TypeDef* port, uint16_t pin, uint32_t clk,
                        uint8_t portSource, uint8_t pinSource,
                        uint32_t extiLine, IRQn_Type irqn)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(clk | RCC_APB2Periph_AFIO, ENABLE);

    /* 外部已有 4.7K 下拉，内部也配下拉输入；按下接 3V3 读到高电平 */
    GPIO_InitStructure.GPIO_Pin   = pin;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(port, &GPIO_InitStructure);

    /* GPIO 引脚映射到对应 EXTI 线 */
    GPIO_EXTILineConfig(portSource, pinSource);

    EXTI_InitStructure.EXTI_Line    = extiLine;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;   /* 高电平有效，上升沿触发 */
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = irqn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void KEY_EXTI_Init(void)
{
    KEY_InitOne(KEY1_GPIO_PORT, KEY1_GPIO_PIN, KEY1_GPIO_CLK,
                KEY1_PORT_SOURCE, KEY1_PIN_SOURCE, KEY1_EXTI_LINE, KEY1_IRQn);

    KEY_InitOne(KEY2_GPIO_PORT, KEY2_GPIO_PIN, KEY2_GPIO_CLK,
                KEY2_PORT_SOURCE, KEY2_PIN_SOURCE, KEY2_EXTI_LINE, KEY2_IRQn);
}

/**
 * @brief  K1 中断服务程序：PA0 -> EXTI0
 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        if (s_key1Lock == 0)              /* 消抖锁定期间忽略抖动造成的重复沿 */
        {
            s_key1Event = 1;
            s_key1Lock  = KEY_DEBOUNCE_LOOPS;
        }
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/**
 * @brief  K2 中断服务程序：PC13 -> EXTI13，与 EXTI10~15 共用入口
 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        if (s_key2Lock == 0)
        {
            s_key2Event = 1;
            s_key2Lock  = KEY_DEBOUNCE_LOOPS;
        }
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}

uint8_t KEY1_PressEvent(void)
{
    uint8_t event = s_key1Event;
    if (event)
    {
        __disable_irq();
        s_key1Event = 0;
        __enable_irq();
    }
    return event;
}

uint8_t KEY2_PressEvent(void)
{
    uint8_t event = s_key2Event;
    if (event)
    {
        __disable_irq();
        s_key2Event = 0;
        __enable_irq();
    }
    return event;
}

/**
 * @brief  消抖锁定倒计时（主循环每轮调用一次，配合 1ms 软件延时约 20ms）
 */
void KEY_Debounce_Process(void)
{
    if (s_key1Lock)
    {
        s_key1Lock--;
    }
    if (s_key2Lock)
    {
        s_key2Lock--;
    }
}
```

### 6. `User\bsp_beep.h` — 蜂鸣器驱动头文件

```c
#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/* 野火指南者原理图：蜂鸣器网络 BEEP 接到 PA8 */
#define BEEP_GPIO_PORT   GPIOA
#define BEEP_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN    GPIO_Pin_8

/*
 * 指南者板载蜂鸣器经 NPN 三极管驱动：
 *   PA8 输出高电平 -> 三极管导通 -> 蜂鸣器响
 *   PA8 输出低电平 -> 三极管截止 -> 蜂鸣器不响
 * 若换成别的板子（PNP 低电平驱动），只需把下面两个宏对调即可。
 */
#define BEEP_ON()    GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()   GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Init(void);

#endif /* __BSP_BEEP_H */
```

### 7. `User\bsp_beep.c` — 蜂鸣器驱动实现

```c
#include "bsp_beep.h"

/**
 * @brief  蜂鸣器 GPIO 初始化
 * @note   PA8 通用推挽输出，50MHz；初始化后立即关闭蜂鸣器。
 */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_OFF();
}
```

### 8. `User\beep_pattern.h` — 蜂鸣器鸣叫模式头文件

```c
#ifndef __BEEP_PATTERN_H
#define __BEEP_PATTERN_H

#include <stdint.h>

/* “两短一长”状态机对外接口 */
void BeepPattern_Init(void);       /* 初始化蜂鸣器硬件，状态机处于停止态 */
void BeepPattern_Start(void);      /* 启动循环：短-短-长-静音-短-短-长... */
void BeepPattern_Stop(void);       /* 停止并立即关闭蜂鸣器 */
void BeepPattern_Process(void);    /* 非阻塞状态机，放到主循环里周期调用 */

#endif /* __BEEP_PATTERN_H */
```

### 9. `User\beep_pattern.c` — 蜂鸣器鸣叫模式实现

```c
#include "beep_pattern.h"
#include "bsp_beep.h"
#include "bsp_systick.h"

/* ==================== 时序参数（单位 ms，可自行调整） ==================== */
#define T_SHORT_ON     150    /* 短响时长 */
#define T_SHORT_OFF    150    /* 两次短响之间的间隔 */
#define T_LONG_ON      500    /* 长响时长 */
#define T_LONG_OFF     800    /* 一轮结束后的静音，之后重新开始 */

/* ==================== 状态定义 ==================== */
typedef enum {
    ST_IDLE = 0,       /* 停止：蜂鸣器关 */
    ST_SHORT1_ON,      /* 第 1 声短响 */
    ST_SHORT1_OFF,     /* 第 1 声后的静音 */
    ST_SHORT2_ON,      /* 第 2 声短响 */
    ST_SHORT2_OFF,     /* 第 2 声后的静音 */
    ST_LONG_ON,        /* 长响 */
    ST_LONG_OFF        /* 本轮结束后的静音，超时回到 ST_SHORT1_ON */
} BeepState;

static BeepState  s_state       = ST_IDLE;
static uint32_t   s_state_start = 0;   /* 进入当前状态的时刻（ms） */
static uint8_t    s_running     = 0;   /* 状态机运行标志 */

/* 切换状态并记录进入时刻 */
static void BeepPattern_Goto(BeepState next)
{
    s_state       = next;
    s_state_start = SysTick_GetTick();
}

/* 根据当前状态设置蜂鸣器输出 */
static void BeepPattern_Output(void)
{
    switch (s_state) {
        case ST_SHORT1_ON:
        case ST_SHORT2_ON:
        case ST_LONG_ON:
            BEEP_ON();
            break;

        case ST_IDLE:
        case ST_SHORT1_OFF:
        case ST_SHORT2_OFF:
        case ST_LONG_OFF:
        default:
            BEEP_OFF();
            break;
    }
}

/* 通用的“带时长跳转”：判断当前状态是否已持续 ms，是则跳到下一状态 */
static uint8_t BeepPattern_Timeout(uint32_t ms)
{
    return (uint8_t)((SysTick_GetTick() - s_state_start) >= ms);
}

void BeepPattern_Init(void)
{
    BEEP_Init();                 /* 引脚初始化并关闭蜂鸣器 */
    s_running = 0;
    BeepPattern_Goto(ST_IDLE);
    BeepPattern_Output();
}

void BeepPattern_Start(void)
{
    s_running = 1;
    BeepPattern_Goto(ST_SHORT1_ON);
    BeepPattern_Output();
}

void BeepPattern_Stop(void)
{
    s_running = 0;
    BeepPattern_Goto(ST_IDLE);
    BeepPattern_Output();
}

/**
 * @brief  状态机驱动函数（非阻塞）
 * @note   放到 while(1) 中反复调用；只比较滴答计时器的时间差，
 *         不使用 Delay_ms() 阻塞主循环，主循环可同时处理其他任务。
 */
void BeepPattern_Process(void)
{
    if (!s_running) {
        return;
    }

    switch (s_state) {
        case ST_SHORT1_ON:
            if (BeepPattern_Timeout(T_SHORT_ON)) {
                BeepPattern_Goto(ST_SHORT1_OFF);
                BeepPattern_Output();
            }
            break;

        case ST_SHORT1_OFF:
            if (BeepPattern_Timeout(T_SHORT_OFF)) {
                BeepPattern_Goto(ST_SHORT2_ON);
                BeepPattern_Output();
            }
            break;

        case ST_SHORT2_ON:
            if (BeepPattern_Timeout(T_SHORT_ON)) {
                BeepPattern_Goto(ST_SHORT2_OFF);
                BeepPattern_Output();
            }
            break;

        case ST_SHORT2_OFF:
            if (BeepPattern_Timeout(T_SHORT_OFF)) {
                BeepPattern_Goto(ST_LONG_ON);
                BeepPattern_Output();
            }
            break;

        case ST_LONG_ON:
            if (BeepPattern_Timeout(T_LONG_ON)) {
                BeepPattern_Goto(ST_LONG_OFF);
                BeepPattern_Output();
            }
            break;

        case ST_LONG_OFF:
            if (BeepPattern_Timeout(T_LONG_OFF)) {
                BeepPattern_Goto(ST_SHORT1_ON);   /* 循环下一轮 */
                BeepPattern_Output();
            }
            break;

        case ST_IDLE:
        default:
            break;
    }
}
```

### 10. `User\bsp_delay.h` — 延时驱动头文件

```c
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
```

### 11. `User\bsp_delay.c` — 延时驱动实现（毫秒级）

```c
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
```

### 12. `User\bsp_systick.h` — SysTick 系统节拍头文件

```c
#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

/* 滴答定时器初始化：1ms 一次中断，作为系统时基 */
void SysTick_Init(void);

/* 返回从开机至今的毫秒数（32 位溢出回绕不影响“差值”比较） */
uint32_t SysTick_GetTick(void);

/* 阻塞式毫秒延时（基于滴答计时器，不占用普通定时器） */
void Delay_ms(uint32_t ms);

#endif /* __BSP_SYSTICK_H */
```

### 13. `User\bsp_systick.c` — SysTick 系统节拍实现

```c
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
 * @note   标准库模板中 stm32f10x_it.c 里若已有一个空的 SysTick_Handler，
 *         请把它删除或注释掉，否则会出现重复定义。
 */
void SysTick_Handler(void)
{
    s_tick_ms++;
}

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
```

### 14. `User\bsp_usart.h` — USART1 串口驱动头文件（115200 8N1）

```c
#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口驱动（用于把温湿度打印到串口调试助手）
 * ------------------------------------------------------------------
 * TX = PA9，RX = PA10；默认 115200bps、8 数据位、1 停止位、无校验
 * 与你截图里串口助手的设置一致（COM4 / 115200 / None / 8 / 1）。
 */
#define DEBUG_USART          USART1
#define DEBUG_USART_CLK      RCC_APB2Periph_USART1
#define DEBUG_USART_TX_PORT  GPIOA
#define DEBUG_USART_TX_CLK   RCC_APB2Periph_GPIOA
#define DEBUG_USART_TX_PIN   GPIO_Pin_9
#define DEBUG_USART_RX_PORT  GPIOA
#define DEBUG_USART_RX_PIN   GPIO_Pin_10

#define USART_BAUDRATE       115200

void USART1_Init(void);
void USART1_SendByte(uint8_t byte);
void USART1_SendString(const char *str);

#endif /* __BSP_USART_H */
```

### 15. `User\bsp_usart.c` — USART1 串口驱动实现（打印温湿度）

```c
#include "bsp_usart.h"

/**
 * @brief  USART1 初始化：115200 8N1，PA9(TX)/PA10(RX)
 */
void USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    /* 开启 USART1、GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(DEBUG_USART_CLK | DEBUG_USART_TX_CLK, ENABLE);

    /* TX(PA9)：复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_TX_PORT, &GPIO_InitStructure);

    /* RX(PA10)：浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_RX_PORT, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(DEBUG_USART, &USART_InitStructure);

    USART_Cmd(DEBUG_USART, ENABLE);
}

/** @brief 发送单字节（等待发送完成） */
void USART1_SendByte(uint8_t byte)
{
    while (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_TXE) == RESET) {
        /* 等待发送数据寄存器空 */
    }
    USART_SendData(DEBUG_USART, byte);
}

/** @brief 发送字符串（以 '\0' 结束） */
void USART1_SendString(const char *str)
{
    while (*str) {
        USART1_SendByte((uint8_t)*str++);
    }
}
```

### 16. `User\bsp_dht11.h` — DHT11 温湿度传感器驱动头文件（DATA 引脚宏）

```c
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
```

### 17. `User\bsp_dht11.c` — DHT11 温湿度传感器单总线驱动实现

```c
#include "bsp_dht11.h"
#include "bsp_delay.h"

/*
 * DHT11 单总线时序（纯软件延时，72MHz 下粗略校准）
 * ------------------------------------------------------------------
 * 主机拉低 >=18ms 发开始信号 -> 拉高 20~40us -> 切换到输入等待响应
 * DHT11 响应：80us 低 + 80us 高，随后逐位输出 40bit（高位在前）
 *   0 = 50us 低 + 26~28us 高；1 = 50us 低 + 70us 高
 * 40bit = 湿度整数 + 湿度小数 + 温度整数 + 温度小数 + 校验和
 */

/* 微秒级软件延时：内层循环数按 72MHz 粗略标定，1us 约 9 次空循环 */
static void DHT11_Delay_us(uint16_t us)
{
    volatile uint8_t i;
    while (us--) {
        i = 9;
        while (i--) {
            /* 空循环 */
        }
    }
}

/* DATA 线切换为输出（推挽） */
static void DHT11_IO_Out(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/* DATA 线切换为输入（上拉） */
static void DHT11_IO_In(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

#define DHT11_DATA_HIGH()   GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_OUT_LOW()     GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_OUT_HIGH()    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

uint8_t DHT11_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    /* 先配置为输出并置高（空闲态） */
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
    DHT11_OUT_HIGH();

    return 0;
}

/* 等待 DATA 线变为指定电平，带超时保护，返回 0=成功 1=超时 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint16_t timeoutUs)
{
    while (DHT11_DATA_HIGH() != level) {
        if (timeoutUs-- == 0) {
            return 1;
        }
        DHT11_Delay_us(1);
    }
    return 0;
}

/* 读取一个字节（高位在前） */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i;
    uint8_t dat = 0;

    for (i = 0; i < 8; i++) {
        /* 每 bit 以 50us 低电平开始 */
        DHT11_WaitLevel(0, 100);
        /* 延时 40us 后采样：仍为高=1，已变低=0 */
        DHT11_Delay_us(40);
        dat <<= 1;
        if (DHT11_DATA_HIGH()) {
            dat |= 0x01;
        }
    }
    return dat;
}

/**
 * @brief 读取一次温湿度
 * @param temperature: 输出温度整数值（摄氏度）
 * @param humidity   : 输出湿度整数值（百分比）
 * @retval 0=成功，1=失败
 */
uint8_t DHT11_Read(uint8_t *temperature, uint8_t *humidity)
{
    uint8_t buf[5];
    uint8_t i;
    uint8_t sum;

    /* 1) 主机发起开始信号：拉低 18ms，再拉高 20~40us */
    DHT11_IO_Out();
    DHT11_OUT_LOW();
    Delay_ms(18);
    DHT11_OUT_HIGH();
    DHT11_Delay_us(30);

    /* 2) 切换到输入，等待 DHT11 响应（80us 低 + 80us 高） */
    DHT11_IO_In();
    if (DHT11_WaitLevel(0, 100) != 0) {
        return 1;              /* 未等到响应低电平 */
    }
    if (DHT11_WaitLevel(1, 100) != 0) {
        return 1;              /* 未等到响应高电平 */
    }

    /* 3) 读取 40bit（5 字节） */
    for (i = 0; i < 5; i++) {
        buf[i] = DHT11_ReadByte();
    }

    /* 4) 校验和：前 4 字节之和应等于第 5 字节 */
    sum = buf[0] + buf[1] + buf[2] + buf[3];
    if (sum != buf[4]) {
        return 1;
    }

    *humidity    = buf[0];     /* 湿度整数（小数 buf[1] 忽略） */
    *temperature = buf[2];     /* 温度整数（小数 buf[3] 忽略） */
    return 0;
}
```

### 18. `User\stm32f10x_it.c` — 中断服务函数：EXTI0 / EXTI15_10 按键中断入口

```c
/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTI
  
  AL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"

extern void TimingDelay_Decrement(void);

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
/* SysTick_Handler in bsp_systick.c */
/*
void SysTick_Handler(void)
{

}
*/


/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */ 


/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
```

---

> 说明：STM32 标准外设库（FWlib / CMSIS）文件未在本文件中列出，完整工程请以仓库目录为准。
