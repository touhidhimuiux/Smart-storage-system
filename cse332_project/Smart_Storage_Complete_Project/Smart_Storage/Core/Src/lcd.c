/**
 * lcd.c - HD44780 via PCF8574.
 *
 * PCF8574 bit mapping used by almost every blue "LCD1602 I2C" backpack:
 *   P0 = RS, P1 = RW, P2 = EN, P3 = Backlight, P4..P7 = D4..D7
 */
#include "lcd.h"
#include <string.h>

#define LCD_RS  0x01
#define LCD_RW  0x02
#define LCD_EN  0x04
#define LCD_BL  0x08

static I2C_HandleTypeDef *s_hi2c;
static uint8_t s_addr;               /* 8-bit HAL address (7-bit << 1) */
static uint8_t s_backlight = LCD_BL;

static void write_nibble(uint8_t nibble_high, uint8_t rs)
{
    uint8_t data = (nibble_high & 0xF0) | s_backlight | (rs ? LCD_RS : 0);
    uint8_t buf[2] = { (uint8_t)(data | LCD_EN), data };   /* EN high, then low = latch */
    HAL_I2C_Master_Transmit(s_hi2c, s_addr, buf, 2, 10);
}

static void write_byte(uint8_t value, uint8_t rs)
{
    write_nibble(value & 0xF0, rs);
    write_nibble((uint8_t)(value << 4), rs);
}

static void lcd_cmd(uint8_t cmd)
{
    write_byte(cmd, 0);
    if (cmd == 0x01 || cmd == 0x02) HAL_Delay(2);   /* clear/home are slow */
}

static void lcd_data(uint8_t ch)
{
    write_byte(ch, 1);
}

uint8_t LCD_ScanAddress(I2C_HandleTypeDef *hi2c)
{
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(a << 1), 2, 5) == HAL_OK) {
            return a;
        }
    }
    return 0;
}

HAL_StatusTypeDef LCD_Init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    s_hi2c = hi2c;
    s_addr = (uint8_t)(addr_7bit << 1);

    if (HAL_I2C_IsDeviceReady(s_hi2c, s_addr, 3, 10) != HAL_OK) {
        return HAL_ERROR;
    }

    HAL_Delay(50);                       /* LCD power-up time */

    /* Reset sequence to force 4-bit mode (HD44780 datasheet, Fig. 24) */
    write_nibble(0x30, 0); HAL_Delay(5);
    write_nibble(0x30, 0); HAL_Delay(1);
    write_nibble(0x30, 0); HAL_Delay(1);
    write_nibble(0x20, 0); HAL_Delay(1);

    lcd_cmd(0x28);   /* 4-bit, 2 lines, 5x8 font */
    lcd_cmd(0x08);   /* display off */
    lcd_cmd(0x01);   /* clear */
    lcd_cmd(0x06);   /* cursor moves right, no shift */
    lcd_cmd(0x0C);   /* display on, cursor off, blink off */
    return HAL_OK;
}

void LCD_Clear(void)
{
    lcd_cmd(0x01);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    static const uint8_t row_offset[2] = { 0x00, 0x40 };
    if (row >= LCD_ROWS) row = LCD_ROWS - 1;
    if (col >= LCD_COLS) col = LCD_COLS - 1;
    lcd_cmd((uint8_t)(0x80 | (row_offset[row] + col)));
}

void LCD_Print(const char *str)
{
    while (*str) lcd_data((uint8_t)*str++);
}

void LCD_PrintLine(uint8_t row, const char *str)
{
    /* Overwrite the whole row instead of clearing: no flicker */
    char line[LCD_COLS + 1];
    size_t len = strlen(str);
    if (len > LCD_COLS) len = LCD_COLS;
    memset(line, ' ', LCD_COLS);
    memcpy(line, str, len);
    line[LCD_COLS] = '\0';

    LCD_SetCursor(row, 0);
    LCD_Print(line);
}

void LCD_Backlight(uint8_t on)
{
    s_backlight = on ? LCD_BL : 0;
    uint8_t data = s_backlight;
    HAL_I2C_Master_Transmit(s_hi2c, s_addr, &data, 1, 10);
}
