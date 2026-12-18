/**
 * system_control.h - Main application: ties sensors, LCD, servo and buzzer
 * together with a non-blocking scheduler based on HAL_GetTick().
 */
#ifndef SYSTEM_CONTROL_H
#define SYSTEM_CONTROL_H

#include "stm32f1xx_hal.h"

void System_Init(I2C_HandleTypeDef *hi2c, TIM_HandleTypeDef *htim_servo, uint32_t servo_channel);
void System_Run(void);   /* call repeatedly from while(1) */

#endif /* SYSTEM_CONTROL_H */
