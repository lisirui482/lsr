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
