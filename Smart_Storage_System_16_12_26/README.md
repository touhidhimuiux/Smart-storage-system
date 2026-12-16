# Smart Storage Inventory Management System

STM32F103C8T6 (Blue Pill) · STM32CubeMX · Keil µVision 5 · ST-LINK V2 · CSE331L project

A storage box that tracks its own stock level, watches temperature and humidity, opens its lid when a hand comes near, and beeps on low stock or bad conditions.

## How to build and flash

1. Open `Smart_Storage_Complete_Project/Smart_Storage/MDK-ARM/Smart_Storage.uvprojx` in Keil µVision 5.
2. **F7** (Build): the output must end with `0 Error(s)` and `creating hex file...`.
3. **F8** (Download), then press the Blue Pill reset button.
4. Optional: flash `MDK-ARM/Smart_Storage/Smart_Storage.hex` with ST-LINK Utility instead.

`APP_MODE` in `Core/Src/main.c` selects a hardware test or the full system. All settings (pins, LCD address, box calibration, limits) are in `Core/Inc/app_config.h`.

## Hardware (final build)

| Part | Pin | Power |
|---|---|---|
| DHT11 DATA | PA0 (A0) | 3.3V |
| HC-SR04 TRIG | PA1 (A1) | 5V |
| HC-SR04 ECHO | PA2 (A2) through 1 kΩ, with 2 kΩ from A2 to GND | — |
| FC-51 OUT | PA3 (A3) | 3.3V |
| SG90 signal | PA6 (A6), TIM3 CH1 PWM 50 Hz | 5V |
| LCD 16×2 I2C SDA / SCL | PB7 (B7) / PB6 (B6), direct (5V-tolerant pins) | 5V |
| Buzzer IN | PB0 (B0) | 5V |
| ST-LINK V2 | SWDIO → IO, SWCLK → CLK, GND → GND | — |

**Power:** phone charger or laptop USB into the Blue Pill micro-USB port. Blue Pill 5V pin → 5V rail, 3.3 pin → 3.3V rail, all grounds joined, 470 µF capacitor across the 5V rail near the servo. The ST-LINK 3.3V wire is not connected while USB powers the board. BOOT0 = 0.

## Status LED (green, PC13) in full-system mode

| LED | Meaning |
|---|---|
| Slow blink (1 s) | Running, LCD found |
| Fast blink | Running, LCD not found: check SDA → B7, SCL → B6, 5V, GND |
| Off | Not running: check BOOT0 = 0 and press reset |

## Firmware structure

| File | Role |
|---|---|
| `main.c` | Start-up, `APP_MODE` selection |
| `app_config.h` | All pins, calibration and limits |
| `delay_us.c` | TIM4 microsecond timer |
| `dht11.c`, `hcsr04.c`, `ir_sensor.c` | Sensor drivers |
| `servo.c`, `lcd.c`, `buzzer.c` | Output drivers (LCD with I2C bus recovery and auto address) |
| `inventory.c` | Distance → stock % → FULL / MEDIUM / LOW |
| `system_control.c` | Main loop: sensors, lid, LCD screens, alerts, status LED |
| `hw_tests.c` | One test per component |

Stock % = (Empty − Measured) ÷ (Empty − Full) × 100, clamped to 0–100.
