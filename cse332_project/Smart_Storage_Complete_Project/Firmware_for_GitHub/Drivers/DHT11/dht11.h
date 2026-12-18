/**
 * dht11.h - DHT11 temperature & humidity sensor driver (single-wire).
 *
 * The data pin is used in open-drain output mode: writing 1 releases the
 * line (the pull-up resistor pulls it high) and the pin can still be read.
 * A bare DHT11 needs a 4.7k-10k pull-up from DATA to 3.3V; most modules
 * already have one.
 *
 * Do not read the sensor more often than once per second.
 */
#ifndef DHT11_H
#define DHT11_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

typedef enum {
    DHT11_OK = 0,
    DHT11_ERR_NO_RESPONSE,   /* sensor did not answer the start signal */
    DHT11_ERR_TIMEOUT,       /* sensor stopped in the middle of the data */
    DHT11_ERR_CHECKSUM       /* data received but corrupted */
} DHT11_Status;

typedef struct {
    uint8_t temperature;     /* degrees C (integer part) */
    uint8_t temperature_dec; /* decimal part (usually 0 on DHT11) */
    uint8_t humidity;        /* % RH (integer part) */
    uint8_t humidity_dec;
} DHT11_Data;

void         DHT11_Init(GPIO_TypeDef *port, uint16_t pin);
DHT11_Status DHT11_Read(DHT11_Data *out);

#endif /* DHT11_H */
