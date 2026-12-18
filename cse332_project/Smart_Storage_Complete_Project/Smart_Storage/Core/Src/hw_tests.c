/**
 * hw_tests.c - Test each part on its own before integrating (Phase 3).
 *
 * The LCD is used to show results, so get Test_I2CScan and Test_LCD
 * working first. The on-board LED (PC13) blinks in every test so you can
 * see the program is running even if the LCD is not.
 */
#include "hw_tests.h"
#include "app_config.h"
#include "delay_us.h"
#include "dht11.h"
#include "hcsr04.h"
#include "ir_sensor.h"
#include "servo.h"
#include "lcd.h"
#include "buzzer.h"
#include <stdio.h>

static void blink(void)
{
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
}

static uint8_t lcd_start(I2C_HandleTypeDef *hi2c, const char *title)
{
    uint8_t addr = LCD_I2C_ADDR ? LCD_I2C_ADDR : LCD_ScanAddress(hi2c);
    if (LCD_Init(hi2c, addr) != HAL_OK) {
        addr = LCD_ScanAddress(hi2c);
        if (addr == 0 || LCD_Init(hi2c, addr) != HAL_OK) return 0;
    }
    LCD_PrintLine(0, title);
    LCD_PrintLine(1, "");
    return 1;
}

/* ---- I2C scan: LED blinks fast = found, slow = nothing found ---- */
void Test_I2CScan(I2C_HandleTypeDef *hi2c)
{
    uint8_t addr = LCD_ScanAddress(hi2c);
    char l[17];
    if (addr && LCD_Init(hi2c, addr) == HAL_OK) {
        snprintf(l, sizeof l, "I2C ADDR: 0x%02X", addr);
        LCD_PrintLine(0, "I2C SCAN OK");
        LCD_PrintLine(1, l);
    }
    /* Put a breakpoint here in the debugger and read 'addr' if the LCD is blank */
    for (;;) { blink(); HAL_Delay(addr ? 100 : 1000); }
}

void Test_LCD(I2C_HandleTypeDef *hi2c)
{
    if (!lcd_start(hi2c, "SMART STORAGE")) {
        for (;;) { blink(); HAL_Delay(1000); }   /* slow blink = LCD not found */
    }
    LCD_PrintLine(1, "INITIALIZING...");
    HAL_Delay(2000);

    uint32_t n = 0;
    char l[17];
    for (;;) {
        snprintf(l, sizeof l, "COUNT: %lu", (unsigned long)n++);
        LCD_PrintLine(1, l);
        blink();
        HAL_Delay(500);
    }
}

void Test_DHT11(I2C_HandleTypeDef *hi2c)
{
    DelayUs_Init();
    DHT11_Init(DHT11_PORT, DHT11_PIN);
    lcd_start(hi2c, "DHT11 TEST");
    HAL_Delay(1500);                         /* sensor warm-up */

    char l1[17], l2[17];
    for (;;) {
        DHT11_Data d;
        DHT11_Status st = DHT11_Read(&d);
        if (st == DHT11_OK) {
            snprintf(l1, sizeof l1, "TEMP: %u C", (unsigned)d.temperature);
            snprintf(l2, sizeof l2, "HUM: %u%%", (unsigned)d.humidity);
        } else {
            snprintf(l1, sizeof l1, "DHT11 ERROR");
            snprintf(l2, sizeof l2, "%s",
                     st == DHT11_ERR_NO_RESPONSE ? "NO RESPONSE" :
                     st == DHT11_ERR_TIMEOUT     ? "TIMEOUT" : "CHECKSUM");
        }
        LCD_PrintLine(0, l1);
        LCD_PrintLine(1, l2);
        blink();
        HAL_Delay(2000);
    }
}

void Test_Ultrasonic(I2C_HandleTypeDef *hi2c)
{
    DelayUs_Init();
    HCSR04_Init(US_TRIG_PORT, US_TRIG_PIN, US_ECHO_PORT, US_ECHO_PIN);
    lcd_start(hi2c, "HC-SR04 TEST");

    char l[17];
    for (;;) {
        uint32_t mm;
        HCSR04_Status st = HCSR04_ReadFilteredMm(&mm);
        if (st == HCSR04_OK) {
            /* Write these numbers down for STORAGE_EMPTY_MM / STORAGE_FULL_MM */
            snprintf(l, sizeof l, "DIST: %lu.%lu cm", (unsigned long)(mm / 10), (unsigned long)(mm % 10));
        } else {
            snprintf(l, sizeof l, "ERR: %s",
                     st == HCSR04_ERR_NO_ECHO ? "NO ECHO" :
                     st == HCSR04_ERR_ECHO_STUCK ? "ECHO HIGH" : "OUT RANGE");
        }
        LCD_PrintLine(1, l);
        blink();
        HAL_Delay(200);
    }
}

void Test_IR(I2C_HandleTypeDef *hi2c)
{
    IR_Init(IR_PORT, IR_PIN, IR_ACTIVE_LOW);
    lcd_start(hi2c, "OBJECT SENSOR");
    for (;;) {
        IR_Update();
        LCD_PrintLine(1, IR_IsDetected() ? "STATUS: DETECTED" : "STATUS: CLEAR");
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, IR_IsDetected() ? GPIO_PIN_RESET : GPIO_PIN_SET);
        HAL_Delay(20);
    }
}

void Test_Servo(I2C_HandleTypeDef *hi2c, TIM_HandleTypeDef *htim, uint32_t ch)
{
    Servo_Init(htim, ch);
    lcd_start(hi2c, "SERVO TEST");
    char l[17];
    for (;;) {
        Servo_SetAngle(LID_CLOSED_ANGLE);
        snprintf(l, sizeof l, "CLOSED %u deg", (unsigned)LID_CLOSED_ANGLE);
        LCD_PrintLine(1, l);
        blink();
        HAL_Delay(2000);

        Servo_SetAngle(LID_OPEN_ANGLE);
        snprintf(l, sizeof l, "OPEN %u deg", (unsigned)LID_OPEN_ANGLE);
        LCD_PrintLine(1, l);
        blink();
        HAL_Delay(2000);
    }
}

void Test_Buzzer(void)
{
    Buzzer_Init(BUZZER_PORT, BUZZER_PIN, BUZZER_ACTIVE_HIGH);
    for (;;) {
        Buzzer_On();  blink(); HAL_Delay(300);
        Buzzer_Off(); blink(); HAL_Delay(1000);
    }
}
