/**
 * app_config.h - ALL tunable settings in one place.
 * Change values here; you should not need to edit the driver files.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------- Pin mapping (from the project plan) ---------------- */
#define DHT11_PORT        GPIOA
#define DHT11_PIN         GPIO_PIN_0

#define US_TRIG_PORT      GPIOA
#define US_TRIG_PIN       GPIO_PIN_1
#define US_ECHO_PORT      GPIOA
#define US_ECHO_PIN       GPIO_PIN_2     /* through 1k/2k voltage divider! */

#define IR_PORT           GPIOA
#define IR_PIN            GPIO_PIN_3
#define IR_ACTIVE_LOW     1              /* FC-51 outputs LOW on detection */

#define BUZZER_PORT       GPIOB
#define BUZZER_PIN        GPIO_PIN_0
#define BUZZER_ACTIVE_HIGH 1             /* set 0 if your module is active-low */

/* Servo = TIM3 CH1 (PA6), LCD = I2C1 (PB6 SCL, PB7 SDA): set in CubeMX */

/* ---------------- LCD ---------------- */
#define LCD_I2C_ADDR      0x27           /* try 0x3F if 0x27 fails; 0 = auto-scan */

/* ---------------- Storage calibration (millimetres) ----------------
 * Measure these with APP_MODE_TEST_ULTRASONIC on YOUR box:
 *   EMPTY = distance from sensor to the bottom of the empty box
 *   FULL  = distance from sensor to the top of the items when full
 */
#define STORAGE_EMPTY_MM  300            /* 30 cm */
#define STORAGE_FULL_MM   50             /*  5 cm */

/* Inventory status thresholds (percent) */
#define LEVEL_FULL_PCT    70             /* >= 70  -> FULL   */
#define LEVEL_LOW_PCT     30             /* <  30  -> LOW    */
#define LEVEL_HYSTERESIS  3              /* stops flickering at a boundary */

/* ---------------- Environment limits ---------------- */
#define TEMP_LIMIT_C      35
#define HUM_LIMIT_PCT     80

/* ---------------- Servo / lid ---------------- */
#define LID_CLOSED_ANGLE  0
#define LID_OPEN_ANGLE    90
#define LID_CLOSE_DELAY_MS 3000          /* close this long after the object leaves */

/* ---------------- Timing (ms) ---------------- */
#define DHT_PERIOD_MS        2000        /* DHT11: max 1 reading per second */
#define US_PERIOD_MS         500
#define LCD_REFRESH_MS       500
#define LCD_SCREEN_MS        3000        /* time per screen before switching */
#define ALERT_REPEAT_MS      5000        /* how often a warning beep repeats */
#define SENSOR_FAIL_LIMIT    3           /* consecutive failures before ERROR */

/* ---------------- Beep on lid open ---------------- */
#define BEEP_ON_OBJECT       1

#endif /* APP_CONFIG_H */
