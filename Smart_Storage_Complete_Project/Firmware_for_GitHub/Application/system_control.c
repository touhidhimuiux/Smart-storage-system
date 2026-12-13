/**
 * system_control.c - Smart Storage application logic.
 *
 * Loop tasks (none of them block for long):
 *   every loop       : IR debounce, lid state machine, buzzer pattern
 *   DHT_PERIOD_MS    : read temperature & humidity
 *   US_PERIOD_MS     : read distance, update inventory %
 *   LCD_REFRESH_MS   : redraw the current screen
 *   LCD_SCREEN_MS    : switch to the next screen
 *   ALERT_REPEAT_MS  : beep if a warning is active
 */
#include "system_control.h"
#include "app_config.h"
#include "inventory.h"
#include "delay_us.h"
#include "dht11.h"
#include "hcsr04.h"
#include "ir_sensor.h"
#include "servo.h"
#include "lcd.h"
#include "buzzer.h"
#include <stdio.h>

/* ---------- state ---------- */
typedef enum { LID_CLOSED = 0, LID_OPEN } LidState;

typedef enum {
    ALERT_NONE = 0,
    ALERT_SENSOR_ERROR,
    ALERT_HIGH_TEMP,
    ALERT_HIGH_HUM,
    ALERT_LOW_STOCK
} AlertType;

static DHT11_Data s_env;
static uint8_t    s_env_valid = 0;
static uint8_t    s_dht_fail = 0;

static uint32_t   s_distance_mm = 0;
static uint8_t    s_us_valid = 0;
static uint8_t    s_us_fail = 0;

static LidState   s_lid = LID_CLOSED;
static uint32_t   s_last_seen = 0;

static uint8_t    s_lcd_ok = 0;
static uint8_t    s_screen = 0;

static uint32_t   t_dht, t_us, t_lcd, t_screen, t_alert;

/* ---------- beep patterns (ms: on, off, on, ...) ---------- */
static const uint16_t BEEP_ENV[]    = { 100, 100, 100, 100, 100 };   /* 3 fast */
static const uint16_t BEEP_STOCK[]  = { 600 };                       /* 1 long */
static const uint16_t BEEP_ERROR[]  = { 300, 200, 300 };             /* 2 medium */
static const uint16_t BEEP_OBJECT[] = { 50 };                        /* chirp */

/* ---------- helpers ---------- */
static AlertType current_alert(void)
{
    if (s_dht_fail >= SENSOR_FAIL_LIMIT || s_us_fail >= SENSOR_FAIL_LIMIT) return ALERT_SENSOR_ERROR;
    if (s_env_valid && s_env.temperature >= TEMP_LIMIT_C)                  return ALERT_HIGH_TEMP;
    if (s_env_valid && s_env.humidity    >= HUM_LIMIT_PCT)                 return ALERT_HIGH_HUM;
    if (s_us_valid  && Inventory_GetStatus() == INV_LOW)                   return ALERT_LOW_STOCK;
    return ALERT_NONE;
}

static const char *alert_text(AlertType a)
{
    switch (a) {
    case ALERT_SENSOR_ERROR: return "SENSOR ERR";
    case ALERT_HIGH_TEMP:    return "HIGH TEMP";
    case ALERT_HIGH_HUM:     return "HIGH HUM";
    case ALERT_LOW_STOCK:    return "LOW STOCK";
    default:                 return "NORMAL";
    }
}

/* ---------- tasks ---------- */
static void task_dht(void)
{
    DHT11_Data d;
    if (DHT11_Read(&d) == DHT11_OK) {
        s_env = d;
        s_env_valid = 1;
        s_dht_fail = 0;
    } else if (s_dht_fail < 255) {
        s_dht_fail++;
        if (s_dht_fail >= SENSOR_FAIL_LIMIT) s_env_valid = 0;
    }
}

static void task_ultrasonic(void)
{
    uint32_t mm;
    if (HCSR04_ReadFilteredMm(&mm) == HCSR04_OK) {
        s_distance_mm = mm;
        s_us_valid = 1;
        s_us_fail = 0;
        Inventory_Update(mm);
    } else if (s_us_fail < 255) {
        s_us_fail++;
        if (s_us_fail >= SENSOR_FAIL_LIMIT) s_us_valid = 0;
    }
}

static void task_lid(uint32_t now)
{
    uint8_t detected = IR_IsDetected();
    if (detected) s_last_seen = now;

    switch (s_lid) {
    case LID_CLOSED:
        if (detected) {
            Servo_SetAngle(LID_OPEN_ANGLE);
            s_lid = LID_OPEN;
#if BEEP_ON_OBJECT
            if (!Buzzer_IsBusy()) Buzzer_PlayPattern(BEEP_OBJECT, 1);
#endif
        }
        break;
    case LID_OPEN:
        if (!detected && (now - s_last_seen) >= LID_CLOSE_DELAY_MS) {
            Servo_SetAngle(LID_CLOSED_ANGLE);
            s_lid = LID_CLOSED;
        }
        break;
    }
}

static void task_alert(void)
{
    if (Buzzer_IsBusy()) return;
    switch (current_alert()) {
    case ALERT_HIGH_TEMP:
    case ALERT_HIGH_HUM:     Buzzer_PlayPattern(BEEP_ENV,   5); break;
    case ALERT_LOW_STOCK:    Buzzer_PlayPattern(BEEP_STOCK, 1); break;
    case ALERT_SENSOR_ERROR: Buzzer_PlayPattern(BEEP_ERROR, 3); break;
    default: break;
    }
}

static void task_lcd(void)
{
    if (!s_lcd_ok) return;
    char l1[17], l2[17];

    switch (s_screen) {
    case 0:  /* Environment */
        if (s_env_valid) {
            snprintf(l1, sizeof l1, "T:%2uC  H:%2u%%", (unsigned)s_env.temperature, (unsigned)s_env.humidity);
            snprintf(l2, sizeof l2, "ENV: %s",
                     (s_env.temperature >= TEMP_LIMIT_C || s_env.humidity >= HUM_LIMIT_PCT)
                         ? "WARNING" : "NORMAL");
        } else {
            snprintf(l1, sizeof l1, "SMART STORAGE");
            snprintf(l2, sizeof l2, "DHT11: %s", s_dht_fail ? "ERROR" : "WAIT");
        }
        break;

    case 1:  /* Inventory */
        if (s_us_valid) {
            snprintf(l1, sizeof l1, "STOCK LEVEL:%3u%%", (unsigned)Inventory_GetPercent());
            snprintf(l2, sizeof l2, "STATUS: %s", Inventory_StatusText(Inventory_GetStatus()));
        } else {
            snprintf(l1, sizeof l1, "STOCK LEVEL");
            snprintf(l2, sizeof l2, "US SENSOR: %s", s_us_fail ? "ERR" : "WAIT");
        }
        break;

    case 2:  /* Object detection */
        snprintf(l1, sizeof l1, "OBJECT SENSOR");
        snprintf(l2, sizeof l2, "STATUS: %s", IR_IsDetected() ? "DETECTED" : "CLEAR");
        break;

    default: /* System status */
        snprintf(l1, sizeof l1, "SERVO: %s", s_lid == LID_OPEN ? "OPEN" : "CLOSED");
        snprintf(l2, sizeof l2, "ALERT: %s", alert_text(current_alert()));
        break;
    }

    LCD_PrintLine(0, l1);
    LCD_PrintLine(1, l2);
}

/* ---------- public ---------- */
void System_Init(I2C_HandleTypeDef *hi2c, TIM_HandleTypeDef *htim_servo, uint32_t servo_channel)
{
    DelayUs_Init();

    Buzzer_Init(BUZZER_PORT, BUZZER_PIN, BUZZER_ACTIVE_HIGH);
    IR_Init(IR_PORT, IR_PIN, IR_ACTIVE_LOW);
    DHT11_Init(DHT11_PORT, DHT11_PIN);
    HCSR04_Init(US_TRIG_PORT, US_TRIG_PIN, US_ECHO_PORT, US_ECHO_PIN);
    Inventory_Init(STORAGE_EMPTY_MM, STORAGE_FULL_MM);

    Servo_Init(htim_servo, servo_channel);
    Servo_SetAngle(LID_CLOSED_ANGLE);

    uint8_t addr = LCD_I2C_ADDR;
    if (addr == 0) addr = LCD_ScanAddress(hi2c);
    if (addr != 0 && LCD_Init(hi2c, addr) == HAL_OK) {
        s_lcd_ok = 1;
    } else if (LCD_I2C_ADDR != 0) {
        /* configured address failed: try scanning before giving up */
        addr = LCD_ScanAddress(hi2c);
        s_lcd_ok = (addr != 0 && LCD_Init(hi2c, addr) == HAL_OK);
    }

    if (s_lcd_ok) {
        LCD_PrintLine(0, "SMART STORAGE");
        LCD_PrintLine(1, "INITIALIZING...");
    }

    static const uint16_t hello[] = { 80, 80, 80 };
    Buzzer_PlayPattern(hello, 3);

    uint32_t now = HAL_GetTick();
    t_dht = now;               /* first DHT read after DHT_PERIOD_MS (sensor warm-up) */
    t_us = t_lcd = t_screen = t_alert = now;
}

void System_Run(void)
{
    uint32_t now = HAL_GetTick();

    IR_Update();
    task_lid(now);
    Buzzer_Update();

    if (now - t_dht >= DHT_PERIOD_MS)   { t_dht = now;   task_dht(); }
    if (now - t_us  >= US_PERIOD_MS)    { t_us  = now;   task_ultrasonic(); }

    now = HAL_GetTick();   /* the tasks above may take ~150 ms */

    if (now - t_screen >= LCD_SCREEN_MS) { t_screen = now; s_screen = (uint8_t)((s_screen + 1) % 4); t_lcd = 0; }
    if (now - t_lcd    >= LCD_REFRESH_MS){ t_lcd = now;    task_lcd(); }
    if (now - t_alert  >= ALERT_REPEAT_MS){ t_alert = now; task_alert(); }
}
