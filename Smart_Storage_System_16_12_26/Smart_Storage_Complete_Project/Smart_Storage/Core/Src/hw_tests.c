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
    if (LCD_Begin(hi2c, LCD_I2C_ADDR) == 0) return 0;   /* with bus recovery + retries */
    LCD_PrintLine(0, title);
    LCD_PrintLine(1, "");
    return 1;
}

/* ---- I2C scan: LED blinks fast = found, slow = nothing found ---- */
void Test_I2CScan(I2C_HandleTypeDef *hi2c)
{
    uint8_t addr = LCD_Begin(hi2c, 0);                  /* 0 = scan all addresses */
    char l[17];
    if (addr) {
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

/* ================================================================== */
/* Self-test: checks every component, then shows live results         */
/* ================================================================== */
static void beep_ms(uint32_t on_ms, uint32_t off_ms)
{
    Buzzer_On();  HAL_Delay(on_ms);
    Buzzer_Off(); HAL_Delay(off_ms);
}

void Test_All(I2C_HandleTypeDef *hi2c, TIM_HandleTypeDef *htim, uint32_t ch)
{
    /* 1. Start every driver */
    DelayUs_Init();
    Buzzer_Init(BUZZER_PORT, BUZZER_PIN, BUZZER_ACTIVE_HIGH);
    IR_Init(IR_PORT, IR_PIN, IR_ACTIVE_LOW);
    DHT11_Init(DHT11_PORT, DHT11_PIN);
    HCSR04_Init(US_TRIG_PORT, US_TRIG_PIN, US_ECHO_PORT, US_ECHO_PIN);
    Servo_Init(htim, ch);

    /* 2. LCD */
    uint8_t lcd_addr = LCD_Begin(hi2c, LCD_I2C_ADDR);
    if (lcd_addr) {
        LCD_PrintLine(0, "SELF TEST");
        LCD_PrintLine(1, "RUNNING...");
    }

    /* 3. Buzzer: one short beep (you should hear it) */
    beep_ms(150, 300);

    /* 4. Servo: closed -> open -> closed (you should see it move) */
    Servo_SetAngle(LID_CLOSED_ANGLE); HAL_Delay(600);
    Servo_SetAngle(LID_OPEN_ANGLE);   HAL_Delay(800);
    Servo_SetAngle(LID_CLOSED_ANGLE); HAL_Delay(800);

    /* 5. DHT11 (needs about 1 s after power-up; up to 3 tries) */
    DHT11_Data d = {0};
    uint8_t dht_ok = 0;
    for (uint8_t i = 0; i < 3 && !dht_ok; i++) {
        dht_ok = (DHT11_Read(&d) == DHT11_OK);
        if (!dht_ok) HAL_Delay(1100);
    }

    /* 6. HC-SR04 */
    uint32_t mm = 0;
    uint8_t us_ok = (HCSR04_ReadFilteredMm(&mm) == HCSR04_OK);

    /* 7. Result by sound: 1 long beep = all OK, N short beeps = N parts failed */
    uint8_t fails = (uint8_t)((lcd_addr == 0) + (dht_ok == 0) + (us_ok == 0));
    HAL_Delay(300);
    if (fails == 0) {
        beep_ms(800, 200);
    } else {
        for (uint8_t i = 0; i < fails; i++) beep_ms(200, 250);
    }

    /* 8. Live results: 5 pages, 2.5 s each; sensors re-read every 2 s */
    char l1[17], l2[17];
    uint8_t  page = 0;
    uint32_t t_page = HAL_GetTick(), t_draw = 0, t_read = HAL_GetTick(), t_led = HAL_GetTick();

    for (;;) {
        uint32_t now = HAL_GetTick();
        IR_Update();

        if (now - t_read >= 2000) {
            t_read = now;
            DHT11_Data nd;
            dht_ok = (DHT11_Read(&nd) == DHT11_OK);
            if (dht_ok) d = nd;
            us_ok = (HCSR04_ReadFilteredMm(&mm) == HCSR04_OK);
            now = HAL_GetTick();
        }

        if (lcd_addr) {
            if (now - t_page >= 2500) { t_page = now; page = (uint8_t)((page + 1) % 5); t_draw = 0; }
            if (now - t_draw >= 300) {
                t_draw = now;
                switch (page) {
                case 0:
                    snprintf(l1, sizeof l1, "LCD OK ADDR 0x%02X", lcd_addr);
                    snprintf(l2, sizeof l2, "BUZZ+SERVO DONE");
                    break;
                case 1:
                    if (dht_ok) {
                        snprintf(l1, sizeof l1, "DHT11: OK");
                        snprintf(l2, sizeof l2, "T:%uC  H:%u%%", (unsigned)d.temperature, (unsigned)d.humidity);
                    } else {
                        snprintf(l1, sizeof l1, "DHT11: FAIL");
                        snprintf(l2, sizeof l2, "CHECK A0 WIRING");
                    }
                    break;
                case 2:
                    if (us_ok) {
                        snprintf(l1, sizeof l1, "HC-SR04: OK");
                        snprintf(l2, sizeof l2, "DIST: %lu.%lu cm", (unsigned long)(mm / 10), (unsigned long)(mm % 10));
                    } else {
                        snprintf(l1, sizeof l1, "HC-SR04: FAIL");
                        snprintf(l2, sizeof l2, "CHECK A1/A2");
                    }
                    break;
                case 3:
                    snprintf(l1, sizeof l1, "FC-51 IR (A3)");
                    snprintf(l2, sizeof l2, "%s", IR_IsDetected() ? "STATUS: DETECTED" : "STATUS: CLEAR");
                    break;
                default:
                    if (dht_ok && us_ok) {
                        snprintf(l1, sizeof l1, "SELF TEST: PASS");
                        snprintf(l2, sizeof l2, "ALL SENSORS OK");
                    } else {
                        snprintf(l1, sizeof l1, "SELF TEST: FAIL");
                        snprintf(l2, sizeof l2, "%s%s", dht_ok ? "" : "DHT11 ", us_ok ? "" : "HC-SR04");
                    }
                    break;
                }
                LCD_PrintLine(0, l1);
                LCD_PrintLine(1, l2);
            }
        }

        /* Green LED: slow = LCD OK, fast = LCD not found */
        if (now - t_led >= (lcd_addr ? 500U : 100U)) { t_led = now; blink(); }
        HAL_Delay(10);
    }
}
