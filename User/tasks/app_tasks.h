#ifndef __APP_TASKS_H
#define __APP_TASKS_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*
 * 应用任务公共头文件
 * ------------------------------------------------------------------
 * 本工程把原来的裸机轮询 main 拆成 5 个独立 FreeRTOS 任务：
 *   LED 任务      —— 七色循环
 *   蜂鸣器任务    —— 鸣叫状态机 / 开关
 *   按键任务      —— 读取 K1/K2 事件，通过队列下发控制命令
 *   串口任务      —— 独占 USART1，打印温湿度与运行信息
 *   DHT11 任务    —— 周期采集温湿度，通过队列发给串口任务
 *
 * 任务之间通过 FreeRTOS 队列传递数据，避免全局变量竞争；
 * 串口只允许“串口任务”一个写者，杜绝多任务同时打印导致串码。
 */

/* ---------- 任务栈深度（单位：字，Cortex-M3 栈以 4 字节为 1 字） ---------- */
#define TASK_STACK_LED      128
#define TASK_STACK_BEEP     128
#define TASK_STACK_KEY      128
#define TASK_STACK_USART    192
#define TASK_STACK_DHT11    192

/* ---------- 任务优先级（数值越大优先级越高，范围 0 ~ configMAX_PRIORITIES-1） */
#define TASK_PRIO_LED       2
#define TASK_PRIO_BEEP      2
#define TASK_PRIO_KEY       3
#define TASK_PRIO_USART     2
#define TASK_PRIO_DHT11     2

/* ---------- 周期参数 ---------- */
#define TASK_PERIOD_KEY_MS      5      /* 按键扫描周期 */
#define TASK_PERIOD_DHT11_MS    2000   /* 温湿度采集周期 */
#define TASK_CYCLE_LED_MS       500    /* 七色灯每色点亮时长 */

/* ---------- 队列长度 ---------- */
#define QUEUE_LEN_KEY_CMD       4
#define QUEUE_LEN_DHT_DATA      4

/* ---------- 按键控制命令（uint8_t 消息） ---------- */
#define KEY_CMD_TOGGLE          0x01   /* 收到即翻转对应模块状态 */

/* ---------- 温湿度数据消息 ---------- */
typedef struct {
    uint8_t temperature;   /* 温度整数值，摄氏度 */
    uint8_t humidity;      /* 湿度整数值，百分比 */
} DhtData_t;

/* ---------- 全局队列句柄（在 app_tasks.c 中创建） ---------- */
extern QueueHandle_t g_xQueueLedCmd;    /* 按键任务 -> LED 任务 */
extern QueueHandle_t g_xQueueBeepCmd;   /* 按键任务 -> 蜂鸣器任务 */
extern QueueHandle_t g_xQueueDhtData;   /* DHT11 任务 -> 串口任务 */

/* ---------- 任务创建函数 ---------- */
void AppTasks_Init(void);   /* 创建队列 + 创建全部任务 */

/* ---------- 各任务入口函数 ---------- */
void vTaskLED(void *pvParameters);
void vTaskBeep(void *pvParameters);
void vTaskKey(void *pvParameters);
void vTaskUSART(void *pvParameters);
void vTaskDHT11(void *pvParameters);

#endif /* __APP_TASKS_H */
