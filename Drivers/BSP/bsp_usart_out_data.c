#include "usart.h"
#include "bsp.h"
#include "dma.h"
#include "gpio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

usart_out_data_state_t usart_out_data_state = {
    .re_flag = 0,
    .count = 0,
    .error_flag = 0,
    .usart_out_data_rx_buffer = {0}
};

// 注意该代码gpio进行了重映射，使用了GPIOC的10和11引脚作为USART3的TX和RX引脚
static gpio_t usart_out_data_tx_gpio = {
    .port = USART_OUT_DATA_GPIO_TX_PORT,
    .pin = USART_OUT_DATA_TX_GPIO_PIN,
    .mode = GPIO_AF_PP,
    .speed = SPEED_50M
};

static gpio_t usart_out_data_rx_gpio = {
    .port = USART_OUT_DATA_GPIO_RX_PORT,
    .pin = USART_OUT_DATA_RX_GPIO_PIN,
    .mode = GPIO_IN_FLOAT,
    .speed = SPEED_50M
};

// 定义串口配置结构体实例
static usart_t usart_out_data = {
    .usartx = USART_OUT_DATA,
    .baudrate = USART_OUT_DATA_DEFAULT_BAUDRATE, // 默认波特率，运行时可修改
    .word_length = word_length_8b,
    .stop_bits = stop_bits_1,
    .parity = parity_no,
    .mode = mode_rx_tx,
    .hardware_flow_control = hardware_flow_control_none
};

// 定义DMA配置结构体实例
static dma_t usart_out_data_dma_rx = {
    .DMAx = USART_OUT_DATA_DMA,
    .DMAx_Channelx = USART_OUT_DATA_DMA_RX_CHANNEL,
    .dir = dir_peripheral_src,
    .buffer_size = USART_OUT_DATA_RX_BUF_SIZE,
    .peripheral_inc = peripheral_inc_dis,
    .memory_inc = memory_inc_en,
    .peripheral_data_size = peripheral_data_size_byte,
    .memory_data_size = memory_data_size_byte,
    .mode = mode_normal,
    .priority = priority_high,
    .m2m = m2m_dis,
    .peripheral_base_addr = 0,
    .memory_base_addr = 0 // 运行时配置为 usart_out_data_rx_buffer
};

void usart_out_data_init(uint32_t baudrate) {
    // 1. gpio config
    gpio_init(&usart_out_data_tx_gpio);
    gpio_init(&usart_out_data_rx_gpio);

    // 2. usart config
    
    #if IF_REMAP
    GPIO_PinRemapConfig(USART_REMAP, ENABLE); // 部分重映像
    #endif 

    usart_out_data.baudrate = baudrate; // 运行时配置波特率
    usart_init(&usart_out_data);

    // 3. 配置中断
    usart_set_irq(&usart_out_data, usart_it_idle, ENABLE, 1, 0);

    // 4. 配置DMA
    usart_out_data_dma_rx.peripheral_base_addr = (uint32_t)&(USART_OUT_DATA->DR);
    usart_out_data_dma_rx.memory_base_addr = (uint32_t)usart_out_data_state.usart_out_data_rx_buffer;
    usart_enable_dma(usart_out_data.usartx, USART_DMAReq_Rx);
    dma_init(&usart_out_data_dma_rx);

}


void usart_out_data_send_data(uint8_t *data, uint16_t len) {
    usart_send_buffer(usart_out_data.usartx, data, len);
}


void usart_out_data_recevie_data(uint8_t *data) {
    uint16_t data_len;
        if (usart_out_data_state.re_flag == 1 && usart_out_data_state.count > 0)
        {
            data_len = usart_out_data_state.count;
            memcpy(data, usart_out_data_state.usart_out_data_rx_buffer, data_len);
            usart_out_data_state.re_flag = 0; // 重置接收标志
            usart_out_data_state.count = 0; // 重置计数器
            memset(usart_out_data_state.usart_out_data_rx_buffer, 0, USART_OUT_DATA_RX_BUF_SIZE);
            // 重新启动DMA接收
            DMA_SetCurrDataCounter(usart_out_data_dma_rx.DMAx_Channelx, usart_out_data_dma_rx.buffer_size);
            DMA_Cmd(usart_out_data_dma_rx.DMAx_Channelx, ENABLE);
        } else {
            *data = 0; // 没有数据可读时返回0
        }
}



/******************************************************************************
 * 功  能： printf函数支持代码
 *         加入以下代码, 使用printf函数时, 不再需要选择use MicroLIB
 * 参  数：
 * 返回值：
 * 备  注：
 ******************************************************************************/
#pragma import(__use_no_semihosting)
struct __FILE
{
    int handle;
}; // 标准库需要的支持函数
FILE __stdout;                   // FILE 在stdio.h文件
void _sys_exit(int x) { x = x; } // 定义_sys_exit()以避免使用半主机模式

int fputc(int ch, FILE *f) // 重定向fputc函数，使printf的输出，由fputc输出到UART
{
    USART_SendData(USART_OUT_DATA, (uint8_t)ch);
    while (USART_GetFlagStatus(USART_OUT_DATA, USART_FLAG_TXE) == RESET)
        ;

    return ch;
}


