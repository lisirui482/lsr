#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app_tasks.h"

/*
 * FreeRTOS 版本主程序
 * ------------------------------------------------------------------
 * 五个功能模块各自封装为独立任务，由 FreeRTOS 统一创建和调度：
 *   LED     任务 —— 七色灯循环（K1 通过命令队列控制启停）
 *   BEEP    任务 —— 蜂鸣器开关（K2 通过命令队列控制）
 *   KEY     任务 —— 扫描按键事件并下发控制命令
 *   USART   任务 —— 独占串口，打印温湿度
 *   DHT11   任务 —— 周期采集温湿度并通过队列发给串口任务
 *
 * main 不再写任何 while(1) 轮询：完成初始化后启动调度器，
 * 之后 CPU 交由 FreeRTOS 在各任务间调度；空闲时自动进入 Idle 任务。
 */
int main(void)
{
    /* 创建通信队列 + 创建全部 5 个任务 */
    AppTasks_Init();

    /* 启动 FreeRTOS 调度器：此后本函数不会再返回 */
    vTaskStartScheduler();

    /* 若调度器启动失败（通常是堆内存不足），会落到此处 */
    for (;;) {
    }
}
