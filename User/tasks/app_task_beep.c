#include "app_tasks.h"
#include "bsp_beep.h"

/**
 * @brief  蜂鸣器任务：接收 K2 命令，翻转蜂鸣器开/关
 * @note   平时阻塞在命令队列上，不轮询、不空转；硬件仅在命令到达时动作。
 */
void vTaskBeep(void *pvParameters)
{
    uint8_t cmd;
    uint8_t beepOn = 0;    /* 0=关，1=响 */

    (void)pvParameters;
    BEEP_Init();
    BEEP_OFF();

    for (;;) {
        /* 阻塞等待 K2 下发的命令 */
        if (xQueueReceive(g_xQueueBeepCmd, &cmd, portMAX_DELAY) == pdTRUE) {
            if (cmd == KEY_CMD_TOGGLE) {
                beepOn = (uint8_t)!beepOn;
                if (beepOn) {
                    BEEP_ON();
                } else {
                    BEEP_OFF();
                }
            }
        }
    }
}
