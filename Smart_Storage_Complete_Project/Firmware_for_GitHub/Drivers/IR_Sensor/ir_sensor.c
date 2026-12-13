/**
 * ir_sensor.c - FC-51 driver with debounce.
 */
#include "ir_sensor.h"

static GPIO_TypeDef *s_port;
static uint16_t      s_pin;
static uint8_t       s_active_low;

static uint8_t  s_stable_state = 0;   /* debounced value */
static uint8_t  s_last_raw     = 0;
static uint32_t s_last_change  = 0;

void IR_Init(GPIO_TypeDef *port, uint16_t pin, uint8_t active_low)
{
    s_port = port;
    s_pin = pin;
    s_active_low = active_low;

    GPIO_InitTypeDef g = {0};
    g.Pin  = pin;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = active_low ? GPIO_PULLUP : GPIO_PULLDOWN;
    HAL_GPIO_Init(port, &g);

    s_last_raw = IR_RawDetected();
    s_stable_state = s_last_raw;
    s_last_change = HAL_GetTick();
}

uint8_t IR_RawDetected(void)
{
    GPIO_PinState p = HAL_GPIO_ReadPin(s_port, s_pin);
    if (s_active_low) return (p == GPIO_PIN_RESET) ? 1 : 0;
    return (p == GPIO_PIN_SET) ? 1 : 0;
}

void IR_Update(void)
{
    uint8_t raw = IR_RawDetected();
    uint32_t now = HAL_GetTick();

    if (raw != s_last_raw) {
        s_last_raw = raw;
        s_last_change = now;            /* signal changed: restart the timer */
    } else if (raw != s_stable_state && (now - s_last_change) >= IR_DEBOUNCE_MS) {
        s_stable_state = raw;           /* stable long enough: accept it */
    }
}

uint8_t IR_IsDetected(void)
{
    return s_stable_state;
}
