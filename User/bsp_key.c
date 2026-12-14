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
