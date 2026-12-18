# Links

## Software (from your course list)
| Software | Link | Notes |
|---|---|---|
| STM32CubeMX | https://www.st.com/en/development-tools/stm32cubemx.html | Free ST account needed to download |
| ST-Link Utility | https://www.st.com/en/development-tools/stsw-link004.html | Includes the ST-Link USB driver. ST now recommends STM32CubeProgrammer instead, but ST-Link Utility still works for the Blue Pill |
| Keil uVision 5 (MDK) | https://www.keil.com/demo/eval/arm.html | Without a licence it runs as MDK-Lite (32 KB code limit, which this project fits). The free non-commercial MDK Community licence removes the limit (Arm Compiler 6 only): https://www.keil.arm.com/mdk-community/ |
| ST-Link driver (if needed) | https://www.st.com/en/development-tools/stsw-link009.html | Only if Device Manager shows a warning sign |

## GitHub reference code (from the project plan)
These are other people's projects to study. They are **not** drop-in code for this exact project, because the pins, IDE and HAL versions differ. The firmware in this zip is the complete code for your system.

| Repo | Checked? | What to study |
|---|---|---|
| https://github.com/rubin-khadka/STM32_DHT11_LCD16x2 | Yes. Blue Pill, DHT11 + 16x2 I2C LCD, built with STM32CubeIDE, MIT licence | `Core/Src/dht11.c` and `Core/Src/i2c_lcd.c`. Compare with our `dht11.c` / `lcd.c` |
| https://github.com/ROHANSHAJ/STM32F103C8T6_PROJECTS | Yes. Blue Pill examples, MIT licence. Folders include `IRSensor`, `LCD16X2_I2C`, `Ultrasonic_I2C_16x2LCD`, `pwm_UartSerial` | Individual peripheral examples (IR, LCD, ultrasonic, PWM) |
| https://github.com/Akritikumari3/STM32-Conveyor-Sorting-System | Yes. Blue Pill + HC-SR04 + servo + I2C LCD, built for the Wokwi simulator. No licence shown | Servo PWM and state-machine idea |
| https://github.com/mrinoye/STM32-Smart-Home-Automation-and-Safety | Not checked (page couldn't be fetched) | Multi-sensor integration |
| https://github.com/ZAN-Tech-bd/smart-food-monitoring | Not checked (page couldn't be fetched) | Overall storage-monitoring concept |

If you copy anything from a repo, keep its licence notice and mention it in your report.

## Put your own code on GitHub (for the "GitHub repository" deliverable)
**Easiest (website only):**
1. github.com → **New repository** → name `Smart-Storage-Inventory-STM32` → Public → tick *Add a README* → Create.
2. **Add file → Upload files** → drag in the *contents* of `Firmware_for_GitHub/` (the Application, Core and Drivers folders, README.md, .gitignore) → **Commit changes**.
3. Add the PNGs from `Images/` to a `docs/` folder the same way, so the README can show the wiring diagram.

**With Git (command line, from your full CubeMX/Keil project folder):**
```
git init
git add .
git commit -m "Smart storage firmware: drivers, inventory logic, tests"
git branch -M main
git remote add origin https://github.com/<your-username>/Smart-Storage-Inventory-STM32.git
git push -u origin main
```
The included `.gitignore` keeps Keil build junk (`.o`, `.axf`, `.hex`…) out of the repo.
