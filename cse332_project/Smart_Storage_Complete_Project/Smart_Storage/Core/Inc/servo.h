/**
 * servo.h - Servo control with TIM3 PWM (PA6, TIM3 CH1).
 *
 * Required CubeMX settings for TIM3:
 *   Channel 1 = PWM Generation CH1 (pin PA6)
 *   Prescaler = 71      (72 MHz / 72 = 1 MHz -> 1 tick = 1 us)
 *   Counter Period (ARR) = 19999   (20 ms -> 50 Hz)
 * With these settings the compare value equals the pulse width in us.
 *
 * Works with BOTH servo types:
 *   SERVO_IS_360 = 0 : normal SG90 180 degree (pulse = position)
 *   SERVO_IS_360 = 1 : SG90 360 degree continuous (pulse = speed).
 *                      Angles are made by spinning for a measured time,
 *                      then stopping. Calibrate the 3 values below.
 */
#ifndef SERVO_H
#define SERVO_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* ===== Which servo do you have? ===== */
#define SERVO_IS_360         1      /* 1 = 360 continuous, 0 = normal 180 */

/* ----- Normal 180 degree servo ----- */
#define SERVO_MIN_PULSE_US   500    /* pulse for 0 degrees */
#define SERVO_MAX_PULSE_US   2500   /* pulse for 180 degrees */

/* ----- 360 degree servo calibration ----- */
#define SERVO360_STOP_US     1500   /* pulse where it stands still (try 1480-1520) */
#define SERVO360_SPEED_US    200    /* speed: stop +/- this (bigger = faster) */
#define SERVO360_MS_PER_DEG  4      /* time to turn 1 degree (90 deg = 360 ms) */
#define SERVO360_REVERSE     0      /* set 1 if the lid opens the wrong way */

void    Servo_Init(TIM_HandleTypeDef *htim, uint32_t channel);
void    Servo_SetAngle(uint8_t degrees);       /* 0..180 */
void    Servo_SetPulseUs(uint16_t pulse_us);   /* for calibration */
void    Servo_Stop(void);                      /* 360: stop turning */
uint8_t Servo_GetAngle(void);

#endif /* SERVO_H */
