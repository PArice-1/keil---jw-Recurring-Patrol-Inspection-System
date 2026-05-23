#ifndef __BSP_MOTOR_H
#define __BSP_MOTOR_H

#include "stm32f10x.h"

// ============================ 电机控制接口定义 ============================
// 方向控制 GPIO 定义
#define MOTOR_DIR_GPIO_PORT PE
#define MOTOR_DIR_GPIO_PIN  P12

//  电机控制 GPIO 定义
#define MOTOR_EN_GPIO_PORT  PB
#define MOTOR_EN_GPIO_PIN   P11

#define MAX_SPEED 2000 // 最大速度
#define MIN_SPEED 1000 // 最小速度

#define FSPR 200                // 电机单圈步数
#define MICRO_STEP 16           // 电机细分
#define SPR (FSPR * MICRO_STEP) // 电机旋转一圈脉冲数

#define PULSE_NUM (SPR * 2) // 设置脉冲总数

typedef enum
{
    FORWARD = 0, // 电机正转
    BACKWARD     // 电机反转
} Motor_Dir_e;

typedef enum
{
    ENA = 0, // 电机使能
    DIS      // 电机失能
} Motor_En_e;



typedef struct
{
    Motor_Dir_e Motor_Dir;            // 电机方向
    Motor_En_e Motor_En;              // 电机使能
    uint16_t Speed;                   // 电机速度

    uint32_t Laps_count;             // 电机转圈计数
    uint32_t Pulse_Count;             // pwm脉冲计数
    uint32_t Pulse_Max;               // 脉冲总数
    uint8_t Motor_Flag;               // 电机是否到达位置


} Motor_t;

void motor_init(Motor_t *motor);
void motor_set_speed(Motor_t *motor, uint16_t speed);
void motor_stop(Motor_t *motor);
void motor_start(Motor_t *motor);
void motor_set_direction(Motor_t *motor, Motor_Dir_e direction);
void motor_control(Motor_t *motor);

#endif /* __BSP_MOTOR_H */

