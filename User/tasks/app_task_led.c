#include "app_tasks.h"
#include "bsp_led.h"

/* 七色循环顺序：红 -> 绿 -> 蓝 -> 黄 -> 青 -> 品红 -> 白 */
static const uint8_t s_cycle_colors[] = {
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,
    LED_COLOR_CYAN,
    LED_COLOR_MAGENTA,
    LED_COLOR_WHITE
};
#define CYCLE_COLOR_NUM  (sizeof(s_cycle_colors) / sizeof(s_cycle_colors[0]))

/**
 * @brief  LED 任务：七色灯循环显示，接收按键命令启停
 * @note   阻塞等待命令队列 + vTaskDelay 换色，全程不占用 CPU 空转。
 */
void vTaskLED(void *pvParameters)
{
    uint8_t cmd;
    uint8_t running  = 0;    /* 0=灭，1=七色循环 */
    uint8_t colorIdx = 0;

    (void)pvParameters;
    LED_Init();
    LED_All_Off();

    for (;;) {
        if (running == 0) {
            /* 停止态：阻塞等待 K1 命令，不消耗 CPU */
            if (xQueueReceive(g_xQueueLedCmd, &cmd, portMAX_DELAY) == pdTRUE) {
                if (cmd == KEY_CMD_TOGGLE) {
                    running  = 1;
                    colorIdx = 0;
                    LED_SetColor(s_cycle_colors[colorIdx]);   /* 立即显示红色 */
                }
            }
        } else {
            /* 运行态：每 500ms 换一色；期间用短超时兼顾接收“停止”命令 */
            if (xQueueReceive(g_xQueueLedCmd, &cmd,
                              pdMS_TO_TICKS(TASK_CYCLE_LED_MS)) == pdTRUE) {
                if (cmd == KEY_CMD_TOGGLE) {
                    running = 0;
                    LED_All_Off();
                    continue;
                }
            }
            /* 超时说明本周期无停止命令，切换到下一色 */
            colorIdx = (uint8_t)((colorIdx + 1) % CYCLE_COLOR_NUM);
            LED_SetColor(s_cycle_colors[colorIdx]);
        }
    }
}
