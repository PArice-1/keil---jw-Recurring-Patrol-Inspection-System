#ifndef __UTIL_SYSTICK_H
#define __UTIL_SYSTICK_H

#include "stm32f10x.h"

extern uint32_t tick_count; // 全局系统滴答计数器

void util_systick_init(void);
uint32_t util_systick_get_tick(void);
void delay_ms(uint32_t ms);

#endif
