#include "app_tasks.h"
#include "bsp_dht11.h"

/**
 * @brief  DHT11 任务：每 2 秒采集一次温湿度，成功后发给串口任务
 * @note   DHT11 单总线时序依赖纯软件延时（bsp_delay.c），采集过程约几十毫秒，
 *         是唯一不可被调度打断的临界段；采集完成后立即通过队列交给串口任务，
 *         本任务随即 vTaskDelay 释放 CPU。
 */
void vTaskDHT11(void *pvParameters)
{
    uint8_t ret;
    uint8_t temperature = 0;
    uint8_t humidity = 0;
    DhtData_t data;

    (void)pvParameters;
    DHT11_Init();

    /* 上电后先让其它任务完成初始化，再开始第一帧采集 */
    vTaskDelay(pdMS_TO_TICKS(TASK_PERIOD_DHT11_MS));

    for (;;) {
        ret = DHT11_Read(&temperature, &humidity);
        if (ret == 0) {
            data.temperature = temperature;
            data.humidity    = humidity;
            /* 队列满则丢弃本次采样，保证采集周期稳定 */
            (void)xQueueSend(g_xQueueDhtData, &data, 0);
        }
        /* 周期延时，让出 CPU */
        vTaskDelay(pdMS_TO_TICKS(TASK_PERIOD_DHT11_MS));
    }
}
