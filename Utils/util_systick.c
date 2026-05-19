#include "stm32f10x.h"
#include "util_systick.h"


void util_systick_init(void) {
    SysTick_Config(SystemCoreClock / 1000); // 1ms 中断一次

    // 设置 SysTick 中断优先级为最低
    NVIC_SetPriority(SysTick_IRQn, (1 << __NVIC_PRIO_BITS) - 1);
}