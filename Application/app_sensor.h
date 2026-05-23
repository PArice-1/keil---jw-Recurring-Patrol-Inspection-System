#ifndef __APP_SENSOR_H
#define __APP_SENSOR_H

#include "stm32f10x.h"

extern uint16_t app_sensor_distance;
extern uint16_t app_sensor_temperature;

void app_sensor_init(uint32_t baudrate);
void app_sensor_service(void);
uint16_t app_sensor_get_distance(void);
uint16_t app_sensor_get_temperature(void);


#endif /* __APP_SENSOR_H */

