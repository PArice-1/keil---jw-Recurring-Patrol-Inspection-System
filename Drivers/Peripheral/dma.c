#include "dma.h"

/*---------------- 内部工具函数 ----------------*/
static uint32_t _dma_get_pher_data_size(dma_peripheral_data_size_e size)
{
    static const uint32_t size_map[] = {
        [peripheral_data_size_byte] = DMA_PeripheralDataSize_Byte,
        [peripheral_data_size_halfword] = DMA_PeripheralDataSize_HalfWord,
        [peripheral_data_size_word] = DMA_PeripheralDataSize_Word
    };
    return size_map[size];
}

static uint32_t _dma_get_mem_data_size(dma_memory_data_size_e size)
{
    static const uint32_t size_map[] = {
        [memory_data_size_byte] = DMA_MemoryDataSize_Byte,
        [memory_data_size_halfword] = DMA_MemoryDataSize_HalfWord,
        [memory_data_size_word] = DMA_MemoryDataSize_Word
    };
    return size_map[size];
}

static uint32_t _dma_get_proiority(dma_priority_e priority)
{
    static const uint32_t priority_map[] = {
        [priority_very_high] = DMA_Priority_VeryHigh,
        [priority_high] = DMA_Priority_High,
        [priority_medium] = DMA_Priority_Medium,
        [priority_low] = DMA_Priority_Low
    };
    return priority_map[priority];
}

static void _dma_rcc_config(DMA_TypeDef* DMAx)
{
    if (DMAx == DMA1) {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
    } else if (DMAx == DMA2) {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);
    }
}

/*---------------- dma interface ----------------*/

// dma 初始化函数
void dma_init(dma_t* dma)
{
    // rcc config
    _dma_rcc_config(dma->DMAx);

    DMA_InitTypeDef init_def;
    init_def.DMA_PeripheralBaseAddr = (uint32_t)(dma->peripheral_base_addr);
    init_def.DMA_MemoryBaseAddr = (uint32_t)(dma->memory_base_addr);
    init_def.DMA_DIR = (dma->dir == dir_peripheral_dest) ? DMA_DIR_PeripheralDST : DMA_DIR_PeripheralSRC;
    init_def.DMA_BufferSize = dma->buffer_size;
    init_def.DMA_PeripheralInc = (dma->peripheral_inc == peripheral_inc_en) ? DMA_PeripheralInc_Enable : DMA_PeripheralInc_Disable;
    init_def.DMA_MemoryInc = (dma->memory_inc == memory_inc_en) ? DMA_MemoryInc_Enable : DMA_MemoryInc_Disable;
    init_def.DMA_PeripheralDataSize = _dma_get_pher_data_size(dma->peripheral_data_size);
    init_def.DMA_MemoryDataSize = _dma_get_mem_data_size(dma->memory_data_size);
    init_def.DMA_Mode = (dma->mode == mode_circular) ? DMA_Mode_Circular : DMA_Mode_Normal;
    init_def.DMA_Priority = _dma_get_proiority(dma->priority);
    init_def.DMA_M2M = (dma->m2m == m2m_en) ? DMA_M2M_Enable : DMA_M2M_Disable;
    DMA_Init(dma->DMAx_Channelx, &init_def);

    DMA_Cmd(dma->DMAx_Channelx, ENABLE);
}
