#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*
 * FreeRTOS 配置文件 —— 针对野火指南者 STM32F103VET6 (Cortex-M3, HD, 72MHz)
 * FreeRTOS Kernel V10.5.1
 *
 * 放入工程时：把 FreeRTOS/ 及本文件所在目录加入头文件搜索路径，
 * 并确保编译器定义了 STM32F10X_HD 与 USE_STDPERIPH_DRIVER。
 */

/* 让内核包含 STM32 标准外设头文件，以便使用 SystemCoreClock */
#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
    #include <stdint.h>
    extern uint32_t SystemCoreClock;
#endif

/* --------------------------- 基础调度配置 --------------------------- */
#define configUSE_PREEMPTION                    1   /* 抢占式调度 */
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )   /* 72000000 */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 ) /* 1ms 节拍 */
#define configMAX_PRIORITIES                    ( 7 )   /* 可用优先级 0~6 */
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128 )  /* 单位:word */
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 12 * 1024 ) ) /* 12KB 堆,适配 64KB RAM */
#define configMAX_TASK_NAME_LEN                 ( 20 )
#define configUSE_TRACE_FACILITY                0
#define configUSE_16_BIT_TICKS                  0   /* 32 位 TickType_t */
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_MUTEXES                       1
#define configCHECK_FOR_STACK_OVERFLOW          0
#define configUSE_RECURSIVE_MUTEXES             1
#define configQUEUE_REGISTRY_SIZE               0
#define configUSE_APPLICATION_TASK_TAG          0
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_ALTERNATIVE_API               0
#define configUSE_QUEUE_SETS                    0
#define configUSE_TIME_SLICING                  1
#define configUSE_NEWLIB_REENTRANT              0
#define configUSE_TASK_NOTIFICATIONS            1

/* 软件定时器（本工程未使用，保持可编译） */
#define configUSE_TIMERS                        0
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE )

/* 协程（已废弃，保持默认关闭） */
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         ( 2 )

/* ---------------------- Cortex-M3 中断优先级配置 -------------------- */
/* STM32F103 使用 4 位抢占优先级（NVIC 优先级分组默认 bits=4） */
#define configPRIO_BITS                         4

/* 内核中断（SysTick / PendSV）优先级：最低 (15) */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY  0x0f
/* 可安全调用 FreeRTOS API 的最高中断优先级：5（数值越小优先级越高） */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5

#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* ---------------------- 中断服务函数改名映射 ------------------------ */
/*
 * 让 FreeRTOS 接管这三个异常处理，与启动文件向量表名字对接。
 * 这样 stm32f10x_it.c 中不能再定义同名函数（本工程已注释掉）。
 */
#define vPortSVCHandler        SVC_Handler
#define xPortPendSVHandler     PendSV_Handler
#define xPortSysTickHandler    SysTick_Handler

/* --------------------------- 可选 API 开关 --------------------------- */
#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_xTaskResumeFromISR          1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetIdleTaskHandle      0
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTimerPendFunctionCall      0
#define INCLUDE_xTaskAbortDelay             0
#define INCLUDE_xTaskGetHandle              0
#define INCLUDE_xQueueGetMutexHolder        1

/* 断言：开发阶段捕获非法参数 */
#define configASSERT( x )   if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif /* FREERTOS_CONFIG_H */
