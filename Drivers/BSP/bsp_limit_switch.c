#include "bsp.h"
#include "bsp_limit_switch.h"
#include "gpio.h"


uint8_t limit_switch_exti_triggered = 0; // 全局变量，记录限位开关状态
uint8_t limit_switch_triggered = 0;

// 定义限位开关 GPIO 端口和引脚
#define LIMIT_SWITCH_RIGHT_GPIO_PORT PC
#define LIMIT_SWITCH_RIGHT_GPIO_PIN  P13
#define LIMIT_SWITCH_LEFT_GPIO_PORT PC
#define LIMIT_SWITCH_LEFT_GPIO_PIN  P14

gpio_t limit_switch_right_gpio = {
        .port = LIMIT_SWITCH_RIGHT_GPIO_PORT,
        .pin = LIMIT_SWITCH_RIGHT_GPIO_PIN,
        .mode = GPIO_IN_PU,  // 上拉输入
        .speed = SPEED_50M
    };

gpio_t limit_switch_left_gpio = {
        .port = LIMIT_SWITCH_LEFT_GPIO_PORT,
        .pin = LIMIT_SWITCH_LEFT_GPIO_PIN,
        .mode = GPIO_IN_PU,  // 上拉输入
        .speed = SPEED_50M
    };

void limit_switch_init(void) {
    gpio_init(&limit_switch_right_gpio);
    gpio_init(&limit_switch_left_gpio);

    gpio_set_exti_trigger(&limit_switch_right_gpio, EXTI_Trigger_Falling, 4, 0); // 下降沿触发
    gpio_set_exti_trigger(&limit_switch_left_gpio, EXTI_Trigger_Falling, 4, 0); // 下降沿触发
}


uint8_t limit_switch_get_state(limit_switch_gpio_e switch_gpio) {
    if (switch_gpio == RIGHT_LIMIT_SWITCH) {
        return gpio_read(&limit_switch_right_gpio);
    } else if (switch_gpio == LEFT_LIMIT_SWITCH) {
        return gpio_read(&limit_switch_left_gpio);
    }
    return 0; // 默认返回 0
}


void limit_switch_trrigered_action(Motor_t* motor) {
    typedef enum {
        LSW_IDLE = 0,
        LSW_STOPPED,
        LSW_DIR_CHANGED,
        // LSW_WAIT_RELEASE,
        LSW_STARTING
    } lsw_state_t;

    static lsw_state_t state = LSW_IDLE;
    static uint32_t wait_counter = 0;

    switch (state) {
        case LSW_IDLE:
            if (limit_switch_triggered == 1) {
                limit_switch_triggered = 0; // 重置触发标志
                motor_stop(motor);
                wait_counter = 0;
                state = LSW_STOPPED;
            }
            break;

        case LSW_STOPPED:
            // Ensure motor is stopped; immediately change direction
            state = LSW_DIR_CHANGED;
            break;

        case LSW_DIR_CHANGED: {
            Motor_Dir_e change_dir = (motor->Motor_Dir == FORWARD) ? BACKWARD : FORWARD;
            motor_set_direction(motor, change_dir);
            wait_counter = 0;
            state = LSW_STARTING;
            break;
        }

        // case LSW_WAIT_RELEASE:
        //     // 非阻塞等待：当所有限位开关恢复为未按下(即返回 1) 时继续
        //     if (limit_switch_get_state(RIGHT_LIMIT_SWITCH) == 1 && limit_switch_get_state(LEFT_LIMIT_SWITCH) == 1) {
        //         state = LSW_STARTING;
        //     } else {
        //         // 防止永久卡死：在多次轮询后强制继续
        //         if (++wait_counter > 5000) { // 约一个安全上限（调用频率相关）
        //             state = LSW_STARTING;
        //         }
        //     }
        //     break;

        case LSW_STARTING:
            motor_start(motor);
            state = LSW_IDLE;
            break;

        default:
            state = LSW_IDLE;
            break;
    }
}

