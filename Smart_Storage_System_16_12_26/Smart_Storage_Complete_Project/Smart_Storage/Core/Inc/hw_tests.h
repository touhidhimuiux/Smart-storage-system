/**
 * hw_tests.h - Phase 3 individual component tests.
 * Each test runs forever. Pick one with APP_MODE in main.c.
 */
#ifndef HW_TESTS_H
#define HW_TESTS_H

#include "stm32f1xx_hal.h"

void Test_I2CScan(I2C_HandleTypeDef *hi2c);   /* finds the LCD address */
void Test_LCD(I2C_HandleTypeDef *hi2c);
void Test_DHT11(I2C_HandleTypeDef *hi2c);
void Test_Ultrasonic(I2C_HandleTypeDef *hi2c); /* also used for calibration */
void Test_IR(I2C_HandleTypeDef *hi2c);
void Test_Servo(I2C_HandleTypeDef *hi2c, TIM_HandleTypeDef *htim, uint32_t ch);
void Test_Buzzer(void);

/* Self-test of every component: results on the LCD (PASS/FAIL per part),
 * by beeps (1 long = all OK, N short = N parts failed) and by the green LED. */
void Test_All(I2C_HandleTypeDef *hi2c, TIM_HandleTypeDef *htim, uint32_t ch);

#endif /* HW_TESTS_H */
