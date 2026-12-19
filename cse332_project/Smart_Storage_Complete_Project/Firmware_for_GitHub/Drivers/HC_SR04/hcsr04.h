/**
 * hcsr04.h - HC-SR04 ultrasonic distance sensor driver.
 *
 * WIRING WARNING: ECHO outputs 5V. PA2 is NOT 5V tolerant.
 *   ECHO -> 1k -> PA2,  PA2 -> 2k -> GND   (gives ~3.3V)
 */
#ifndef HCSR04_H
#define HCSR04_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef enum {
    HCSR04_OK = 0,
    HCSR04_ERR_ECHO_STUCK,   /* ECHO already HIGH before triggering (wiring?) */
    HCSR04_ERR_NO_ECHO,      /* ECHO never went HIGH (sensor not powered/connected) */
    HCSR04_ERR_OUT_OF_RANGE  /* no reflection within ~5 m */
} HCSR04_Status;

void          HCSR04_Init(GPIO_TypeDef *trig_port, uint16_t trig_pin,
                          GPIO_TypeDef *echo_port, uint16_t echo_pin);

/* One measurement, distance in millimetres (integer, avoids float printf). */
HCSR04_Status HCSR04_ReadMm(uint32_t *mm);

/* Median of HCSR04_SAMPLES measurements. Blocks for about 60 ms per sample. */
HCSR04_Status HCSR04_ReadFilteredMm(uint32_t *mm);

#define HCSR04_SAMPLES        3
#define HCSR04_SAMPLE_GAP_MS  60   /* datasheet: at least 60 ms between pings */

#endif /* HCSR04_H */
