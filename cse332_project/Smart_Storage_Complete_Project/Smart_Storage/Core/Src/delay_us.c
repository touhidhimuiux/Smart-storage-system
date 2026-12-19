/**
 * delay_us.c - Microsecond delay and timestamp using TIM4.
 */
#include "delay_us.h"

void DelayUs_Init(void)
{
    __HAL_RCC_TIM4_CLK_ENABLE();

    /* Timer clock = PCLK1, or PCLK1 x 2 when the APB1 prescaler is not 1.
     * With the standard 72 MHz setup (APB1 = 36 MHz) this gives 72 MHz. */
    uint32_t timclk = HAL_RCC_GetPCLK1Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1) {
        timclk *= 2U;
    }

    TIM4->CR1 = 0;
    TIM4->PSC = (timclk / 1000000U) - 1U;   /* 1 tick = 1 us */
    TIM4->ARR = 0xFFFF;
    TIM4->CNT = 0;
    TIM4->EGR = TIM_EGR_UG;                  /* load the prescaler now */
    TIM4->CR1 = TIM_CR1_CEN;                 /* start counting */
}

void DelayUs(uint16_t us)
{
    uint16_t start = Micros16();
    while ((uint16_t)(Micros16() - start) < us) {
        /* busy wait */
    }
}
