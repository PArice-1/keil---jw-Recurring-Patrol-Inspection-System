#ifndef __BSP_USART_OUT_DATA_H
#define __BSP_USART_OUT_DATA_H

#include "stm32f10x.h"

// ============================ 串口输出接口定义 ============================
#define USART_OUT_DATA_RX_BUF_SIZE 256 // 定义接收缓冲区大小

#define USART_OUT_DATA_GPIO_TX_PORT PC
#define USART_OUT_DATA_TX_GPIO_PIN P10
#define USART_OUT_DATA_GPIO_RX_PORT PC
#define USART_OUT_DATA_RX_GPIO_PIN P11

#define USART_OUT_DATA USART3
#define USART_OUT_DATA_DEFAULT_BAUDRATE 115200
#define USART_REMAP GPIO_PartialRemap_USART3 // USART3部分重映像
#define IF_REMAP 1

#define USART_OUT_DATA_DMA DMA1
#define USART_OUT_DATA_DMA_RX_CHANNEL DMA1_Channel3


typedef struct {
    uint8_t re_flag;
    uint16_t count;
    uint8_t error_flag;
    uint8_t usart_out_data_rx_buffer[USART_OUT_DATA_RX_BUF_SIZE]; // DMA接收缓冲区
} usart_out_data_state_t;

extern usart_out_data_state_t usart_out_data_state;

void usart_out_data_init(uint32_t baudrate);
void usart_out_data_send_data(uint8_t *data, uint16_t len);


#endif /* __BSP_USART_OUT_DATA_H */

