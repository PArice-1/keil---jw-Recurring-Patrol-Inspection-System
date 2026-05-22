#ifndef __CRC_H
#define __CRC_H

#include "stm32f10x.h"

uint16_t CRC16(const uint8_t *buf, uint16_t len);

#endif /* __CRC_H */