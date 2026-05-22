#include "usart.h"
#include "bsp.h"
#include "dma.h"
#include "gpio.h"

uint16_t received_len = 0; // 接收数据长度，供外部访问
uint8_t re_flag = 0; // 接收完成标志，供外部访问

gpio_t sensor_tx_gpio = {
    .port = SENSOR_GPIO_TX_PORT,
    .pin = SENSOR_GPIO_TX_PIN,
    .mode = GPIO_AF_PP,
    .speed = SPEED_50M
};
gpio_t sensor_rx_gpio = {
    .port = SENSOR_GPIO_RX_PORT,
    .pin = SENSOR_GPIO_RX_PIN,
    .mode = GPIO_IN_FLOAT,
    .speed = SPEED_50M
};
gpio_t sensor_rs485_en_gpio = {
    .port = SENSOR_RS485_EN_PORT,
    .pin = SENSOR_RS485_EN_PIN,
    .mode = GPIO_OUT_PP,
    .speed = SPEED_50M
};
usart_t sensor_usart = {
    .usartx = SENSOR_USART,
    .baudrate = SENSOR_BAUDRATE, // 运行时配置
    .word_length = word_length_8b,
    .stop_bits = stop_bits_1,
    .parity = parity_no,
    .mode = mode_rx_tx,
    .hardware_flow_control = hardware_flow_control_none
};


uint8_t sensor_dma_rx_buffer[SENSOR_DMA_RX_BUFFER_SIZE];

dma_t sensor_dma_rx = {
    .DMAx = SENSOR_DMA,
    .DMAy_Channelx = SENSOR_DMA_RX_CHANNEL,
    .dir = dir_peripheral_src,
    .buffer_size = SENSOR_DMA_RX_BUFFER_SIZE,
    .peripheral_inc = peripheral_inc_dis,
    .memory_inc = memory_inc_en,
    .peripheral_data_size = peripheral_data_size_byte,
    .memory_data_size = memory_data_size_byte,
    .mode = mode_normal,
    .priority = priority_high,
    .m2m = m2m_dis,
    .peripheral_base_addr = (uint32_t)&(SENSOR_USART->DR),
    .memory_base_addr = 0 // 运行时配置为 sensor_dma_rx_buffer
};

void sensor_init(uint32_t baudrate) {
    // 1. gpio config
    gpio_init(&sensor_tx_gpio);
    gpio_init(&sensor_rx_gpio);
    gpio_init(&sensor_rs485_en_gpio);

    // 2. usart config
    sensor_usart.baudrate = baudrate;
    usart_init(&sensor_usart);

    // 3. 配置中断
    usart_set_irq(&sensor_usart, usart_it_idle, ENABLE, 1, 0);

    // 4. 配置DMA
    sensor_dma_rx.memory_base_addr = (uint32_t)sensor_dma_rx_buffer;
    usart_enable_dma(sensor_usart.usartx, USART_DMAReq_Rx);
    dma_init(&sensor_dma_rx);

    // 5. 初始时设置为接收模式（RS485）
    SENSOR_RS485_RX_EN();
}


void sensor_send_data(uint8_t *data, uint16_t len) {
    SENSOR_RS485_TX_EN(); // 切换到发送模式
    usart_send_buffer(sensor_usart.usartx, data, len);
    SENSOR_RS485_RX_EN(); // 切换回接收模式
}







