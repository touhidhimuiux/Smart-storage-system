/**
 * delay_us.h - Microsecond timing using TIM4 as a free-running 1 MHz counter.
 *
 * TIM4 is configured directly in DelayUs_Init(), so you do NOT need to
 * enable TIM4 in CubeMX. TIM4 uses no pins in this mode.
 */
#ifndef DELAY_US_H
#define DELAY_US_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

void DelayUs_Init(void);
void DelayUs(uint16_t us);

/* Current counter value in microseconds (wraps every 65.536 ms).
 * Use (uint16_t)(Micros16() - start) to get elapsed time safely. */
static inline uint16_t Micros16(void)
{
    return (uint16_t)TIM4->CNT;
}

#endif /* DELAY_US_H */
