#include "bsp_key.h"
#include "bsp_delay.h"

/*
 * 每个按键记录上一次扫描到的“稳定状态”（1=按下，0=未按下，已按有效电平归一化），
 * 用于识别按下沿。初值置为“未按下”，避免上电时误触发一次。
 */
static uint8_t s_key1_last = 0;
static uint8_t s_key2_last = 0;

/**
 * @brief  按键 GPIO 初始化
 * @note   KEY1=PA0、KEY2=PC13；原理图上 4.7K 下拉到 GND、按键另一端接 3V3，
 *         所以内部配成下拉输入（IPD），按键按下时读到高电平。
 */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOA、GPIOC 时钟 */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;   /* 下拉输入（外部已有4.7K下拉，按下接3V3为高） */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

    s_key1_last = 0;   /* 归一化状态：0 = 未按下 */
    s_key2_last = 0;
}

/**
 * @brief  单个按键的按下沿检测（轮询 + 软件消抖）
 * @param  port/pin : 按键所在 GPIO
 * @param  last     : 该按键上一次的稳定状态（静态变量地址）
 * @retval 1 = 本次检测到一次新的按下沿；0 = 无事件
 * @note   只在“未按下 -> 按下”的跳变沿返回 1，按住不放不会连跳；
 *         消抖用 bsp_delay 的纯软件延时 Delay_ms，不使用任何定时器/定时器中断。
 */
static uint8_t KEY_PressEvent(GPIO_TypeDef* port, uint16_t pin, uint8_t *last)
{
    uint8_t now = (GPIO_ReadInputDataBit(port, pin) == KEY_PRESSED) ? 1 : 0;
    uint8_t event = 0;

    /* 只关心“未按下(0) -> 按下(1)”的按下沿 */
    if ((*last == 0) && (now == 1)) {
        Delay_ms(KEY_DEBOUNCE_MS);          /* 短延时消抖 */
        if (GPIO_ReadInputDataBit(port, pin) == KEY_PRESSED) {
            event = 1;                      /* 确认确实按下，产生一次事件 */
        }
    }

    *last = now;                            /* 记录本次状态，供下次比较 */
    return event;
}

uint8_t KEY1_PressEvent(void)
{
    return KEY_PressEvent(KEY1_GPIO_PORT, KEY1_GPIO_PIN, &s_key1_last);
}

uint8_t KEY2_PressEvent(void)
{
    return KEY_PressEvent(KEY2_GPIO_PORT, KEY2_GPIO_PIN, &s_key2_last);
}
