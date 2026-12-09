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
