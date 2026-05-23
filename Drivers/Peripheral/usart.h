#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"

// 字长
typedef enum {
    word_length_8b = 0,
    word_length_9b = 1
} word_length_e;

// 停止位
typedef enum {
    stop_bits_1     = 0,
    stop_bits_0_5   = 1,
    stop_bits_2     = 2,
    stop_bits_1_5   = 3
} stop_bits_e;

// 校验位
typedef enum {
    parity_no       = 0,
    parity_even     = 1,
    parity_odd      = 2
} parity_e;

// 收发模式
typedef enum {
    mode_rx         = USART_Mode_Rx,
    mode_tx         = USART_Mode_Tx,
    mode_rx_tx      = USART_Mode_Rx | USART_Mode_Tx
} mode_e;

// 硬件流控
typedef enum {
    hardware_flow_control_none      = 0,
    hardware_flow_control_rts       = 1,
    hardware_flow_control_cts       = 2,
    hardware_flow_control_rts_cts   = 3
} hardware_flow_control_e;

// 串口中断类型
typedef enum {
    usart_it_pe     = 0,
    usart_it_txe    = 1,
    usart_it_tce    = 2,
    usart_it_rxne   = 3,
    usart_it_idle   = 4,
    usart_it_lbd    = 5,
    usart_it_cts    = 6
} usart_it_e;

// 串口配置结构体
typedef struct {
    USART_TypeDef *usartx;
    uint32_t       baudrate;
    word_length_e word_length;
    stop_bits_e    stop_bits;
    parity_e       parity;
    mode_e         mode;
    hardware_flow_control_e hardware_flow_control;
} usart_t;

// 函数声明
void usart_init(usart_t *usart);
void usart_set_irq(usart_t *usart, usart_it_e usart_it, FunctionalState state, uint8_t pre_prio, uint8_t sub_prio);

void usart_send_data(USART_TypeDef *usartx, uint16_t data);
void usart_send_buffer(USART_TypeDef *usartx, uint8_t *buf, uint16_t len);
void usart_receive_data(USART_TypeDef *usartx, uint16_t *data);
void usart_enable_dma(USART_TypeDef *usartx, uint16_t dma_req);

#endif /* __USART_H */
