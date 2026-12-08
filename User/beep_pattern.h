#ifndef __BEEP_PATTERN_H
#define __BEEP_PATTERN_H

#include <stdint.h>

/* “两短一长”状态机对外接口 */
void BeepPattern_Init(void);       /* 初始化蜂鸣器硬件，状态机处于停止态 */
void BeepPattern_Start(void);      /* 启动循环：短-短-长-静音-短-短-长... */
void BeepPattern_Stop(void);       /* 停止并立即关闭蜂鸣器 */
void BeepPattern_Process(void);    /* 非阻塞状态机，放到主循环里周期调用 */

#endif /* __BEEP_PATTERN_H */
