/**
 * ir_sensor.h - FC-51 IR obstacle sensor with software debounce.
 *
 * The FC-51 output is normally ACTIVE LOW (OUT = 0 when an object is seen,
 * and the module's green LED turns on). Turn the blue potentiometer to set
 * the detection distance (roughly 2-30 cm).
 */
#ifndef IR_SENSOR_H
#define IR_SENSOR_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define IR_DEBOUNCE_MS  40   /* signal must be stable this long to count */

void    IR_Init(GPIO_TypeDef *port, uint16_t pin, uint8_t active_low);
void    IR_Update(void);        /* call often (every loop) */
uint8_t IR_IsDetected(void);    /* debounced: 1 = object present */
uint8_t IR_RawDetected(void);   /* instant reading, no debounce */

#endif /* IR_SENSOR_H */
