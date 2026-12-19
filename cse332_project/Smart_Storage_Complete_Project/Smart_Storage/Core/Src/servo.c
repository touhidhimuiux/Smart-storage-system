/**
 * servo.c - Servo driver for a normal 180 degree SG90 or a 360 degree
 *           continuous SG90 (select with SERVO_IS_360 in servo.h).
 */
#include "servo.h"

static TIM_HandleTypeDef *s_htim;
static uint32_t           s_channel;
static uint8_t            s_angle;

void Servo_SetPulseUs(uint16_t pulse_us)
{
    if (pulse_us < SERVO_MIN_PULSE_US) pulse_us = SERVO_MIN_PULSE_US;
    if (pulse_us > SERVO_MAX_PULSE_US) pulse_us = SERVO_MAX_PULSE_US;
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, pulse_us);
}

void Servo_Stop(void)
{
#if SERVO_IS_360
    Servo_SetPulseUs(SERVO360_STOP_US);
#endif
}

void Servo_Init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    s_htim = htim;
    s_channel = channel;
#if SERVO_IS_360
    /* Start standing still. We assume the lid is closed at power-up. */
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, SERVO360_STOP_US);
    s_angle = 0;
#endif
    HAL_TIM_PWM_Start(s_htim, s_channel);
}

void Servo_SetAngle(uint8_t degrees)
{
    if (degrees > 180) degrees = 180;

#if SERVO_IS_360
    /* A 360 servo cannot hold a position. To "move to an angle" we spin
     * toward it for (difference x ms-per-degree), then stop. */
    if (degrees == s_angle) {
        Servo_Stop();
        return;
    }

    uint8_t  forward = (degrees > s_angle);
    uint32_t diff    = forward ? (uint32_t)(degrees - s_angle)
                               : (uint32_t)(s_angle - degrees);
#if SERVO360_REVERSE
    forward = !forward;
#endif
    uint16_t pulse = forward ? (uint16_t)(SERVO360_STOP_US + SERVO360_SPEED_US)
                             : (uint16_t)(SERVO360_STOP_US - SERVO360_SPEED_US);

    Servo_SetPulseUs(pulse);
    HAL_Delay(diff * SERVO360_MS_PER_DEG);   /* turn for this long */
    Servo_Stop();
    s_angle = degrees;
#else
    s_angle = degrees;
    uint32_t pulse = SERVO_MIN_PULSE_US +
        ((uint32_t)degrees * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US)) / 180U;
    Servo_SetPulseUs((uint16_t)pulse);
#endif
}

uint8_t Servo_GetAngle(void)
{
    return s_angle;
}
