#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"



// ====================== 电机 ======================
// 电机 PWM 使用的定时器
#define MOTOR_PWM_TIM        TIM2
#define MOTOR_PWM_TIM_NUM    tim2        // 对应枚举值
#define MOTOR_PWM_GPIO_PORT  PA          // PWM 输出 GPIO 端口
#define MOTOR_PWM_GPIO_PIN   P0          // PWM 输出 GPIO 引脚
#define MOTOR_PWM_CHANNEL    1           // PWM 通道 1/2/3/4
// ======================================================================

void MotorPWM_Init(uint16_t PSC, uint16_t ARR);
void MotorPWM_Start(void);
void MotorPWM_Stop(void);
void MotorPWM_SetDuty(uint16_t duty);
void MotorPWM_SetARR(uint16_t ARR);
uint32_t MotorPWM_GetCount(void);    
void MotorPWM_ClearCount(void);      

// ====================================================================

#endif
