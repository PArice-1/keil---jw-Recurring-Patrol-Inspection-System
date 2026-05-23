#include "usart.h"

// 停止位映射
static uint16_t _get_stop_bits(stop_bits_e stop_bits)
{
    static const uint16_t stop_bits_map[] = {
        [stop_bits_1]     = USART_StopBits_1,
        [stop_bits_0_5]   = USART_StopBits_0_5,
        [stop_bits_2]     = USART_StopBits_2,
        [stop_bits_1_5]   = USART_StopBits_1_5
    };
    return stop_bits_map[stop_bits];
}

// 校验位映射
static uint16_t _get_parity(parity_e parity)
{
    static const uint16_t parity_map[] = {
        [parity_no]   = USART_Parity_No,
        [parity_even] = USART_Parity_Even,
        [parity_odd]  = USART_Parity_Odd
    };
    return parity_map[parity];
}

// 硬件流控映射
static uint16_t _get_hw_flow(hardware_flow_control_e hfc)
{
    static const uint16_t hfc_map[] = {
        [hardware_flow_control_none]    = USART_HardwareFlowControl_None,
        [hardware_flow_control_rts]     = USART_HardwareFlowControl_RTS,
        [hardware_flow_control_cts]     = USART_HardwareFlowControl_CTS,
        [hardware_flow_control_rts_cts] = USART_HardwareFlowControl_RTS_CTS
    };
    return hfc_map[hfc];
}

// 中断标志映射
static uint16_t _get_it_mask(usart_it_e usart_it)
{
    static const uint16_t it_map[] = {
        [usart_it_pe]    = USART_IT_PE,
        [usart_it_txe]   = USART_IT_TXE,
        [usart_it_tce]   = USART_IT_TC,
        [usart_it_rxne]  = USART_IT_RXNE,
        [usart_it_idle]  = USART_IT_IDLE,
        [usart_it_lbd]   = USART_IT_LBD,
        [usart_it_cts]   = USART_IT_CTS
    };
    return it_map[usart_it];
}

// 使能/关闭串口时钟
static void _rcc_usart_clk(USART_TypeDef *usartx, FunctionalState state)
{
    if(usartx == USART1)
    {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, state);
    }
    else if(usartx == USART2)
    {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, state);
    }
    else if(usartx == USART3)
    {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, state);
    }
}

// 串口参数底层配置
static void _usart_param_config(usart_t *usart)
{
    USART_InitTypeDef init_def;
    init_def.USART_BaudRate            = usart->baudrate;
    init_def.USART_WordLength          = usart->word_length ? USART_WordLength_9b : USART_WordLength_8b;
    init_def.USART_StopBits            = _get_stop_bits(usart->stop_bits);
    init_def.USART_Parity              = _get_parity(usart->parity);
    init_def.USART_Mode                 = usart->mode;
    init_def.USART_HardwareFlowControl = _get_hw_flow(usart->hardware_flow_control);
    USART_Init(usart->usartx, &init_def);
}

// 串口初始化总入口
void usart_init(usart_t *usart)
{
    _rcc_usart_clk(usart->usartx, ENABLE);
    _usart_param_config(usart);
    USART_Cmd(usart->usartx, ENABLE);
}

// 配置串口中断：开启/关闭指定中断 + 设置NVIC优先级
void usart_set_irq(usart_t *usart, usart_it_e usart_it, FunctionalState state, uint8_t pre_prio, uint8_t sub_prio)
{
    // 使能/关闭串口内部中断位
    USART_ITConfig(usart->usartx, _get_it_mask(usart_it), state);

    NVIC_InitTypeDef nvic_def;
    if(usart->usartx == USART1)
        nvic_def.NVIC_IRQChannel = USART1_IRQn;
    else if(usart->usartx == USART2)
        nvic_def.NVIC_IRQChannel = USART2_IRQn;
    else if(usart->usartx == USART3)
        nvic_def.NVIC_IRQChannel = USART3_IRQn;
    else
        return;

    nvic_def.NVIC_IRQChannelPreemptionPriority = pre_prio;
    nvic_def.NVIC_IRQChannelSubPriority        = sub_prio;
    nvic_def.NVIC_IRQChannelCmd                = ENABLE; // 中断通道固定开启
    NVIC_Init(&nvic_def);
}

// 发送单个字节（阻塞）
void usart_send_data(USART_TypeDef *usartx, uint16_t data)
{
    USART_SendData(usartx, data);
    while(USART_GetFlagStatus(usartx, USART_FLAG_TC) == RESET);
}

// 批量发送缓冲区（阻塞）
void usart_send_buffer(USART_TypeDef *usartx, uint8_t *buf, uint16_t len)
{
    uint16_t i;
    for (i = 0; i < len; i++)
    {
        usart_send_data(usartx, buf[i]);
    }
}

// 阻塞接收单个数据
void usart_receive_data(USART_TypeDef *usartx, uint16_t *data)
{
    while(USART_GetFlagStatus(usartx, USART_FLAG_RXNE) == RESET);
    *data = USART_ReceiveData(usartx);
}

// 开启DMA
void usart_enable_dma(USART_TypeDef *usartx, uint16_t dma_req)
{
    USART_DMACmd(usartx, dma_req, ENABLE);
}
