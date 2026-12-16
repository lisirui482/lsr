# Demo_Code 工程 —— FreeRTOS 多任务改造说明

## 一、改了什么

把原来 `main.c` 里"一个 while(1) 轮询所有模块"的裸机程序，改造成 **FreeRTOS 统一创建和调度的 5 个独立任务**。

> 说明：工程里实际存在的 5 个功能模块是 **LED / 蜂鸣器 / 按键 / 串口 / DHT11 温湿度**，并没有 OLED 驱动，因此第 5 个任务按 DHT11 实现。

| 任务 | 文件 | 优先级 | 职责 |
| --- | --- | --- | --- |
| LED | `User/tasks/app_task_led.c` | 2 | 七色灯循环，500ms 换色，接收 K1 命令启停 |
| BEEP | `User/tasks/app_task_beep.c` | 2 | 蜂鸣器开关，接收 K2 命令翻转 |
| KEY | `User/tasks/app_task_key.c` | 3 | 5ms 扫描按键事件，下发控制命令 |
| USART | `User/tasks/app_task_usart.c` | 2 | 独占串口，打印温湿度与启动信息 |
| DHT11 | `User/tasks/app_task_dht11.c` | 2 | 每 2 秒采集温湿度，发给串口任务 |

`main.c` 现在只做两件事：`AppTasks_Init()`（建队列 + 建任务）、`vTaskStartScheduler()`（启动调度器），**不再有任何业务轮询**。空闲时 CPU 自动进入 Idle 任务。

## 二、任务间通信（FreeRTOS 队列）

```
按键任务 ──g_xQueueLedCmd──> LED 任务     (K1: 切换七色灯启停)
按键任务 ──g_xQueueBeepCmd─> 蜂鸣器任务   (K2: 切换蜂鸣器)
DHT11任务 ─g_xQueueDhtData─> 串口任务     (温湿度数据)
```

- 串口只允许"串口任务"一个写者，杜绝多任务同时打印导致串口串码。
- 队列满时发送方用 0 超时丢弃本次数据，保证采集/扫描周期稳定、任务不阻塞。

## 三、引入的 FreeRTOS 内核

- 版本：**FreeRTOS Kernel V10.5.1**（官方稳定版）
- 源码目录：`FreeRTOS/`，其中移植层为 `portable/RVDS/ARM_CM3`（Keil ARMCC / MDK 对应）
- 内存管理：`heap_4.c`（支持碎片整理）
- 配置文件：`FreeRTOS/FreeRTOSConfig.h`
  - CPU 72MHz、tick 1000Hz、32 位 tick、优先级 7 级、堆 12KB（适配 64KB RAM）

## 四、工程配置改动（iSO-STM32.uvprojx）

1. C/C++ 头文件路径新增：
   - `..\..\User\tasks`
   - `..\..\FreeRTOS`
   - `..\..\FreeRTOS\include`
   - `..\..\FreeRTOS\portable\RVDS\ARM_CM3`
2. 新增两个文件组：
   - `APP_TASKS`：6 个任务源文件
   - `FREERTOS`：tasks.c / queue.c / list.c / timers.c / port.c / heap_4.c

## 五、中断向量冲突处理（重要）

FreeRTOS 接管 `SysTick / PendSV / SVC` 三个异常。已在 `FreeRTOSConfig.h` 中做宏映射，并把冲突的空 handler 注释掉：

- `User/stm32f10x_it.c`：`SVC_Handler`、`PendSV_Handler` 已注释
- `User/bsp_systick.c`：`SysTick_Handler` 已注释（该文件未加入工程，仅为防隐患）

> 编译时若出现 `xxx_Handler 重复定义`，检查是否把上述文件/备份文件（如 `stm32f10x_it_1.c`、`main_1.c`）误加入工程。

## 六、编译与验证

1. 用 Keil MDK (uVision5) 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`。
2. 直接 Rebuild。工程已开启生成 HEX。
3. 烧录后：K1 切换七色灯、K2 切换蜂鸣器；串口以 115200-8-N-1 每 2 秒输出温湿度。
4. 备份文件：`User/main.c.before_freertos` 是改造前的裸机主程序，可对照。

> 注意：本机没有 ARM 工具链，无法在此环境实际编译；工程 XML、文件引用、头文件依赖、C90 兼容性、配置宏和中断符号均已通过静态检查。请在 Keil 中完成最终编译验证。
