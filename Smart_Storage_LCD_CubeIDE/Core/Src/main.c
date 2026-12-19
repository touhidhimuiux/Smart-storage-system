/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    main.c
  * @brief   Smart Storage Inventory Management System
  *          STM32F103C8T6 (Blue Pill) + STM32CubeIDE
  *
  * Parts and pins:
  *   PA0  DHT11 DATA        temperature + humidity   (3.3V)
  *   PA1  HC-SR04 TRIG      stock level trigger      (5V)
  *   PA2  HC-SR04 ECHO      via 1k / 2k divider      (5V)
  *   PA3  FC-51 OUT         hand detect, LOW = hand  (3.3V)
  *   PA6  SG90 servo signal TIM3 CH1 PWM 50 Hz       (5V)
  *   PB0  Buzzer            HIGH = beep              (5V)
  *   PB6  LCD SCL           I2C1 (5V-tolerant pin)   (5V)
  *   PB7  LCD SDA           I2C1 (5V-tolerant pin)   (5V)
  *   Display: 16x2 LCD with PCF8574 I2C backpack, address 0x27 (or 0x3F)
  *   PC13 On-board LED      LOW = on (heartbeat)
  *   TIM4                   1 MHz counter for microsecond timing
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "lcd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum { STOCK_LOW = 0, STOCK_NORMAL, STOCK_FULL } StockStatus;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* ===================== SETTINGS (change only here) ===================== */

/* Box: 8 x 4 inch = 20.3 x 10.2 cm, height 10 cm (1 inch = 2.54 cm)
 * HC-SR04 is fixed at the top and looks down.                          */
#define BOX_EMPTY_MM         100     /* sensor to the EMPTY box floor     */
#define BOX_FULL_MM          30      /* sensor to the items when FULL     */

#define LEVEL_FULL_PCT       70      /* 70% or more  = FULL               */
#define LEVEL_LOW_PCT        30      /* below 30%    = LOW                */
#define LEVEL_HYST_PCT       3       /* stops the status from flickering  */

#define TEMP_LIMIT_C         35      /* alert above this temperature      */
#define HUM_LIMIT_PCT        80      /* alert above this humidity         */

/* Servo / lid */
#define SERVO_IS_360         0       /* 0 = normal 180 deg SG90, 1 = 360 deg SG90 */
#define LID_CLOSED_ANGLE     0
#define LID_OPEN_ANGLE       90
#define LID_CLOSE_DELAY_MS   2500    /* close 2.5 s after the hand leaves */

/* Only used when SERVO_IS_360 = 1 */
#define SERVO360_STOP_US     1500    /* pulse where it stands still (try 1480-1520) */
#define SERVO360_SPEED_US    200     /* bigger = faster turning                     */
#define SERVO360_MS_PER_DEG  4       /* 90 deg = 360 ms. Opens too far -> 3         */
#define SERVO360_REVERSE     0       /* 1 if the lid opens the wrong way            */

/* Task timing */
#define DHT_PERIOD_MS        2000    /* DHT11 needs at least 1 s between reads */
#define US_PERIOD_MS         500
#define LCD_PERIOD_MS        500     /* refresh the LCD          */
#define LCD_SCREEN_MS        3000    /* change screen every 3 s  */
#define LCD_ADDRESS          0x27    /* 0x27 or 0x3F (auto-scan if wrong) */
#define ALERT_BEEP_MS        5000    /* repeat alert beeps every 5 s */
#define IR_DEBOUNCE_MS       40

/* ======================================================================= */

/* Pins */
#define DHT_PORT    GPIOA
#define DHT_PIN     GPIO_PIN_0
#define TRIG_PORT   GPIOA
#define TRIG_PIN    GPIO_PIN_1
#define ECHO_PORT   GPIOA
#define ECHO_PIN    GPIO_PIN_2
#define IR_PORT     GPIOA
#define IR_PIN      GPIO_PIN_3
#define BUZZ_PORT   GPIOB
#define BUZZ_PIN    GPIO_PIN_0
#define LED_PORT    GPIOC
#define LED_PIN     GPIO_PIN_13

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;

/* USER CODE BEGIN PV */

/* Sensor values */
static uint8_t  g_temp_c, g_hum_pct;
static uint8_t  g_dht_ok;            /* 1 = last DHT11 read was good */
static uint8_t  g_dht_fails;
static uint16_t g_dist_mm;
static uint8_t  g_us_ok;             /* 1 = last HC-SR04 read was good */
static uint8_t  g_ir_hand;           /* 1 = hand detected (debounced) */

/* Stock level */
static uint8_t     g_pct;            /* 0..100 */
static uint16_t    g_pct_x16;        /* smoothed percent x16 */
static uint8_t     g_pct_started;
static StockStatus g_status = STOCK_NORMAL;

/* Lid */
static uint8_t  g_lid_open;
static uint32_t g_hand_left_ms;
static uint8_t  g_servo_angle;

/* Buzzer (non-blocking beeps) */
static uint8_t  g_beeps_left;
static uint16_t g_beep_on_ms, g_beep_off_ms;
static uint8_t  g_buzz_on;
static uint32_t g_buzz_t;

/* Display */
static uint8_t  g_lcd_addr;          /* 0 = LCD not found */
static uint8_t  g_screen;            /* 0, 1, 2 */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM4_Init(void);
/* USER CODE BEGIN PFP */
static void     Board_ExtraInit(void);
static void     delay_us(uint16_t us);
static uint8_t  DHT11_Read(uint8_t *temp, uint8_t *hum);
static uint8_t  HCSR04_ReadMM(uint16_t *mm);
static uint16_t HCSR04_ReadMedianMM(void);
static void     IR_Update(uint32_t now);
static void     Servo_SetPulseUs(uint16_t us);
static void     Servo_SetAngle(uint8_t deg);
static void     Buzzer_Beep(uint8_t count, uint16_t on_ms, uint16_t off_ms);
static void     Buzzer_Update(uint32_t now);
static void     Stock_Update(uint16_t mm);
static const char *Stock_Text(StockStatus s);
static void     Display_Update(uint32_t now);
static void     Self_Check(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* ======================= Extra hardware setup ======================== */

/* Makes sure every clock and alternate-function pin is ready, even if a
 * setting was missed in CubeIDE. Doing it twice does no harm.           */
static void Board_ExtraInit(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    /* PA6 = TIM3 CH1 (servo PWM) */
    g.Pin   = GPIO_PIN_6;
    g.Mode  = GPIO_MODE_AF_PP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &g);

    /* PB6 = I2C1 SCL, PB7 = I2C1 SDA (LCD) */
    g.Pin   = GPIO_PIN_6 | GPIO_PIN_7;
    g.Mode  = GPIO_MODE_AF_OD;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &g);
}

/* ======================= Microsecond delay (TIM4) ===================== */

static void delay_us(uint16_t us)
{
    uint16_t start = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
    while ((uint16_t)((uint16_t)__HAL_TIM_GET_COUNTER(&htim4) - start) < us) { }
}

/* Waits while the pin equals 'level'. Returns the time in us,
 * or 0xFFFF if it took longer than timeout_us.                          */
static uint16_t wait_while(GPIO_TypeDef *port, uint16_t pin,
                           GPIO_PinState level, uint16_t timeout_us)
{
    uint16_t start = (uint16_t)__HAL_TIM_GET_COUNTER(&htim4);
    while (HAL_GPIO_ReadPin(port, pin) == level) {
        uint16_t t = (uint16_t)((uint16_t)__HAL_TIM_GET_COUNTER(&htim4) - start);
        if (t > timeout_us) return 0xFFFF;
    }
    return (uint16_t)((uint16_t)__HAL_TIM_GET_COUNTER(&htim4) - start);
}

/* ============================ DHT11 (PA0) ============================= */
/* Single-wire protocol:
 *  1. MCU pulls the line LOW for 20 ms, then releases it.
 *  2. DHT11 answers: 80 us LOW + 80 us HIGH.
 *  3. 40 bits follow. Each bit = 50 us LOW, then HIGH for
 *     ~26 us (bit 0) or ~70 us (bit 1).
 *  4. Bytes: humidity, humidity decimal, temp, temp decimal, checksum.
 * PA0 is open-drain output, so we can also read it.                     */
static uint8_t DHT11_Read(uint8_t *temp, uint8_t *hum)
{
    uint8_t data[5] = {0};

    HAL_GPIO_WritePin(DHT_PORT, DHT_PIN, GPIO_PIN_RESET);   /* start signal */
    HAL_Delay(20);
    HAL_GPIO_WritePin(DHT_PORT, DHT_PIN, GPIO_PIN_SET);     /* release */

    __disable_irq();                                        /* exact timing */
    delay_us(30);

    if (wait_while(DHT_PORT, DHT_PIN, GPIO_PIN_SET,   100) == 0xFFFF) goto fail;
    if (wait_while(DHT_PORT, DHT_PIN, GPIO_PIN_RESET, 100) == 0xFFFF) goto fail;
    if (wait_while(DHT_PORT, DHT_PIN, GPIO_PIN_SET,   100) == 0xFFFF) goto fail;

    for (int i = 0; i < 40; i++) {
        if (wait_while(DHT_PORT, DHT_PIN, GPIO_PIN_RESET, 80) == 0xFFFF) goto fail;
        uint16_t high = wait_while(DHT_PORT, DHT_PIN, GPIO_PIN_SET, 100);
        if (high == 0xFFFF) goto fail;
        data[i / 8] = (uint8_t)(data[i / 8] << 1);
        if (high > 45) data[i / 8] |= 1;                     /* long HIGH = 1 */
    }
    __enable_irq();

    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) return 0;
    *hum  = data[0];
    *temp = data[2];
    return 1;

fail:
    __enable_irq();
    return 0;
}

/* =========================== HC-SR04 (PA1/PA2) ======================== */
/* 10 us pulse on TRIG -> sensor sends 8 pulses at 40 kHz ->
 * ECHO stays HIGH for the travel time (there and back).
 * distance_mm = time_us * 343 / 2000   (sound = 343 m/s)                */
static uint8_t HCSR04_ReadMM(uint16_t *mm)
{
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);
    delay_us(10);
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);

    if (wait_while(ECHO_PORT, ECHO_PIN, GPIO_PIN_RESET, 30000) == 0xFFFF) return 0;
    uint16_t t = wait_while(ECHO_PORT, ECHO_PIN, GPIO_PIN_SET, 25000);
    if (t == 0xFFFF) return 0;                              /* nothing in range */

    *mm = (uint16_t)(((uint32_t)t * 343U) / 2000U);
    return 1;
}

/* 3 readings, take the middle one (removes wrong spikes) */
static uint16_t HCSR04_ReadMedianMM(void)
{
    uint16_t v[3];
    uint8_t  n = 0;

    for (int i = 0; i < 3; i++) {
        uint16_t mm;
        if (HCSR04_ReadMM(&mm)) v[n++] = mm;
        HAL_Delay(30);                                      /* let echoes die out */
    }
    if (n == 0) return 0;
    if (n == 1) return v[0];
    if (n == 2) return (uint16_t)((v[0] + v[1]) / 2);

    if (v[0] > v[1]) { uint16_t x = v[0]; v[0] = v[1]; v[1] = x; }
    if (v[1] > v[2]) { uint16_t x = v[1]; v[1] = v[2]; v[2] = x; }
    if (v[0] > v[1]) { uint16_t x = v[0]; v[0] = v[1]; v[1] = x; }
    return v[1];
}

/* ============================ FC-51 IR (PA3) ========================== */
/* FC-51 output is LOW when an object is in front of it.
 * The new state must stay the same for 40 ms (debounce).                */
static void IR_Update(uint32_t now)
{
    static uint8_t  last_raw;
    static uint32_t t_change;

    uint8_t raw = (HAL_GPIO_ReadPin(IR_PORT, IR_PIN) == GPIO_PIN_RESET) ? 1 : 0;
    if (raw != last_raw) {
        last_raw = raw;
        t_change = now;
    }
    if (now - t_change >= IR_DEBOUNCE_MS) g_ir_hand = raw;
}

/* ============================ Servo (PA6) ============================= */
/* TIM3: 72 MHz / 72 = 1 MHz -> 1 tick = 1 us, period 20000 = 20 ms (50 Hz)
 * 180 servo: 500 us = 0 deg, 1500 us = 90 deg, 2500 us = 180 deg
 * 360 servo: 1500 us = stop, more = turn one way, less = other way      */
static void Servo_SetPulseUs(uint16_t us)
{
    if (us < 500)  us = 500;
    if (us > 2500) us = 2500;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, us);
}

static void Servo_SetAngle(uint8_t deg)
{
    if (deg > 180) deg = 180;
#if SERVO_IS_360
    /* A 360 servo cannot hold an angle, so we turn for a set time */
    if (deg == g_servo_angle) { Servo_SetPulseUs(SERVO360_STOP_US); return; }
    uint8_t  fwd  = (deg > g_servo_angle);
    uint32_t diff = fwd ? (uint32_t)(deg - g_servo_angle) : (uint32_t)(g_servo_angle - deg);
#if SERVO360_REVERSE
    fwd = !fwd;
#endif
    Servo_SetPulseUs(fwd ? (uint16_t)(SERVO360_STOP_US + SERVO360_SPEED_US)
                         : (uint16_t)(SERVO360_STOP_US - SERVO360_SPEED_US));
    HAL_Delay(diff * SERVO360_MS_PER_DEG);
    Servo_SetPulseUs(SERVO360_STOP_US);
#else
    Servo_SetPulseUs((uint16_t)(500U + ((uint32_t)deg * 2000U) / 180U));
#endif
    g_servo_angle = deg;
}

/* ============================ Buzzer (PB0) ============================ */
static void Buzzer_Beep(uint8_t count, uint16_t on_ms, uint16_t off_ms)
{
    g_beeps_left  = count;
    g_beep_on_ms  = on_ms;
    g_beep_off_ms = off_ms;
    g_buzz_on     = 0;
    g_buzz_t      = HAL_GetTick() - off_ms;   /* start at once */
}

static void Buzzer_Update(uint32_t now)
{
    if (g_buzz_on) {
        if (now - g_buzz_t >= g_beep_on_ms) {
            HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
            g_buzz_on = 0;
            g_buzz_t  = now;
        }
    } else if (g_beeps_left && now - g_buzz_t >= g_beep_off_ms) {
        HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_SET);
        g_buzz_on = 1;
        g_buzz_t  = now;
        g_beeps_left--;
    }
}

/* Blocking beep, only used in the self check */
static void beep_wait(uint16_t on_ms, uint16_t off_ms)
{
    HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_SET);
    HAL_Delay(on_ms);
    HAL_GPIO_WritePin(BUZZ_PORT, BUZZ_PIN, GPIO_PIN_RESET);
    HAL_Delay(off_ms);
}

/* ============================ Stock level ============================= */
/* percent = (EMPTY - distance) * 100 / (EMPTY - FULL)
 * Smoothing: new = (3 * old + reading) / 4
 * Status with 3% hysteresis so it does not jump between two states.    */
static void Stock_Update(uint16_t mm)
{
    int32_t p;
    if (mm >= BOX_EMPTY_MM)     p = 0;
    else if (mm <= BOX_FULL_MM) p = 100;
    else p = ((int32_t)(BOX_EMPTY_MM - mm) * 100) / (BOX_EMPTY_MM - BOX_FULL_MM);

    if (!g_pct_started) { g_pct_x16 = (uint16_t)(p * 16); g_pct_started = 1; }
    else g_pct_x16 = (uint16_t)((3U * g_pct_x16 + (uint32_t)p * 16U) / 4U);
    g_pct = (uint8_t)((g_pct_x16 + 8) / 16);

    switch (g_status) {
    case STOCK_LOW:
        if (g_pct >= LEVEL_FULL_PCT)                 g_status = STOCK_FULL;
        else if (g_pct >= LEVEL_LOW_PCT + LEVEL_HYST_PCT) g_status = STOCK_NORMAL;
        break;
    case STOCK_FULL:
        if (g_pct < LEVEL_LOW_PCT)                   g_status = STOCK_LOW;
        else if (g_pct < LEVEL_FULL_PCT - LEVEL_HYST_PCT) g_status = STOCK_NORMAL;
        break;
    default:
        if (g_pct >= LEVEL_FULL_PCT)      g_status = STOCK_FULL;
        else if (g_pct < LEVEL_LOW_PCT)   g_status = STOCK_LOW;
        break;
    }
}

static const char *Stock_Text(StockStatus s)
{
    switch (s) {
    case STOCK_LOW:  return "LOW";
    case STOCK_FULL: return "FULL";
    default:         return "NORMAL";
    }
}

/* ============================ LCD screens ============================= */
/* 3 screens, each shown for 3 s:
 *   Screen 1:  STOCK LEVEL: 45%      Screen 2:  T:28C  H:65%
 *              STATUS: NORMAL                   LID: CLOSED   (or a warning)
 *   Screen 3:  DHT:OK US:OK
 *              IR: DETECTED  (or CLEAR)                                 */
static void Display_Update(uint32_t now)
{
    static uint32_t t_screen;
    char l1[17], l2[17];

    if (now - t_screen >= LCD_SCREEN_MS) {
        t_screen = now;
        g_screen = (uint8_t)((g_screen + 1U) % 3U);
    }

    switch (g_screen) {
    case 0:   /* stock level */
        if (g_us_ok) {
            snprintf(l1, sizeof l1, "STOCK LEVEL:%3u%%", (unsigned)g_pct);
            snprintf(l2, sizeof l2, "STATUS: %s", Stock_Text(g_status));
        } else {
            snprintf(l1, sizeof l1, "STOCK LEVEL: --");
            snprintf(l2, sizeof l2, "HC-SR04: ERROR");
        }
        break;

    case 1:   /* temperature, humidity, lid */
        if (g_dht_ok) snprintf(l1, sizeof l1, "T:%uC  H:%u%%", (unsigned)g_temp_c, (unsigned)g_hum_pct);
        else          snprintf(l1, sizeof l1, "T:--C  H:--%%");

        if (g_dht_ok && g_temp_c >= TEMP_LIMIT_C)       snprintf(l2, sizeof l2, "WARN: HIGH TEMP");
        else if (g_dht_ok && g_hum_pct >= HUM_LIMIT_PCT) snprintf(l2, sizeof l2, "WARN: HIGH HUM");
        else snprintf(l2, sizeof l2, "LID: %s", g_lid_open ? "OPEN" : "CLOSED");
        break;

    default:  /* sensor check */
        snprintf(l1, sizeof l1, "DHT:%s US:%s",
                 g_dht_ok ? "OK" : (g_dht_fails >= 3 ? "ERR" : ".."),
                 g_us_ok  ? "OK" : "ERR");
        snprintf(l2, sizeof l2, "IR: %s", g_ir_hand ? "DETECTED" : "CLEAR");
        break;
    }

    LCD_PrintLine(0, l1);
    LCD_PrintLine(1, l2);
}

/* ============================ Self check ============================== */
/* Runs once at power-up. Tests every part and shows OK / FAIL.
 * Result beeps: 1 long beep = all OK, N short beeps = N parts failed.   */
static void lcd_page(const char *l1, const char *l2, uint32_t ms)
{
    if (g_lcd_addr) {
        LCD_PrintLine(0, l1);
        LCD_PrintLine(1, l2);
    }
    HAL_Delay(ms);
}

static void Self_Check(void)
{
    char l1[17], l2[17];
    uint8_t fails = 0;

    if (g_lcd_addr) {
        snprintf(l1, sizeof l1, "LCD OK ADDR 0x%02X", (unsigned)g_lcd_addr);
        lcd_page(l1, "SELF CHECK...", 1000);
    } else {
        fails++;
    }

    /* buzzer + servo */
    beep_wait(150, 100);
    Servo_SetAngle(LID_OPEN_ANGLE);
    HAL_Delay(600);
    Servo_SetAngle(LID_CLOSED_ANGLE);
    HAL_Delay(300);
    lcd_page("BUZZER: BEEP", "SERVO: 0-90-0", 1200);

    /* DHT11: up to 3 tries */
    uint8_t dht = 0;
    for (int i = 0; i < 3 && !dht; i++) {
        HAL_Delay(1200);
        dht = DHT11_Read(&g_temp_c, &g_hum_pct);
    }
    g_dht_ok = dht;
    if (dht) {
        snprintf(l2, sizeof l2, "T:%uC  H:%u%%", (unsigned)g_temp_c, (unsigned)g_hum_pct);
        lcd_page("DHT11: OK", l2, 1500);
    } else {
        fails++;
        lcd_page("DHT11: FAIL", "CHECK A0 WIRING", 1500);
    }

    /* HC-SR04 */
    g_dist_mm = HCSR04_ReadMedianMM();
    g_us_ok   = (g_dist_mm != 0);
    if (g_us_ok) {
        snprintf(l2, sizeof l2, "DIST: %u.%u cm", (unsigned)(g_dist_mm / 10), (unsigned)(g_dist_mm % 10));
        lcd_page("HC-SR04: OK", l2, 1500);
    } else {
        fails++;
        lcd_page("HC-SR04: FAIL", "CHECK A1/A2", 1500);
    }

    /* FC-51 */
    uint8_t ir = (HAL_GPIO_ReadPin(IR_PORT, IR_PIN) == GPIO_PIN_RESET);
    lcd_page("FC-51 IR (A3)", ir ? "STATUS: DETECTED" : "STATUS: CLEAR", 1500);

    /* result */
    if (fails == 0) {
        lcd_page("SELF CHECK: PASS", "ALL PARTS OK", 0);
        beep_wait(800, 200);
    } else {
        snprintf(l2, sizeof l2, "%u PART(S) FAIL", (unsigned)fails);
        lcd_page("SELF CHECK: FAIL", l2, 0);
        for (uint8_t i = 0; i < fails; i++) beep_wait(150, 250);
    }
    HAL_Delay(2000);

    if (g_us_ok) Stock_Update(g_dist_mm);
    if (g_lcd_addr) LCD_Clear();
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  Board_ExtraInit();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */

  /* start timers */
  HAL_TIM_Base_Start(&htim4);                    /* 1 us counter */
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);      /* servo PWM    */
#if SERVO_IS_360
  Servo_SetPulseUs(SERVO360_STOP_US);            /* stand still, lid assumed closed */
  g_servo_angle = LID_CLOSED_ANGLE;
#else
  Servo_SetAngle(LID_CLOSED_ANGLE);
#endif

  /* LCD: tries 0x27, scans for other addresses, frees a stuck I2C bus */
  g_lcd_addr = LCD_Begin(&hi2c1, LCD_ADDRESS);

  Self_Check();

  uint32_t t_dht = HAL_GetTick();
  uint32_t t_us = 0, t_lcd = 0, t_led = 0, t_alert = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint32_t now = HAL_GetTick();

    /* 1. hand sensor (every loop) */
    IR_Update(now);

    /* 2. temperature + humidity every 2 s */
    if (now - t_dht >= DHT_PERIOD_MS) {
      t_dht = now;
      uint8_t t, h;
      if (DHT11_Read(&t, &h)) { g_temp_c = t; g_hum_pct = h; g_dht_ok = 1; g_dht_fails = 0; }
      else if (g_dht_fails < 255) { g_dht_fails++; if (g_dht_fails >= 3) g_dht_ok = 0; }
    }

    /* 3. stock level every 0.5 s (only when the lid is closed and still) */
    if (now - t_us >= US_PERIOD_MS && !g_lid_open) {
      t_us = now;
      uint16_t mm = HCSR04_ReadMedianMM();
      if (mm) { g_dist_mm = mm; g_us_ok = 1; Stock_Update(mm); }
      else    { g_us_ok = 0; }
      now = HAL_GetTick();
    }

    /* 4. lid: open on hand, close 2.5 s after the hand leaves */
    if (g_ir_hand) {
      g_hand_left_ms = now;
      if (!g_lid_open) {
        Buzzer_Beep(1, 100, 0);
        Servo_SetAngle(LID_OPEN_ANGLE);
        g_lid_open = 1;
      }
    } else if (g_lid_open && now - g_hand_left_ms >= LID_CLOSE_DELAY_MS) {
      Servo_SetAngle(LID_CLOSED_ANGLE);
      g_lid_open = 0;
    }

    /* 5. alert beeps every 5 s: LOW stock, too hot, too humid */
    uint8_t alert = (g_us_ok && g_status == STOCK_LOW) ||
                    (g_dht_ok && g_temp_c >= TEMP_LIMIT_C) ||
                    (g_dht_ok && g_hum_pct >= HUM_LIMIT_PCT);
    if (alert && now - t_alert >= ALERT_BEEP_MS) {
      t_alert = now;
      Buzzer_Beep(2, 120, 120);
    }

    /* 6. LCD every 0.5 s (screen changes every 3 s) */
    if (g_lcd_addr && now - t_lcd >= LCD_PERIOD_MS) {
      t_lcd = now;
      Display_Update(now);
    }

    /* 7. heartbeat LED: slow = OK, fast = LCD not found */
    if (now - t_led >= (g_lcd_addr ? 500U : 100U)) {
      t_led = now;
      HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    }

    Buzzer_Update(now);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  *        8 MHz HSE crystal x 9 (PLL) = 72 MHz
  *        AHB 72 MHz, APB1 36 MHz (timers 72 MHz), APB2 72 MHz
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function (LCD, 100 kHz)
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function (servo PWM on PA6, 50 Hz)
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 71;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 19999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */
  /* PA6 is set as alternate function in Board_ExtraInit() */
  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief TIM4 Initialization Function (1 MHz free-running counter)
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 71;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 65535;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 (on-board LED) */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA0 (DHT11 DATA, open drain) */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA1 (HC-SR04 TRIG) */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA2 (HC-SR04 ECHO) */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA3 (FC-51 OUT) */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 (Buzzer) */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* Very fast LED blink = setup failed (clock, I2C or timer) */
  __disable_irq();
  while (1)
  {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    for (volatile uint32_t i = 0; i < 200000; i++) { }
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  (void)file;
  (void)line;
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
