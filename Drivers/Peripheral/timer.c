#include "timer.h"
#include "gpio.h"
#include "stm32f10x.h"
#include "bsp_motor.h"

extern Motor_t motor;


/*---------------- 枚举 & 结构体 ----------------*/
typedef enum {
    tim1 = 0,
    tim2,
    tim3,
    tim4,
    tim5,
    tim6,
    tim7,
    tim8,
} timer_num_t;

typedef struct {
    TIM_TypeDef* TIMx;
    uint16_t TIM_Prescaler;
    uint16_t TIM_CounterMode;
    uint16_t TIM_Period;
    uint16_t TIM_ClockDivision;
    uint8_t  TIM_RepetitionCounter;
} timer_t;

typedef struct {
    TIM_TypeDef* TIMx;
    uint8_t tim_channel;
    uint16_t TIM_OCMode;
    uint16_t TIM_OutputState;
    uint16_t TIM_OutputNState;
    uint16_t TIM_Pulse;
    uint16_t TIM_OCPolarity;
    uint16_t TIM_OCNPolarity;
    uint16_t TIM_OCIdleState;
    uint16_t TIM_OCNIdleState;
} timer_oc_t;

/*---------------- 静态函数 ----------------*/
static void _rcc_config(timer_num_t timer);
static void _tim_base_init(timer_t* timer);
static void _tim_oc_init(timer_oc_t* timer_oc);
static void _tim_nvic_config(timer_num_t timer);  // ? 独立中断初始化函数
static IRQn_Type _get_tim_channel_irq(timer_num_t timer); // ? 你要的函数

/*---------------- 对外接口 ----------------*/
void MotorPWM_Init(uint16_t PSC, uint16_t ARR);
void MotorPWM_SetDuty(uint16_t duty);
void MotorPWM_Stop(void);
void MotorPWM_Start(void);
void MotorPWM_SetARR(uint16_t ARR);
uint32_t MotorPWM_GetCount(void);
void MotorPWM_ClearCount(void);

//=====================================================================
// 时钟使能
//=====================================================================
static void _rcc_config(timer_num_t timer) {
    if (timer < tim1 || timer > tim8) return;

    if (timer == tim1) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    } else if (timer == tim8) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8, ENABLE);
    } else {
        uint32_t tim_periph = RCC_APB1Periph_TIM2 << (timer - tim2);
        RCC_APB1PeriphClockCmd(tim_periph, ENABLE);
    }
}

//=====================================================================
// 中断配置（独立函数）
//=====================================================================
static void _tim_nvic_config(timer_num_t timer)
{
    NVIC_InitTypeDef NVIC_InitStructure;
    IRQn_Type irq = _get_tim_channel_irq(timer);

    NVIC_InitStructure.NVIC_IRQChannel = irq;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

//=====================================================================
// 获取定时器中断号
//=====================================================================
static IRQn_Type _get_tim_channel_irq(timer_num_t timer)
{
    switch(timer)
    {
        case tim1:  return TIM1_UP_IRQn;
        case tim2:  return TIM2_IRQn;
        case tim3:  return TIM3_IRQn;
        case tim4:  return TIM4_IRQn;
        case tim5:  return TIM5_IRQn;
        case tim6:  return TIM6_IRQn;
        case tim7:  return TIM7_IRQn;
        default:    return TIM2_IRQn;
    }
}

//=====================================================================
// 定时器基础初始化
//=====================================================================
static void _tim_base_init(timer_t* timer) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Prescaler = timer->TIM_Prescaler;
    TIM_TimeBaseStructure.TIM_CounterMode = timer->TIM_CounterMode;
    TIM_TimeBaseStructure.TIM_Period = timer->TIM_Period;
    TIM_TimeBaseStructure.TIM_ClockDivision = timer->TIM_ClockDivision;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = timer->TIM_RepetitionCounter;

    TIM_TimeBaseInit(timer->TIMx, &TIM_TimeBaseStructure);
}

//=====================================================================
// 通用 PWM 通道初始化（支持 CH1~4）
//=====================================================================
static void _tim_oc_init(timer_oc_t* timer_oc) {
    TIM_OCInitTypeDef TIM_OCInitStructure;
    TIM_OCInitStructure.TIM_OCMode = timer_oc->TIM_OCMode;
    TIM_OCInitStructure.TIM_OutputState = timer_oc->TIM_OutputState;
    TIM_OCInitStructure.TIM_OutputNState = timer_oc->TIM_OutputNState;
    TIM_OCInitStructure.TIM_Pulse = timer_oc->TIM_Pulse;
    TIM_OCInitStructure.TIM_OCPolarity = timer_oc->TIM_OCPolarity;
    TIM_OCInitStructure.TIM_OCNPolarity = timer_oc->TIM_OCNPolarity;
    TIM_OCInitStructure.TIM_OCIdleState = timer_oc->TIM_OCIdleState;
    TIM_OCInitStructure.TIM_OCNIdleState = timer_oc->TIM_OCNIdleState;

    switch(timer_oc->tim_channel) {
        case 1:
            TIM_OC1Init(timer_oc->TIMx, &TIM_OCInitStructure);
            TIM_OC1PreloadConfig(timer_oc->TIMx, TIM_OCPreload_Enable);
            break;
        case 2:
            TIM_OC2Init(timer_oc->TIMx, &TIM_OCInitStructure);
            TIM_OC2PreloadConfig(timer_oc->TIMx, TIM_OCPreload_Enable);
            break;
        case 3:
            TIM_OC3Init(timer_oc->TIMx, &TIM_OCInitStructure);
            TIM_OC3PreloadConfig(timer_oc->TIMx, TIM_OCPreload_Enable);
            break;
        case 4:
            TIM_OC4Init(timer_oc->TIMx, &TIM_OCInitStructure);
            TIM_OC4PreloadConfig(timer_oc->TIMx, TIM_OCPreload_Enable);
            break;
        default: break;
    }
}

//=====================================================================
// 电机 PWM 初始化
//=====================================================================
void MotorPWM_Init(uint16_t PSC, uint16_t ARR) {
    _rcc_config(MOTOR_PWM_TIM_NUM);

    // GPIO 配置
    gpio_t pwm_gpio = {
        .port = MOTOR_PWM_GPIO_PORT,
        .pin = MOTOR_PWM_GPIO_PIN,
        .mode = GPIO_AF_PP,
        .speed = SPEED_50M
    };
    gpio_init(&pwm_gpio);

    // 定时器基础配置
    timer_t tim_config = {
        .TIMx = MOTOR_PWM_TIM,
        .TIM_Prescaler = PSC - 1,
        .TIM_CounterMode = TIM_CounterMode_Up,
        .TIM_Period = ARR - 1,
        .TIM_ClockDivision = TIM_CKD_DIV1,
        .TIM_RepetitionCounter = 0
    };
    _tim_base_init(&tim_config);

    // PWM 通道配置
    timer_oc_t oc_config = {
        .TIMx = MOTOR_PWM_TIM,
        .tim_channel = MOTOR_PWM_CHANNEL,
        .TIM_OCMode = TIM_OCMode_PWM1,
        .TIM_OutputState = TIM_OutputState_Enable,
        .TIM_OutputNState = TIM_OutputNState_Disable,
        .TIM_Pulse = (ARR - 1) / 2,
        .TIM_OCPolarity = TIM_OCPolarity_High,
        .TIM_OCNPolarity = TIM_OCNPolarity_High,
        .TIM_OCIdleState = TIM_OCIdleState_Reset,
        .TIM_OCNIdleState = TIM_OCNIdleState_Reset
    };
    _tim_oc_init(&oc_config);

    TIM_ARRPreloadConfig(MOTOR_PWM_TIM, ENABLE);

    // 中断配置（独立函数调用）
    _tim_nvic_config(MOTOR_PWM_TIM_NUM);

    // 使能更新中断
    TIM_ITConfig(MOTOR_PWM_TIM, TIM_IT_Update, ENABLE);

    // 启动定时器
    TIM_Cmd(MOTOR_PWM_TIM, ENABLE);
}

//=====================================================================
// 设置占空比
//=====================================================================
void MotorPWM_SetDuty(uint16_t duty) {
    if (duty > 100) duty = 100;

    uint32_t arr = TIM_GetAutoReload(MOTOR_PWM_TIM);
    uint32_t compare;

    if (duty == 0) {
        compare = 0;
    } else {
        compare = ((arr + 1) * (uint32_t)duty) / 100;
        if (compare > arr) compare = arr;
    }

    #if MOTOR_PWM_CHANNEL == 1
        TIM_SetCompare1(MOTOR_PWM_TIM, (uint16_t)compare);
    #elif MOTOR_PWM_CHANNEL == 2
        TIM_SetCompare2(MOTOR_PWM_TIM, (uint16_t)compare);
    #elif MOTOR_PWM_CHANNEL == 3
        TIM_SetCompare3(MOTOR_PWM_TIM, (uint16_t)compare);
    #elif MOTOR_PWM_CHANNEL == 4
        TIM_SetCompare4(MOTOR_PWM_TIM, (uint16_t)compare);
    #endif
}

// =====================================================================
// 启动 / 停止
// =====================================================================
void MotorPWM_Stop(void) {
    TIM_Cmd(MOTOR_PWM_TIM, DISABLE);
}

void MotorPWM_Start(void) {
    TIM_Cmd(MOTOR_PWM_TIM, ENABLE);
}

// =====================================================================
// 设置ARR调速
// =====================================================================
void MotorPWM_SetARR(uint16_t ARR) {
    TIM_SetAutoreload(MOTOR_PWM_TIM, ARR - 1);
    uint16_t pulse = (ARR - 1) / 2;

    #if MOTOR_PWM_CHANNEL == 1
        TIM_SetCompare1(MOTOR_PWM_TIM, pulse);
    #elif MOTOR_PWM_CHANNEL == 2
        TIM_SetCompare2(MOTOR_PWM_TIM, pulse);
    #elif MOTOR_PWM_CHANNEL == 3
        TIM_SetCompare3(MOTOR_PWM_TIM, pulse);
    #elif MOTOR_PWM_CHANNEL == 4
        TIM_SetCompare4(MOTOR_PWM_TIM, pulse);
    #endif
}


// =====================================================================
// 定时器中断服务函数 → PWM 每发一个脉冲就进来一次 +1
// =====================================================================
void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        motor.Pulse_Count++; // 每产生一个PWM脉冲，计数器 +1
        if (motor.Pulse_Count >= motor.Pulse_Max) {
            motor.Pulse_Count = 0; // 重置计数器
            motor.Laps_count++; // 转圈计数 +1
            if (PULSE_NUM == 3) { // 没三圈测试一次
                motor.Motor_Flag = 1; // 到达位置
            }
        }
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}

// ============================ end of motor PWM =========================================