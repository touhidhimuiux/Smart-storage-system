/**
 * hcsr04.c - HC-SR04 driver.
 *
 * Distance (cm) = echo_time_us * 0.0343 / 2  =  echo_time_us / 58.3
 * In millimetres: mm = echo_time_us * 343 / 2000
 */
#include "hcsr04.h"
#include "delay_us.h"

static GPIO_TypeDef *s_trig_port, *s_echo_port;
static uint16_t      s_trig_pin,   s_echo_pin;

#define ECHO_READ()  HAL_GPIO_ReadPin(s_echo_port, s_echo_pin)

void HCSR04_Init(GPIO_TypeDef *trig_port, uint16_t trig_pin,
                 GPIO_TypeDef *echo_port, uint16_t echo_pin)
{
    s_trig_port = trig_port; s_trig_pin = trig_pin;
    s_echo_port = echo_port; s_echo_pin = echo_pin;

    GPIO_InitTypeDef g = {0};

    g.Pin   = trig_pin;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(trig_port, &g);
    HAL_GPIO_WritePin(trig_port, trig_pin, GPIO_PIN_RESET);

    g.Pin  = echo_pin;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLDOWN;          /* keeps ECHO low if the wire falls off */
    HAL_GPIO_Init(echo_port, &g);
}

HCSR04_Status HCSR04_ReadMm(uint32_t *mm)
{
    uint16_t start;

    /* ECHO must be LOW before we start */
    start = Micros16();
    while (ECHO_READ() == GPIO_PIN_SET) {
        if ((uint16_t)(Micros16() - start) > 50000U) return HCSR04_ERR_ECHO_STUCK;
    }

    /* 10 us trigger pulse */
    HAL_GPIO_WritePin(s_trig_port, s_trig_pin, GPIO_PIN_SET);
    DelayUs(10);
    HAL_GPIO_WritePin(s_trig_port, s_trig_pin, GPIO_PIN_RESET);

    /* Wait for ECHO to go HIGH (sensor sends its 8 bursts first) */
    start = Micros16();
    while (ECHO_READ() == GPIO_PIN_RESET) {
        if ((uint16_t)(Micros16() - start) > 5000U) return HCSR04_ERR_NO_ECHO;
    }

    /* Measure how long ECHO stays HIGH */
    uint16_t echo_start = Micros16();
    while (ECHO_READ() == GPIO_PIN_SET) {
        if ((uint16_t)(Micros16() - echo_start) > 30000U) return HCSR04_ERR_OUT_OF_RANGE;
    }
    uint32_t echo_us = (uint16_t)(Micros16() - echo_start);

    *mm = (echo_us * 343U) / 2000U;
    return HCSR04_OK;
}

HCSR04_Status HCSR04_ReadFilteredMm(uint32_t *mm)
{
    uint32_t v[HCSR04_SAMPLES];
    uint8_t  n = 0;
    HCSR04_Status last_err = HCSR04_ERR_NO_ECHO;

    for (uint8_t i = 0; i < HCSR04_SAMPLES; i++) {
        uint32_t d;
        HCSR04_Status st = HCSR04_ReadMm(&d);
        if (st == HCSR04_OK) {
            v[n++] = d;
        } else {
            last_err = st;
        }
        if (i < HCSR04_SAMPLES - 1) HAL_Delay(HCSR04_SAMPLE_GAP_MS);
    }

    if (n == 0) return last_err;

    /* Insertion sort the good samples, take the middle one (median) */
    for (uint8_t i = 1; i < n; i++) {
        uint32_t key = v[i];
        int8_t j = (int8_t)(i - 1);
        while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
        v[j + 1] = key;
    }
    *mm = v[n / 2];
    return HCSR04_OK;
}
