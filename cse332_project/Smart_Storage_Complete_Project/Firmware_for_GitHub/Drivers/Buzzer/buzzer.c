/**
 * buzzer.c - Active buzzer driver.
 */
#include "buzzer.h"

static GPIO_TypeDef *s_port;
static uint16_t      s_pin;
static uint8_t       s_active_high;

static uint16_t s_steps[BUZZER_MAX_STEPS];
static uint8_t  s_count = 0;
static uint8_t  s_index = 0;
static uint32_t s_step_start = 0;
static uint8_t  s_busy = 0;

void Buzzer_On(void)
{
    HAL_GPIO_WritePin(s_port, s_pin, s_active_high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Buzzer_Off(void)
{
    HAL_GPIO_WritePin(s_port, s_pin, s_active_high ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void Buzzer_Init(GPIO_TypeDef *port, uint16_t pin, uint8_t active_high)
{
    s_port = port;
    s_pin = pin;
    s_active_high = active_high;

    GPIO_InitTypeDef g = {0};
    g.Pin   = pin;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(port, &g);

    Buzzer_Off();
}

void Buzzer_PlayPattern(const uint16_t *steps_ms, uint8_t count)
{
    if (count == 0) return;
    if (count > BUZZER_MAX_STEPS) count = BUZZER_MAX_STEPS;
    for (uint8_t i = 0; i < count; i++) s_steps[i] = steps_ms[i];

    s_count = count;
    s_index = 0;
    s_step_start = HAL_GetTick();
    s_busy = 1;
    Buzzer_On();                     /* step 0 is always ON */
}

void Buzzer_Update(void)
{
    if (!s_busy) return;

    if ((HAL_GetTick() - s_step_start) >= s_steps[s_index]) {
        s_index++;
        s_step_start = HAL_GetTick();

        if (s_index >= s_count) {
            Buzzer_Off();
            s_busy = 0;
        } else if (s_index % 2 == 0) {
            Buzzer_On();             /* even steps = ON */
        } else {
            Buzzer_Off();            /* odd steps = OFF */
        }
    }
}

uint8_t Buzzer_IsBusy(void)
{
    return s_busy;
}
