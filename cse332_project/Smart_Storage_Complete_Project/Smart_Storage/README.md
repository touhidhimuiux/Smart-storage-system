# Smart Storage Inventory Management System — Build Guide

STM32F103C8T6 (Blue Pill) · STM32CubeMX · Keil uVision 5 · ST-LINK Utility · HAL · Embedded C

This folder has the complete firmware. This guide explains how to build the project from start to finish: wiring, setting up CubeMX and Keil, testing each part, calibrating, and putting it all together.

---

## 0. How the project works (big picture)

```
            INPUTS                         STM32 BLUE PILL                    OUTPUTS
  DHT11  (PA0)  temp/humidity  ─┐                                      ┌─► LCD 16x2 (I2C PB6/PB7)
  HC-SR04 (PA1/PA2) distance   ─┼─►  read → calculate % → decide  ──── ┼─► SG90 servo (PA6 PWM)
  FC-51  (PA3)  object yes/no  ─┘                                      └─► Buzzer (PB0)
```

The main loop does not use long `HAL_Delay()` waits. Instead, each job runs on its own timer with `HAL_GetTick()`:

| Job | How often | What it does |
|---|---|---|
| IR + lid | every loop | Debounce FC-51. Object seen → open lid. No object for 3 s → close lid |
| DHT11 | every 2 s | Read temperature/humidity (the sensor can't go faster than 1/s) |
| HC-SR04 | every 0.5 s | Take the median of 3 pings → distance → smoothed storage % |
| LCD | every 0.5 s | Redraw the screen. Switch screen every 3 s (4 screens) |
| Alerts | every 5 s | Beep pattern for the most important active warning |

**Beep meanings:** 3 fast = temperature/humidity too high · 1 long = LOW stock · 2 medium = sensor error · 1 chirp = lid opened.

---

## 1. Files

```
Smart_Storage_Management/
├── Core/Src/main.c              ← choose test mode or full system (APP_MODE)
├── Drivers/
│   ├── Delay/      delay_us.c/.h   ← TIM4 microsecond timer (DHT11 + HC-SR04 need it)
│   ├── DHT11/      dht11.c/.h
│   ├── HC_SR04/    hcsr04.c/.h
│   ├── IR_Sensor/  ir_sensor.c/.h
│   ├── Servo/      servo.c/.h
│   ├── LCD_I2C/    lcd.c/.h
│   └── Buzzer/     buzzer.c/.h
└── Application/
    ├── app_config.h             ← ALL settings: pins, calibration, limits, timings
    ├── inventory.c/.h           ← distance → % → FULL/MEDIUM/LOW
    ├── system_control.c/.h      ← the main application
    └── hw_tests.c/.h            ← Phase 3 tests, one per component
```

`Delay/` and `hw_tests` are additions to the structure in the project plan. DHT11 and HC-SR04 both need microsecond timing, so they share one timer module.

---

## 2. Wiring

### 2.1 Pin table

| Part | Pin | Blue Pill | Notes |
|---|---|---|---|
| DHT11 | VCC / DATA / GND | 3.3V / **PA0** / GND | Bare sensor: 10k pull-up DATA→3.3V (modules have one) |
| HC-SR04 | VCC | **5V** | |
| | TRIG | **PA1** | 3.3V is enough to trigger it |
| | ECHO | **PA2 through divider** | ECHO → 1kΩ → PA2, and PA2 → 2kΩ → GND |
| | GND | GND | |
| FC-51 | VCC / GND / OUT | 3.3V / GND / **PA3** | Turn the blue pot to set the range |
| SG90 | Brown / Red / Orange | GND / **external 5V** / **PA6** | Never power it from the Blue Pill |
| LCD I2C | VCC / GND | 5V / GND | |
| | SDA / SCL | **PB7 / PB6** via level shifter | See note below |
| Buzzer | VCC / GND / IN | 5V / GND / **PB0** | |

### 2.2 Power: read this before you plug anything in

1. **Use one common GND.** Connect the external 5V supply GND, the Blue Pill GND, and every module GND together. If the grounds aren't shared, the servo jitters and the sensors give random values.
2. **Power the servo from the external 5V**, not the Blue Pill's 5V pin. The SG90 can draw 500+ mA when it starts moving, and that resets the board. Put a 470–1000 µF capacitor across the servo's 5V and GND if it still resets.
3. **Echo divider is required.** PA2 is *not* 5V tolerant. Check with a multimeter that PA2 gets about 3.3V when ECHO is high.
4. **I2C level shifter:** the PDF's level shifter is the safe choice. For reference, PB6/PB7 are marked "FT" (5V-tolerant) in the STM32F103 datasheet, so many people connect the LCD backpack directly and it works. If you don't have a level shifter, ask your instructor whether a direct connection is acceptable.
5. **Don't connect USB power and the external 5V to the Blue Pill at the same time** unless you've checked how the board's power is arranged. A simple, safe setup: the external 5V supply feeds the breadboard rail (servo, HC-SR04, LCD, buzzer), and the Blue Pill is powered from the ST-Link 3.3V or USB, with GNDs joined.

### 2.3 Build order on the breadboard

Don't wire everything at once. Add one part, run its test, then add the next one (see section 4).

---

## 3. Project setup (STM32CubeMX + Keil uVision 5)

The full step-by-step instructions, with screenshots and an error list, are in **Guide/Install_and_Run_Guide.pdf**. In short:

1. Open `Smart_Storage/Smart_Storage.ioc` in STM32CubeMX. All pins, clock, I2C1 and TIM3 are already set, and Toolchain = MDK-ARM V5. Click **GENERATE CODE**, then **Open Project**.
2. In Keil, right-click **Application/User/Core** → **Add Existing Files** → add the 10 `.c` files from `Core/Src` (all except main.c).
3. Options for Target: Use MicroLIB, Create HEX File, ST-Link Debugger (SW, Reset and Run).
4. Set `APP_MODE` in `main.c`, then **F7** (build) and **F8** (flash), or flash the `.hex` with ST-LINK Utility.

## 4. Phase 3: test each part (do this in order)

In `main.c`, set `#define APP_MODE ...`, build, flash, and check the result. The PC13 LED blinks in every test so you can see the code is running.

| Order | APP_MODE | What should happen | If it doesn't |
|---|---|---|---|
| 1 | `APP_MODE_TEST_I2C_SCAN` | LCD shows `I2C ADDR: 0x27` (or 0x3F). LED blinks fast = found | Slow blink = nothing found: check SDA/SCL (not swapped?), 5V, GND, level shifter. Put that address in `LCD_I2C_ADDR` in app_config.h |
| 2 | `APP_MODE_TEST_LCD` | "SMART STORAGE" + counter | Backlight on but no text → turn the contrast pot on the back |
| 3 | `APP_MODE_TEST_BUZZER` | beep every 1.3 s | Beeps constantly / inverted → set `BUZZER_ACTIVE_HIGH 0` |
| 4 | `APP_MODE_TEST_DHT11` | `TEMP: 28 C / HUM: 65%` | NO RESPONSE = wiring/pull-up. CHECKSUM = loose wire. Make sure PA0 is open-drain |
| 5 | `APP_MODE_TEST_ULTRASONIC` | `DIST: 23.4 cm` | NO ECHO = 5V/GND/divider. ECHO HIGH = echo wired wrong |
| 6 | `APP_MODE_TEST_IR` | DETECTED / CLEAR, LED follows | Always detected → turn the pot; check `IR_ACTIVE_LOW` |
| 7 | `APP_MODE_TEST_SERVO` | lid moves closed ↔ open every 2 s | Board resets → servo on the Blue Pill's 5V; use external 5V + shared GND |

Once all 7 work, Phase 3 is done (the plan's "six independently working hardware tests", plus the I2C scan).

---

## 5. Phase 5: calibration

1. Mount the HC-SR04 at the top of the box, pointing straight down.
2. Run `APP_MODE_TEST_ULTRASONIC`.
3. **Empty box** → write down the distance → `STORAGE_EMPTY_MM` (in **mm**: 30.0 cm = 300).
4. Fill the box to what you call "full" → write down the distance → `STORAGE_FULL_MM`.
   Keep FULL at least ~3 cm: the HC-SR04 can't measure closer than about 2 cm.
5. Servo: run `APP_MODE_TEST_SERVO`, adjust `LID_CLOSED_ANGLE` / `LID_OPEN_ANGLE` until the lid closes fully without straining (a buzzing servo = pushing against the lid; back off a few degrees).
6. Adjust `TEMP_LIMIT_C`, `HUM_LIMIT_PCT`, `LEVEL_FULL_PCT`, `LEVEL_LOW_PCT` if needed.

Formula used (same as the plan, section 6):
`Storage % = (Empty − Measured) / (Empty − Full) × 100`, clamped to 0–100.
Example: Empty 300 mm, Full 50 mm, measured 200 mm → (300−200)/(250) × 100 = **40%**.

Readings are smoothed in two steps: first the median of 3 pings, then a moving average. A 3% hysteresis stops the status from flickering between LOW and MEDIUM at the boundary.

---

## 6. Phase 6: run the full system

Set `#define APP_MODE APP_MODE_FULL_SYSTEM`, build, flash.

LCD screens (rotate every 3 s). The plan showed some screens with 3 lines; a 16×2 LCD has 2, so they are combined:

| Screen | Line 1 | Line 2 |
|---|---|---|
| Environment | `T:28C  H:65%` | `ENV: NORMAL` / `WARNING` |
| Inventory | `STOCK LEVEL: 45%` | `STATUS: MEDIUM` |
| Object | `OBJECT SENSOR` | `STATUS: DETECTED` |
| System | `SERVO: CLOSED` | `ALERT: NORMAL` / `LOW STOCK`… |

---

## 7. Phase 7: test plan (fill this in for your report)

| Test | How to do it | Expected | Pass? |
|---|---|---|---|
| Power ON | Power the board | "SMART STORAGE / INITIALIZING...", 3 short beeps | |
| Empty container | Empty box | ~0%, LOW, 1 long beep every 5 s | |
| Partly filled | Half fill | ~50%, MEDIUM | |
| Full container | Fill | ≥70%, FULL | |
| Object detected | Hand in front of FC-51 | Screen 3 = DETECTED | |
| Lid | Hand at entrance, then remove | Lid opens + chirp, closes 3 s after | |
| High temperature | Breathe/hairdryer (carefully) on DHT11, or set `TEMP_LIMIT_C` low to test | 3 fast beeps, ENV: WARNING | |
| High humidity | Breathe on DHT11 | 3 fast beeps | |
| Sensor disconnected | Pull DHT11 or HC-SR04 data wire | "ERROR"/"ERR" on LCD, 2 medium beeps | |

Tip for testing alerts: temporarily lower `TEMP_LIMIT_C` to below room temperature instead of heating the sensor.

---

## 8. Troubleshooting

| Problem | Likely cause |
|---|---|
| LED blinks very fast right after reset | `Error_Handler()`: clock setup failed. Check that HSE is set to Crystal (some clones need HSI instead) |
| Can't flash anymore | SYS → Debug was not set to Serial Wire. Hold BOOT0 = 1, reset, flash once, set BOOT0 back to 0 |
| Distance jumps around | Uneven items, sensor tilted, or the beam hits the box walls. Aim at a flat area; a wider box helps |
| Distance always ~2–3 cm | You're reading the lid or the box wall; check mounting |
| DHT11 works then fails | Reading more than once per second, or a long/loose wire |
| Servo jitters | Shared GND missing, or weak 5V supply |
| Garbage on LCD | Loose SDA/SCL, or bad 5V. Reset the board after fixing |

---

## 9. Suggested team split & timeline

| Week | Work | Who |
|---|---|---|
| 1 | Phases 1–2: parts check, CubeMX + Keil project, blink PC13 | Everyone |
| 2 | Phase 3: tests 1–4 (I2C, LCD, buzzer, DHT11) | Hardware + Firmware |
| 3 | Phase 3: tests 5–7 (ultrasonic, IR, servo) + calibration | Hardware + Firmware |
| 4 | Phase 6 integration, Phase 7 test table | Integration + App |
| 5 | Phase 8: build the box, mount everything, final test, video, report | Everyone |

Use Git: one person owns `main` and others send their changes as branches. Commit after each test passes (e.g. "DHT11 test working").

---

## 10. Explaining the code in your viva (key points)

- **Why TIM4 for microseconds?** `HAL_Delay` only counts milliseconds. DHT11 bits are 26 µs vs 70 µs, and HC-SR04 needs the echo time in µs. TIM4 runs at 1 MHz, so 1 count = 1 µs.
- **Why interrupts are off during DHT11 reads?** An interrupt in the middle could stretch a 26 µs "0" bit so it looks like a "1". The read takes about 4 ms.
- **Servo PWM math:** 72 MHz / (71+1) = 1 MHz. Period 19999+1 = 20 000 µs = 50 Hz. Compare value = pulse width in µs (500 = 0°, 2500 = 180°).
- **Distance math:** sound travels 343 m/s = 0.0343 cm/µs, and the echo goes there and back, so ÷2. The code uses integer mm: `mm = us × 343 / 2000`.
- **Why non-blocking?** If the loop waited inside `HAL_Delay(3000)` for the lid, the LCD and sensors would freeze. Comparing `HAL_GetTick()` timestamps lets every task keep running.
- **Debounce:** the IR output must stay the same for 40 ms before it counts, which filters out flicker.
