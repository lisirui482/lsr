#include "bsp_dht11.h"
#include "bsp_delay.h"

/*
 * DHT11 单总线时序（纯软件延时，72MHz 下粗略校准）
 * ------------------------------------------------------------------
 * 主机拉低 >=18ms 发开始信号 -> 拉高 20~40us -> 切换到输入等待响应
 * DHT11 响应：80us 低 + 80us 高，随后逐位输出 40bit（高位在前）
 *   0 = 50us 低 + 26~28us 高；1 = 50us 低 + 70us 高
 * 40bit = 湿度整数 + 湿度小数 + 温度整数 + 温度小数 + 校验和
 */

/* 微秒级软件延时：内层循环数按 72MHz 粗略标定，1us 约 9 次空循环 */
static void DHT11_Delay_us(uint16_t us)
{
    volatile uint8_t i;
    while (us--) {
        i = 9;
        while (i--) {
            /* 空循环 */
        }
    }
}

/* DATA 线切换为输出（推挽） */
static void DHT11_IO_Out(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/* DATA 线切换为输入（上拉） */
static void DHT11_IO_In(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

#define DHT11_DATA_HIGH()   GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_OUT_LOW()     GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_OUT_HIGH()    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

uint8_t DHT11_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    /* 先配置为输出并置高（空闲态） */
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
    DHT11_OUT_HIGH();

    return 0;
}

/* 等待 DATA 线变为指定电平，带超时保护，返回 0=成功 1=超时 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint16_t timeoutUs)
{
    while (DHT11_DATA_HIGH() != level) {
        if (timeoutUs-- == 0) {
            return 1;
        }
        DHT11_Delay_us(1);
    }
    return 0;
}

/* 读取一个字节（高位在前） */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i;
    uint8_t dat = 0;

    for (i = 0; i < 8; i++) {
        /* 每 bit 以 50us 低电平开始 */
        DHT11_WaitLevel(0, 100);
        /* 延时 40us 后采样：仍为高=1，已变低=0 */
        DHT11_Delay_us(40);
        dat <<= 1;
        if (DHT11_DATA_HIGH()) {
            dat |= 0x01;
        }
    }
    return dat;
}

/**
 * @brief 读取一次温湿度
 * @param temperature: 输出温度整数值（摄氏度）
 * @param humidity   : 输出湿度整数值（百分比）
 * @retval 0=成功，1=失败
 */
uint8_t DHT11_Read(uint8_t *temperature, uint8_t *humidity)
{
    uint8_t buf[5];
    uint8_t i;
    uint8_t sum;

    /* 1) 主机发起开始信号：拉低 18ms，再拉高 20~40us */
    DHT11_IO_Out();
    DHT11_OUT_LOW();
    Delay_ms(18);
    DHT11_OUT_HIGH();
    DHT11_Delay_us(30);

    /* 2) 切换到输入，等待 DHT11 响应（80us 低 + 80us 高） */
    DHT11_IO_In();
    if (DHT11_WaitLevel(0, 100) != 0) {
        return 1;              /* 未等到响应低电平 */
    }
    if (DHT11_WaitLevel(1, 100) != 0) {
        return 1;              /* 未等到响应高电平 */
    }

    /* 3) 读取 40bit（5 字节） */
    for (i = 0; i < 5; i++) {
        buf[i] = DHT11_ReadByte();
    }

    /* 4) 校验和：前 4 字节之和应等于第 5 字节 */
    sum = buf[0] + buf[1] + buf[2] + buf[3];
    if (sum != buf[4]) {
        return 1;
    }

    *humidity    = buf[0];     /* 湿度整数（小数 buf[1] 忽略） */
    *temperature = buf[2];     /* 温度整数（小数 buf[3] 忽略） */
    return 0;
}
