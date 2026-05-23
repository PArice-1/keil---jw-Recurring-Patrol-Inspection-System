#include "util_systick.h"

uint32_t tick_count = 0; // 全局系统滴答计数器

void util_systick_init(void) {
    SysTick_Config(SystemCoreClock / 1000); // 1ms 中断一次

    // 设置 SysTick 中断优先级为最低
    NVIC_SetPriority(SysTick_IRQn, (1 << __NVIC_PRIO_BITS) - 1);
}

uint32_t util_systick_get_tick(void) {
    return tick_count;
}

void delay_ms(uint32_t ms) {
    tick_count = 0; // 重置计数器
    while (tick_count < ms); // 等待达到指定的毫秒数
}

