/**
 * servo.h - SG90 servo control with TIM3 PWM.
 *
 * Required CubeMX settings for TIM3:
 *   Channel 1 = PWM Generation CH1 (pin PA6)
 *   Prescaler = 71      (72 MHz / 72 = 1 MHz -> 1 tick = 1 us)
 *   Counter Period (ARR) = 19999   (20 ms -> 50 Hz)
 * With these settings the compare value equals the pulse width in us.
 *
 * Power the servo from an external 5V supply, NOT from the Blue Pill.
 */
#ifndef SERVO_H
#define SERVO_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* Calibrate these for your own SG90 (some units only like 600-2400 us) */
#define SERVO_MIN_PULSE_US   500    /* pulse for 0 degrees */
#define SERVO_MAX_PULSE_US   2500   /* pulse for 180 degrees */

void    Servo_Init(TIM_HandleTypeDef *htim, uint32_t channel);
void    Servo_SetAngle(uint8_t degrees);       /* 0..180 */
void    Servo_SetPulseUs(uint16_t pulse_us);   /* for calibration */
uint8_t Servo_GetAngle(void);

#endif /* SERVO_H */
