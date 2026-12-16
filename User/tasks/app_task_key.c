#include "app_tasks.h"
#include "bsp_key.h"

/**
 * @brief  按键任务：周期扫描 K1/K2 事件，通过队列下发控制命令
 * @note   按键底层仍是 EXTI 外部中断置事件标志；本任务以 5ms 为周期取事件，
 *         取到后向对应模块队列发命令，并驱动消抖锁定倒计时。
 *         所有耗时判断都放在任务里，中断服务函数保持极短。
 */
void vTaskKey(void *pvParameters)
{
    uint8_t cmd = KEY_CMD_TOGGLE;

    (void)pvParameters;
    KEY_EXTI_Init();

    for (;;) {
        /* ---- K1：切换七色灯 ---- */
        if (KEY1_PressEvent()) {
            /* 队列满时丢弃本次按键，绝不阻塞任务 */
            (void)xQueueSend(g_xQueueLedCmd, &cmd, 0);
        }

        /* ---- K2：切换蜂鸣器 ---- */
        if (KEY2_PressEvent()) {
            (void)xQueueSend(g_xQueueBeepCmd, &cmd, 0);
        }

        /* 消抖锁定倒计时 */
        KEY_Debounce_Process();

        /* 周期让出 CPU，5ms 扫描一次 */
        vTaskDelay(pdMS_TO_TICKS(TASK_PERIOD_KEY_MS));
    }
}
