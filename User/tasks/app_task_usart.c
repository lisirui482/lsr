#include "app_tasks.h"
#include "bsp_usart.h"

/* 把 0~255 整数转成十进制字符串（不依赖 printf），返回长度 */
static uint8_t NumToStr(uint8_t num, char *buf)
{
    char tmp[4];
    uint8_t i = 0;
    uint8_t len = 0;

    if (num == 0) {
        buf[0] = '0';
        return 1;
    }
    while (num > 0) {
        tmp[i++] = (char)('0' + (num % 10));
        num /= 10;
    }
    while (i > 0) {
        buf[len++] = tmp[--i];
    }
    return len;
}

/* 拼接并发送一行：Temperature: XX C   Humidity: YY % */
static void PrintEnv(uint8_t temperature, uint8_t humidity)
{
    char line[64];
    uint8_t n = 0;
    const char *s;

    s = "Temperature: ";
    while (*s) { line[n++] = *s++; }
    n += NumToStr(temperature, &line[n]);

    s = " C   Humidity: ";
    while (*s) { line[n++] = *s++; }
    n += NumToStr(humidity, &line[n]);

    s = " %\r\n";
    while (*s) { line[n++] = *s++; }
    line[n] = '\0';

    USART1_SendString(line);
}

/**
 * @brief  串口任务：独占 USART1 输出，避免多任务同时写造成串码
 * @note   上电打印一次横幅，之后阻塞等待 DHT11 任务发来的数据队列。
 */
void vTaskUSART(void *pvParameters)
{
    DhtData_t data;

    (void)pvParameters;
    USART1_Init();
    USART1_SendString("\r\n=== FreeRTOS DHT11 Monitor (DATA=PB12) ===\r\n");
    USART1_SendString("Tasks: LED / BEEP / KEY / USART / DHT11\r\n");
    USART1_SendString("K1=toggle LED, K2=toggle BEEP\r\n");

    for (;;) {
        if (xQueueReceive(g_xQueueDhtData, &data, portMAX_DELAY) == pdTRUE) {
            PrintEnv(data.temperature, data.humidity);
        }
    }
}
