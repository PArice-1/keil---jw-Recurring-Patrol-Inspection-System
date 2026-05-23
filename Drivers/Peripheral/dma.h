#ifndef __DMA_H
#define __DMA_H

#include "stm32f10x.h"
#include <stdint.h>

/*-------- enum definitions --------*/

// dma 数据传输方向 eunm
typedef enum {
    dir_peripheral_dest = 0,
    dir_peripheral_src = 1
} dma_dir_e;

// dma 外设地址递增模式 enum
typedef enum {
    peripheral_inc_en = 0,
    peripheral_inc_dis = 1
} dma_peripheral_inc_e;

// dma 内存地址递增模式 enum
typedef enum {
    memory_inc_en = 0,
    memory_inc_dis = 1
} dma_memory_inc_e;

// dma 外设数据宽度 enum
typedef enum {
    peripheral_data_size_byte = 0,
    peripheral_data_size_halfword = 1,
    peripheral_data_size_word = 2
} dma_peripheral_data_size_e;

// dma 内存数据宽度 enum
typedef enum {
    memory_data_size_byte = 0,
    memory_data_size_halfword = 1,
    memory_data_size_word = 2
} dma_memory_data_size_e;

// dma 模式 enum
typedef enum {
    mode_circular = 0,
    mode_normal = 1
} dma_mode_e;

// dma 优先级 enum
typedef enum {
    priority_very_high = 0,
    priority_high = 1,
    priority_medium = 2,
    priority_low = 3
} dma_priority_e;

// dma 内存到内存模式 enum
typedef enum {
    m2m_dis = 0,
    m2m_en = 1
} dma_m2m_e;

/*-------- struct definitions --------*/
typedef struct {
    DMA_TypeDef* DMAx;                    /*定义DMA外设*/
    DMA_Channel_TypeDef* DMAx_Channelx;   /*定义DMA通道*/
    uint32_t peripheral_base_addr;        /*外设基地址（指针宽度类型）*/
    uint32_t memory_base_addr;            /*内存基地址（指针宽度类型）*/
    dma_dir_e dir;
    uint32_t buffer_size;
    dma_peripheral_inc_e peripheral_inc;
    dma_memory_inc_e memory_inc;
    dma_peripheral_data_size_e peripheral_data_size;
    dma_memory_data_size_e memory_data_size;
    dma_mode_e mode;
    dma_priority_e priority;
    dma_m2m_e m2m;
} dma_t;

void dma_init(dma_t* dma);

#endif /* __DMA_H */
