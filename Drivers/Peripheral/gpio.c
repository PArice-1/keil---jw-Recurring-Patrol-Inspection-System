#include "gpio.h"

/* --- 内部工具函数  --- */

/*
    *@brief 获取对应端口的 RCC 时钟使能掩码
    *@param port GPIO 端口枚举值
    *@return RCC 时钟使能掩码，失败返回 0
    *
*/
static uint32_t _get_rcc_mask(gpio_port_t port) {
    static const uint32_t rcc_gpio_mask[] = {
        RCC_APB2Periph_GPIOA, RCC_APB2Periph_GPIOB, RCC_APB2Periph_GPIOC,
        RCC_APB2Periph_GPIOD, RCC_APB2Periph_GPIOE, RCC_APB2Periph_GPIOF,
        RCC_APB2Periph_GPIOG
    }; 
    if (port > PG) {
        return 0; // 无效端口
    }
    return rcc_gpio_mask[port];
}

/*
    *@brief 获取 GPIO 引脚掩码
    *@param pin GPIO 引脚枚举值
    *@return GPIO 引脚掩码，失败返回 0
    *
*/
static GPIO_TypeDef* _get_port_group(gpio_port_t port) {
    static GPIO_TypeDef* const groups[] = { GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG };
    if (port > PG) {
        return 0; // 无效端口
    }
    return groups[port];
}

/*
    *@brief 获取 GPIO 引脚掩码
    *@param pin GPIO 引脚枚举值
    *@return GPIO 引脚掩码，失败返回 0
    *
*/
static uint16_t _get_pin_mask(gpio_pin_t pin) {
    if (pin > P15 && pin != P_ALL) {
        return 0; // 无效引脚
    }
    return (pin == P_ALL) ? (uint16_t)0xFFFF : (uint16_t)(0x01 << pin);
}

/*
    *@brief 转换 gpio_mode_t 到 GPIOMode_TypeDef
    *@param mode gpio_mode_t 枚举值
    *@return 对应的 GPIOMode_TypeDef 值，失败返回 0
    *
*/
static GPIOMode_TypeDef _convert_mode(gpio_mode_t mode) {
    static const GPIOMode_TypeDef table[] = {
        GPIO_Mode_AIN, GPIO_Mode_IN_FLOATING, GPIO_Mode_IPU, GPIO_Mode_IPD,
        GPIO_Mode_Out_PP, GPIO_Mode_Out_OD, GPIO_Mode_AF_PP, GPIO_Mode_AF_OD
    };
    if (mode > GPIO_AF_OD) {
        return (GPIOMode_TypeDef)0; // 无效模式
    }
    return table[mode];
}


/*
    *@brief 转换 gpio_speed_t 到 GPIOSpeed_TypeDef
    *@param speed gpio_speed_t 枚举值
    *@return 对应的 GPIOSpeed_TypeDef 值，失败返回 0
    *
*/
static GPIOSpeed_TypeDef _convert_speed(gpio_speed_t speed) {
    static const GPIOSpeed_TypeDef table[] = { 
        GPIO_Speed_2MHz, GPIO_Speed_10MHz, GPIO_Speed_50MHz 
    };
    if (speed > SPEED_50M) {
        return (GPIOSpeed_TypeDef)0; // 无效速度
    }
    return table[speed];
}

/* --- 核心内部配置逻辑 --- */

/*
    *@brief 配置 GPIO 时钟
    *@param gpio GPIO 对象指针
    *
*/
static void _gpio_clock_config(gpio_t *gpio) {
    RCC_APB2PeriphClockCmd(_get_rcc_mask(gpio->port), ENABLE);
}

/*
    *@brief 配置 GPIO 硬件寄存器
    *@param gpio GPIO 对象指针
    *
*/
static void _gpio_hardware_config(gpio_t *gpio) {
    GPIO_InitTypeDef init_struct;
    
    init_struct.GPIO_Pin   = _get_pin_mask(gpio->pin);
    init_struct.GPIO_Mode  = _convert_mode(gpio->mode);
    init_struct.GPIO_Speed = _convert_speed(gpio->speed);
    
    GPIO_Init(_get_port_group(gpio->port), &init_struct);
}

/* --- 公有接口 --- */

void gpio_init(gpio_t* gpio) {
    _gpio_clock_config(gpio);
    _gpio_hardware_config(gpio);

}

void gpio_write(gpio_t* gpio, uint8_t value) {
    GPIO_TypeDef* port = _get_port_group(gpio->port);
    uint16_t pin_mask = _get_pin_mask(gpio->pin);

    if (value) {
        port->BSRR = pin_mask; // 置位
    } else {
        port->BRR = pin_mask;  // 复位
    }
}

uint8_t gpio_read(gpio_t* gpio) {
    GPIO_TypeDef* port = _get_port_group(gpio->port);
    uint16_t pin_mask = _get_pin_mask(gpio->pin);

    return (port->IDR & pin_mask) ? 1 : 0; // 返回 1 或 0
}

void gpio_toggle(gpio_t* gpio) {
    GPIO_TypeDef* port = _get_port_group(gpio->port);
    uint16_t pin_mask = _get_pin_mask(gpio->pin);

    port->ODR ^= pin_mask; // 直接异或翻转输出数据寄存器对应位
}


// 设置EXTI中断触发方式
void gpio_set_exti_trigger(gpio_t* gpio, EXTITrigger_TypeDef trigger, uint8_t preemption_priority, uint8_t sub_priority) {
    // AFIO 初始化
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    uint8_t port_source = gpio->port; // 端口号即为端口源
    uint8_t pin_source = gpio->pin;   // 引脚号即为引脚源

    // 配置 EXTI 线与 GPIO 端口和引脚的连接
    GPIO_EXTILineConfig(port_source, pin_source);

    // 配置 EXTI 触发方式
    EXTI_InitTypeDef exti_init;
    exti_init.EXTI_Line = (1UL << gpio->pin);
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = (EXTITrigger_TypeDef)trigger; // EXTI_Trigger_Rising, EXTI_Trigger_Falling, or EXTI_Trigger_Rising_Falling
    exti_init.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti_init);

    // 配置 NVIC 中断优先级和使能
    uint8_t irq_channel;
    if (gpio->pin <= P4) {
        irq_channel = EXTI0_IRQn + gpio->pin; // EXTI0_IRQn, EXTI1_IRQn, ..., EXTI4_IRQn
    } else if (gpio->pin <= P9) {
        irq_channel = EXTI9_5_IRQn; // EXTI5_9_IRQn
    } else {
        irq_channel = EXTI15_10_IRQn; // EXTI10_15_IRQn
    }

    NVIC_InitTypeDef nvic_init;
    nvic_init.NVIC_IRQChannel = irq_channel;
    nvic_init.NVIC_IRQChannelPreemptionPriority = preemption_priority;
    nvic_init.NVIC_IRQChannelSubPriority = sub_priority;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

