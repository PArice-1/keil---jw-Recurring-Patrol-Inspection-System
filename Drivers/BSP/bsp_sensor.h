#ifndef __BSP_SENSOR
#define __BSP_SENSOR

#include "stm32f10x.h"

// 传感器串口定义
// TX PA9
#define SENSOR_GPIO_TX_PORT GPIOA
#define SENSOR_GPIO_TX_PIN GPIO_Pin_9
// RX PA10
#define SENSOR_GPIO_RX_PORT GPIOA
#define SENSOR_GPIO_RX_PIN GPIO_Pin_10
// RS485 使能 PA12
#define SENSOR_RS485_EN_PORT GPIOA
#define SENSOR_RS485_EN_PIN GPIO_Pin_12
// 串口定义
#define SENSOR_USART USART1
#define SENSOR_BAUDRATE 115200 // 默认波特率，运行时可修改

// EN fuction
#define SENSOR_RS485_RX_EN() GPIO_ResetBits(SENSOR_RS485_EN_PORT, SENSOR_RS485_EN_PIN)
#define SENSOR_RS485_TX_EN() GPIO_SetBits(SENSOR_RS485_EN_PORT, SENSOR_RS485_EN_PIN)

// DMA 定义
#define SENSOR_DMA DMA1
#define SENSOR_DMA_RX_CHANNEL DMA1_Channel5
#define SENSOR_DMA_RX_BUFFER_SIZE 256

typedef struct {
    uint8_t busy;
    uint8_t re_flag;
    uint8_t dis_flag;
    uint8_t temp_flag;
    uint16_t count;
    uint8_t error_flag;
    uint8_t sensor_dma_rx_buffer[SENSOR_DMA_RX_BUFFER_SIZE]; // DMA接收缓冲区
} sensor_state_t;

extern sensor_state_t sensor_state;


void sensor_init(uint32_t baudrate);
void sensor_send_data(uint8_t *data, uint16_t len);
void sensor_restart_rx(void);


#endif /* __BSP_SENSOR */