# START HERE: Smart Storage Inventory Management System

Read **Guide/Install_and_Run_Guide.pdf** (19 pages). It covers everything: installing the software, wiring, generating the project, Keil settings, flashing, tests, calibration and fixing errors.

## The short version
1. Unzip to a short path with no spaces, e.g. `D:\CSE331L\`
2. Install STM32CubeMX (+ STM32F1 package), Keil uVision 5 (+ STM32F1xx_DFP pack) and ST-LINK Utility. See guide section 3.
3. Wire the ST-LINK and set the BOOT0 jumper = 0. See guide sections 5–6 and `Images/`.
4. Double-click `Smart_Storage/Smart_Storage.ioc` → **GENERATE CODE** → **Open Project**.
5. In Keil: right-click **Application/User/Core** → **Add Existing Files** → add the 10 `.c` files in `Core/Src` (all except main.c).
6. Magic wand: Use MicroLIB · Create HEX File · ST-Link Debugger (SW, Reset and Run).
7. In `main.c` set `APP_MODE` → **F7** (build) → **F8** (flash). Test each part (guide section 10), then run `APP_MODE_FULL_SYSTEM`.

## Folders
| Folder | Contents |
|---|---|
| `Smart_Storage/` | The project: pre-configured `.ioc` + all source code |
| `Guide/` | Install & Run Guide (PDF + HTML), visual guide with diagrams, original project plan |
| `Images/` | 9 diagrams (wiring, pinout, ST-LINK, Keil, checklist…) for viewing and for your report |
| `Firmware_for_GitHub/` | The code organised by module + `.gitignore`, ready to upload |
| `LINKS.md` | Software download links + GitHub reference repos + how to upload to GitHub |
