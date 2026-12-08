#include "beep_pattern.h"
#include "bsp_beep.h"
#include "bsp_systick.h"

/* ==================== 时序参数（单位 ms，可自行调整） ==================== */
#define T_SHORT_ON     150    /* 短响时长 */
#define T_SHORT_OFF    150    /* 两次短响之间的间隔 */
#define T_LONG_ON      500    /* 长响时长 */
#define T_LONG_OFF     800    /* 一轮结束后的静音，之后重新开始 */

/* ==================== 状态定义 ==================== */
typedef enum {
    ST_IDLE = 0,       /* 停止：蜂鸣器关 */
    ST_SHORT1_ON,      /* 第 1 声短响 */
    ST_SHORT1_OFF,     /* 第 1 声后的静音 */
    ST_SHORT2_ON,      /* 第 2 声短响 */
    ST_SHORT2_OFF,     /* 第 2 声后的静音 */
    ST_LONG_ON,        /* 长响 */
    ST_LONG_OFF        /* 本轮结束后的静音，超时回到 ST_SHORT1_ON */
} BeepState;

static BeepState  s_state       = ST_IDLE;
static uint32_t   s_state_start = 0;   /* 进入当前状态的时刻（ms） */
static uint8_t    s_running     = 0;   /* 状态机运行标志 */

/* 切换状态并记录进入时刻 */
static void BeepPattern_Goto(BeepState next)
{
    s_state       = next;
    s_state_start = SysTick_GetTick();
}

/* 根据当前状态设置蜂鸣器输出 */
static void BeepPattern_Output(void)
{
    switch (s_state) {
        case ST_SHORT1_ON:
        case ST_SHORT2_ON:
        case ST_LONG_ON:
            BEEP_ON();
            break;

        case ST_IDLE:
        case ST_SHORT1_OFF:
        case ST_SHORT2_OFF:
        case ST_LONG_OFF:
        default:
            BEEP_OFF();
            break;
    }
}

/* 通用的“带时长跳转”：判断当前状态是否已持续 ms，是则跳到下一状态 */
static uint8_t BeepPattern_Timeout(uint32_t ms)
{
    return (uint8_t)((SysTick_GetTick() - s_state_start) >= ms);
}

void BeepPattern_Init(void)
{
    BEEP_Init();                 /* 引脚初始化并关闭蜂鸣器 */
    s_running = 0;
    BeepPattern_Goto(ST_IDLE);
    BeepPattern_Output();
}

void BeepPattern_Start(void)
{
    s_running = 1;
    BeepPattern_Goto(ST_SHORT1_ON);
    BeepPattern_Output();
}

void BeepPattern_Stop(void)
{
    s_running = 0;
    BeepPattern_Goto(ST_IDLE);
    BeepPattern_Output();
}

/**
 * @brief  状态机驱动函数（非阻塞）
 * @note   放到 while(1) 中反复调用；只比较滴答计时器的时间差，
 *         不使用 Delay_ms() 阻塞主循环，主循环可同时处理其他任务。
 */
void BeepPattern_Process(void)
{
    if (!s_running) {
        return;
    }

    switch (s_state) {
        case ST_SHORT1_ON:
            if (BeepPattern_Timeout(T_SHORT_ON)) {
                BeepPattern_Goto(ST_SHORT1_OFF);
                BeepPattern_Output();
            }
            break;

        case ST_SHORT1_OFF:
            if (BeepPattern_Timeout(T_SHORT_OFF)) {
                BeepPattern_Goto(ST_SHORT2_ON);
                BeepPattern_Output();
            }
            break;

        case ST_SHORT2_ON:
            if (BeepPattern_Timeout(T_SHORT_ON)) {
                BeepPattern_Goto(ST_SHORT2_OFF);
                BeepPattern_Output();
            }
            break;

        case ST_SHORT2_OFF:
            if (BeepPattern_Timeout(T_SHORT_OFF)) {
                BeepPattern_Goto(ST_LONG_ON);
                BeepPattern_Output();
            }
            break;

        case ST_LONG_ON:
            if (BeepPattern_Timeout(T_LONG_ON)) {
                BeepPattern_Goto(ST_LONG_OFF);
                BeepPattern_Output();
            }
            break;

        case ST_LONG_OFF:
            if (BeepPattern_Timeout(T_LONG_OFF)) {
                BeepPattern_Goto(ST_SHORT1_ON);   /* 循环下一轮 */
                BeepPattern_Output();
            }
            break;

        case ST_IDLE:
        default:
            break;
    }
}
