/**
 * dht11.c - DHT11 driver.
 *
 * Protocol summary:
 *   1. MCU pulls the line LOW for at least 18 ms, then releases it.
 *   2. DHT11 answers: LOW ~80 us, then HIGH ~80 us.
 *   3. DHT11 sends 40 bits. Each bit = LOW ~50 us, then HIGH:
 *        ~26-28 us  -> bit 0
 *        ~70 us     -> bit 1
 *   4. Bytes: hum_int, hum_dec, temp_int, temp_dec, checksum.
 */
#include "dht11.h"
#include "delay_us.h"

static GPIO_TypeDef *s_port;
static uint16_t      s_pin;

#define LINE_LOW()      HAL_GPIO_WritePin(s_port, s_pin, GPIO_PIN_RESET)
#define LINE_RELEASE()  HAL_GPIO_WritePin(s_port, s_pin, GPIO_PIN_SET)
#define LINE_READ()     HAL_GPIO_ReadPin(s_port, s_pin)

void DHT11_Init(GPIO_TypeDef *port, uint16_t pin)
{
    s_port = port;
    s_pin  = pin;

    GPIO_InitTypeDef g = {0};
    g.Pin   = pin;
    g.Mode  = GPIO_MODE_OUTPUT_OD;   /* open-drain: we can drive low or release */
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(port, &g);

    LINE_RELEASE();
}

/* Wait until the line reaches 'level'. Returns the time waited in us,
 * or -1 on timeout. */
static int32_t wait_for_level(GPIO_PinState level, uint16_t timeout_us)
{
    uint16_t start = Micros16();
    while (LINE_READ() != level) {
        if ((uint16_t)(Micros16() - start) > timeout_us) {
            return -1;
        }
    }
    return (int32_t)(uint16_t)(Micros16() - start);
}

DHT11_Status DHT11_Read(DHT11_Data *out)
{
    uint8_t bytes[5] = {0};

    /* 1. Start signal: hold LOW for ~20 ms */
    LINE_LOW();
    HAL_Delay(20);

    /* The 40-bit transfer is timing critical (~4 ms), so block interrupts.
     * HAL_GetTick() may lose a few ms during this, which is harmless. */
    __disable_irq();

    LINE_RELEASE();
    DelayUs(30);

    /* 2. Sensor response: LOW ~80 us, HIGH ~80 us */
    if (wait_for_level(GPIO_PIN_RESET, 100) < 0) { __enable_irq(); return DHT11_ERR_NO_RESPONSE; }
    if (wait_for_level(GPIO_PIN_SET,   100) < 0) { __enable_irq(); return DHT11_ERR_NO_RESPONSE; }
    if (wait_for_level(GPIO_PIN_RESET, 100) < 0) { __enable_irq(); return DHT11_ERR_NO_RESPONSE; }

    /* 3. Read 40 bits */
    for (uint8_t i = 0; i < 40; i++) {
        /* ~50 us LOW before every bit */
        if (wait_for_level(GPIO_PIN_SET, 80) < 0) { __enable_irq(); return DHT11_ERR_TIMEOUT; }

        /* Length of the HIGH part decides the bit value */
        int32_t high_us = wait_for_level(GPIO_PIN_RESET, 100);
        if (high_us < 0) { __enable_irq(); return DHT11_ERR_TIMEOUT; }

        bytes[i / 8] <<= 1;
        if (high_us > 40) {
            bytes[i / 8] |= 1;
        }
    }

    __enable_irq();
    LINE_RELEASE();

    /* 4. Checksum = low 8 bits of the sum of the first four bytes */
    uint8_t sum = (uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3]);
    if (sum != bytes[4]) {
        return DHT11_ERR_CHECKSUM;
    }

    out->humidity        = bytes[0];
    out->humidity_dec    = bytes[1];
    out->temperature     = bytes[2];
    out->temperature_dec = bytes[3];
    return DHT11_OK;
}
