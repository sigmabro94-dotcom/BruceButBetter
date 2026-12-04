# ESP32 Arcade (standalone)

This is a separate PlatformIO project; it does not replace or modify Bruce firmware.

## Target hardware
- ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM)
- 128x64 SH1106 I2C OLED, address 0x3C
- SDA GPIO17, SCL GPIO18 (matches `boards/ESP-General` in BruceButBetter)
- One active-low button on GPIO38, wired to GND with INPUT_PULLUP (matches the repository's current `HAS_1_BUTTON` definition)

## Controls
- Menu: tap to move to next game; hold to launch.
- In games: tap for the game action; hold to return to menu.
- Game over: tap returns to menu.
- Best scores are stored in ESP32 NVS; no MicroSD is used.

## Games in this initial build
Snake, Flappy, Dodge, and Reaction Test.

## Build
From this directory with PlatformIO:
```sh
pio run -e esp32-s3-devkitc-1
```
The firmware is built independently from the Bruce source tree.
