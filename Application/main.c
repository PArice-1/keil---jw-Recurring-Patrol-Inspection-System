#include "stm32f10x.h"                  // Device header
#include "gpio.h"
#include "bsp_motor.h"


Motor_t motor;

int main(void) {
    motor_init(&motor);

    motor_set_direction(&motor, FORWARD);
    motor_set_speed(&motor, 1500); // 设置速度为 1500
    motor_start(&motor);

    while (1) {
        // 主循环中可以添加其他逻辑，例如根据传感器输入调整电机状态
    }
}
