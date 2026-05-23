#include "stm32f10x.h"                  // Device header
#include "bsp.h"
#include "app_sensor.h"
#include "util_systick.h"

#include <stdio.h>

Motor_t motor;
uint16_t dis, temp;

int main(void) {
    uint32_t tim_unix;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 设置中断优先级分组
    util_systick_init();
    limit_switch_init();
    motor_init(&motor);
    app_sensor_init(9600); // 初始化传感器，设置波特率为 9600

    motor_set_direction(&motor, FORWARD);
    motor_set_speed(&motor, 1500); // 设置速度为 1500
    motor_start(&motor);
    usart_out_data_init(115200); // 初始化 USART 输出模块，设置波特率为 115200

    tim_unix = util_systick_get_tick(); // 获取系统启动后的滴答计数，作为时间戳

    while (1) {
        // 1. 先让限位开关状态机持续运行，保证中断触发后能停机/反向/恢复
        limit_switch_trrigered_action(&motor);
        // 2. 再让传感器状态机持续跑，完成“距离 -> 温度”的两段式采集
        app_sensor_service();

        // 3. 到 5 秒点时，只负责把“最新采到的缓存值”打印出来
        if (util_systick_get_tick() - tim_unix >= 5000) { // 每隔 5 秒执行一次
            tim_unix = util_systick_get_tick(); // 更新时间戳
            dis = app_sensor_get_distance();
            temp = app_sensor_get_temperature();
            printf("Distance: %d, Temperature: %d\n", dis, temp);
        }
    }
}
