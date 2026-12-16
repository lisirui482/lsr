#include "app_tasks.h"
#include "bsp_led.h"
#include "bsp_beep.h"

/* 全局队列句柄 */
QueueHandle_t g_xQueueLedCmd  = NULL;
QueueHandle_t g_xQueueBeepCmd = NULL;
QueueHandle_t g_xQueueDhtData = NULL;

/**
 * @brief  统一创建通信队列与全部 5 个应用任务
 * @note   main 中只调用本函数 + vTaskStartScheduler()，不再有任何轮询逻辑。
 */
void AppTasks_Init(void)
{
    BaseType_t xRet;

    /* ---------- 1. 创建队列 ---------- */
    g_xQueueLedCmd  = xQueueCreate(QUEUE_LEN_KEY_CMD,  sizeof(uint8_t));
    g_xQueueBeepCmd = xQueueCreate(QUEUE_LEN_KEY_CMD,  sizeof(uint8_t));
    g_xQueueDhtData = xQueueCreate(QUEUE_LEN_DHT_DATA, sizeof(DhtData_t));

    configASSERT(g_xQueueLedCmd);
    configASSERT(g_xQueueBeepCmd);
    configASSERT(g_xQueueDhtData);

    /* ---------- 2. 上电初始状态：LED 灭、蜂鸣器关 ---------- */
    LED_All_Off();
    BEEP_OFF();

    /* ---------- 3. 创建任务 ----------
     * 先建工作时延较大的模块任务，最后建按键任务（优先级最高，负责下发命令）。
     */
    xRet = xTaskCreate(vTaskLED,   "LED",   TASK_STACK_LED,   NULL, TASK_PRIO_LED,   NULL);
    configASSERT(xRet == pdPASS);

    xRet = xTaskCreate(vTaskBeep,  "BEEP",  TASK_STACK_BEEP,  NULL, TASK_PRIO_BEEP,  NULL);
    configASSERT(xRet == pdPASS);

    xRet = xTaskCreate(vTaskUSART, "USART", TASK_STACK_USART, NULL, TASK_PRIO_USART, NULL);
    configASSERT(xRet == pdPASS);

    xRet = xTaskCreate(vTaskDHT11, "DHT11", TASK_STACK_DHT11, NULL, TASK_PRIO_DHT11, NULL);
    configASSERT(xRet == pdPASS);

    xRet = xTaskCreate(vTaskKey,   "KEY",   TASK_STACK_KEY,   NULL, TASK_PRIO_KEY,   NULL);
    configASSERT(xRet == pdPASS);
}
