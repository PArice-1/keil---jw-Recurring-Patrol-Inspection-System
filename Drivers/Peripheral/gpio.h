#ifndef __GPIO_H
#define __GPIO_H

#include "stm32f10x.h"

/* --- 端口定义 (Port) --- */
typedef enum {
    PA = 0, PB, PC, PD, PE, PF, PG
} gpio_port_t;

/* --- 引脚定义 (Pin) --- */
typedef enum {
    P0 = 0, P1, P2, P3, P4, P5, P6, P7,
    P8, P9, P10, P11, P12, P13, P14, P15,
    P_ALL = 0xFFFF
} gpio_pin_t;

/* --- 模式定义 (Mode) --- */
// 采用前缀 GPIO_ 以免和其他外设冲突
typedef enum {
    GPIO_AIN = 0,           // 模拟输入
    GPIO_IN_FLOAT,          // 浮空输入
    GPIO_IN_PU,             // 上拉输入
    GPIO_IN_PD,             // 下拉输入
    GPIO_OUT_PP,            // 推挽输出
    GPIO_OUT_OD,            // 开漏输出
    GPIO_AF_PP,             // 复用推挽
    GPIO_AF_OD              // 复用开漏
} gpio_mode_t;

/* --- 速度定义 (Speed) --- */
typedef enum {
    SPEED_2M = 0,
    SPEED_10M,
    SPEED_50M
} gpio_speed_t;

/* --- GPIO 对象结构体 --- */
typedef struct {
    gpio_port_t  port;
    gpio_pin_t   pin;
    gpio_mode_t  mode;
    gpio_speed_t speed;
} gpio_t;


/* --- 外部调用函数接口* ---*/
void gpio_init(gpio_t* gpio);
void gpio_write(gpio_t* gpio, uint8_t value);
uint8_t gpio_read(gpio_t* gpio);
void gpio_toggle(gpio_t* gpio);

void gpio_set_exti_trigger(gpio_t* gpio, EXTITrigger_TypeDef trigger, uint8_t preemption_priority, uint8_t sub_priority);

#endif /* __GPIO_H */
