#include "usart.h"
#include "bsp.h"
#include "dma.h"
#include "gpio.h"

sensor_state_t sensor_state = {
    .busy = 0,
    .re_flag = 0,
    .dis_flag = 0,
    .temp_flag = 0,
    .count = 0,
    .error_flag = 0,
    .sensor_dma_rx_buffer = {0}
};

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



dma_t sensor_dma_rx = {
    .DMAx = SENSOR_DMA,
    .DMAx_Channelx = SENSOR_DMA_RX_CHANNEL,
    .dir = dir_peripheral_src,
    .buffer_size = SENSOR_DMA_RX_BUFFER_SIZE,
    .peripheral_inc = peripheral_inc_dis,
    .memory_inc = memory_inc_en,
    .peripheral_data_size = peripheral_data_size_byte,
    .memory_data_size = memory_data_size_byte,
    .mode = mode_normal,
    .priority = priority_high,
    .m2m = m2m_dis,
    .peripheral_base_addr = 0,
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
    sensor_dma_rx.peripheral_base_addr = (uint32_t)&(SENSOR_USART->DR);
    sensor_dma_rx.memory_base_addr = (uint32_t)sensor_state.sensor_dma_rx_buffer;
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

void sensor_restart_rx(void) {
    sensor_state.count = 0;
    sensor_state.re_flag = 0;
    DMA_SetCurrDataCounter(sensor_dma_rx.DMAx_Channelx, sensor_dma_rx.buffer_size);
    DMA_Cmd(sensor_dma_rx.DMAx_Channelx, ENABLE);
}







