/**
 * servo.c - SG90 servo driver.
 */
#include "servo.h"

static TIM_HandleTypeDef *s_htim;
static uint32_t           s_channel;
static uint8_t            s_angle;

void Servo_Init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    s_htim = htim;
    s_channel = channel;
    HAL_TIM_PWM_Start(s_htim, s_channel);
}

void Servo_SetPulseUs(uint16_t pulse_us)
{
    if (pulse_us < SERVO_MIN_PULSE_US) pulse_us = SERVO_MIN_PULSE_US;
    if (pulse_us > SERVO_MAX_PULSE_US) pulse_us = SERVO_MAX_PULSE_US;
    __HAL_TIM_SET_COMPARE(s_htim, s_channel, pulse_us);
}

void Servo_SetAngle(uint8_t degrees)
{
    if (degrees > 180) degrees = 180;
    s_angle = degrees;
    uint32_t pulse = SERVO_MIN_PULSE_US +
        ((uint32_t)degrees * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US)) / 180U;
    Servo_SetPulseUs((uint16_t)pulse);
}

uint8_t Servo_GetAngle(void)
{
    return s_angle;
}
