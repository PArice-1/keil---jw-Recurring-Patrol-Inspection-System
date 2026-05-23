#ifndef __BSP_LIMIT_SWITCH_H
#define __BSP_LIMIT_SWITCH_H

#include "stm32f10x.h"
#include "gpio.h"
#include "bsp_motor.h"

// ============================ 限位开关接口定义 ============================

typedef enum {
    RIGHT_LIMIT_SWITCH = 0,
    LEFT_LIMIT_SWITCH = 1
} limit_switch_gpio_e;

extern uint8_t limit_switch_exti_triggered; // 全局变量，记录限位开关中断触发标志
extern uint8_t limit_switch_triggered;     // 去抖后确认的触发标志

extern gpio_t limit_switch_right_gpio;
extern gpio_t limit_switch_left_gpio;

void limit_switch_init(void);
uint8_t limit_switch_get_state(limit_switch_gpio_e switch_gpio);
void limit_switch_trrigered_action(Motor_t* motor);

#endif /* __BSP_LIMIT_SWITCH_H */
