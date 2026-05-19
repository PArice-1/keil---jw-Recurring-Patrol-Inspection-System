#include "bsp.h"
#include "bsp_motor.h"
#include "timer.h"
#include "gpio.h"


static gpio_t dir_gpio = {
        .port = MOTOR_DIR_GPIO_PORT,
        .pin = MOTOR_DIR_GPIO_PIN,
        .mode = GPIO_OUT_PP,
        .speed = SPEED_50M
    };

static gpio_t en_gpio = {
        .port = MOTOR_EN_GPIO_PORT,
        .pin = MOTOR_EN_GPIO_PIN,
        .mode = GPIO_OUT_PP,
        .speed = SPEED_50M
    };

// ============================ 电机控制接口实现 ============================
// ====================== static functions ======================
static void _motor_dir_init(void) {
    gpio_init(&dir_gpio);
}

static void _motor_control_init(void) {
    gpio_init(&en_gpio);
}

void motor_init(Motor_t *motor) {
    _motor_dir_init();
    _motor_control_init();

    // 确定电机初始状态（与 motor_set_direction 的写入一致：FORWARD 写入 0）
    if (gpio_read(&limit_switch_right_gpio) == 1)
    {
        motor->Motor_Dir = FORWARD;
    }
    else
    {
        motor->Motor_Dir = BACKWARD;
    }

    motor->Motor_En = ENA;
    motor->Speed = MIN_SPEED;
    
    motor->Laps_count = 0;
    motor->Pulse_Count = 0;
    motor->Pulse_Max = PULSE_NUM;
    
    // 1MHz 时钟，1kHz PWM
    // 每秒钟产生  脉冲 1000 次
    // 步进电机每转 200 步，每步 1.8 度
    // 1000 脉冲 / 200 步 = 5 转每秒
    // 传入 PSC 和 ARR 的真实值，函数内部会处理 -1
    MotorPWM_Init(72, MIN_SPEED);  // 72MHz 时钟，预分频 72，ARR 1000 => PWM 频率 1kHz

    // 初始化停止电机
    MotorPWM_Stop();
}


void motor_set_speed(Motor_t *motor, uint16_t speed) {
    // 对于步进电机，脉冲频率直接决定了转速
    // 只需要改变 ARR 的值即可调整频率
    // 电机转速 = （72MHz / (PSC + 1)）/ (ARR + 1) / 200 步
    // 例如：PSC=72-1，ARR=1000-1 时，转速约为 5 转每秒
    if (speed < MIN_SPEED) speed = MIN_SPEED;
    if (speed > MAX_SPEED) speed = MAX_SPEED;
    motor->Speed = speed;
    MotorPWM_SetARR(speed); 
}


void motor_stop(Motor_t *motor) {
    motor->Motor_En = DIS;
    motor_control(motor); // 确保控制信号正确
    MotorPWM_Stop();
}

void motor_start(Motor_t *motor) {
    motor->Motor_En = ENA;
    motor_control(motor); // 确保控制信号正确
    motor_set_direction(motor, motor->Motor_Dir); // 设置方向
    motor_set_speed(motor, motor->Speed); // 设置速度
    MotorPWM_Start();
}

void motor_set_direction(Motor_t *motor, Motor_Dir_e direction) {
    motor->Motor_Dir = direction;
    gpio_write(&dir_gpio, direction == FORWARD ? 0 : 1);
}

void motor_control(Motor_t *motor) {
    gpio_write(&en_gpio, motor->Motor_En == ENA ? 0 : 1);
}


