/**
 * buzzer.h - Active buzzer with non-blocking beep patterns.
 *
 * Some buzzer modules are ACTIVE LOW (they beep when IN = 0). If yours
 * beeps as soon as the board powers up, set BUZZER_ACTIVE_HIGH to 0 in
 * app_config.h.
 */
#ifndef BUZZER_H
#define BUZZER_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define BUZZER_MAX_STEPS 8

void    Buzzer_Init(GPIO_TypeDef *port, uint16_t pin, uint8_t active_high);
void    Buzzer_On(void);
void    Buzzer_Off(void);

/* Pattern = list of durations in ms: ON, OFF, ON, OFF, ...
 * Example {100, 100, 100} = two short beeps. Plays once, without blocking. */
void    Buzzer_PlayPattern(const uint16_t *steps_ms, uint8_t count);
void    Buzzer_Update(void);    /* call every loop */
uint8_t Buzzer_IsBusy(void);

#endif /* BUZZER_H */
