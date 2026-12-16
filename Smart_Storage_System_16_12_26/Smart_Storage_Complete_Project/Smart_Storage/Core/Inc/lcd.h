/**
 * lcd.h - 16x2 HD44780 LCD through a PCF8574 I2C backpack (4-bit mode).
 *
 * Common 7-bit addresses: 0x27 (PCF8574T) or 0x3F (PCF8574AT).
 * Use LCD_ScanAddress() to find yours. If the screen lights up but shows
 * nothing (or only black boxes), turn the blue contrast potentiometer on
 * the backpack.
 */
#ifndef LCD_H
#define LCD_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define LCD_COLS 16
#define LCD_ROWS 2

HAL_StatusTypeDef LCD_Init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);
uint8_t           LCD_ScanAddress(I2C_HandleTypeDef *hi2c);  /* 0 = none found */

/* Robust start-up: tries the preferred address (0 = auto), scans for the LCD,
 * and if nothing answers, unlocks a stuck I2C bus and retries (3 attempts).
 * Returns the 7-bit address found, or 0 if no LCD answered. */
uint8_t           LCD_Begin(I2C_HandleTypeDef *hi2c, uint8_t preferred_addr);

/* Frees an I2C1 bus stuck after a loose wire or power glitch
 * (9 clock pulses on PB6/SCL + STOP, then a peripheral reset). */
void              LCD_I2C_BusRecover(I2C_HandleTypeDef *hi2c);

void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);
void LCD_PrintLine(uint8_t row, const char *str);  /* writes a full row, padded with spaces */
void LCD_Backlight(uint8_t on);

#endif /* LCD_H */
