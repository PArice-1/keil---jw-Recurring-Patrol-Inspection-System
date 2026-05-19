#include "stm32f10x.h"                  // Device header
#include "gpio.h"
#include "bsp_motor.h"
#include "bsp_limit_switch.h"
#include "util_systick.h"


Motor_t motor;

int main(void) {

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 设置中断优先级分组
    util_systick_init();
    limit_switch_init();
    motor_init(&motor);

    motor_set_direction(&motor, FORWARD);
    motor_set_speed(&motor, 1500); // 设置速度为 1500
    motor_start(&motor);

    while (1) {
        // 始终驱动状态机，避免仅靠触发标志导致状态停滞
        limit_switch_trrigered_action(&motor);
    }
}
