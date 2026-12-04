# Bruce Arcade (standalone games firmware)

This is an independent games-only PlatformIO project. It does not include Bruce networking, RF, RFID, IR, or other utility features and does not replace the Bruce firmware.

## Hardware
- ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM)
- 1.3-inch SH1106 128x64 I2C OLED, address 0x3C
- OLED SDA GPIO17, SCL GPIO18 (BruceButBetter ESP-General configuration)
- Six active-LOW buttons, each wired between its GPIO and GND:
  - UP GPIO15
  - DOWN GPIO16
  - LEFT GPIO38
  - RIGHT GPIO39
  - OK GPIO40
  - BACK GPIO41
- All buttons use INPUT_PULLUP; no SD card is required.

## Games
Snake, Flappy Bird, Dodge, Pong, Breakout, and Reaction Test. Best scores are stored in ESP32 NVS.

## Controls
- Menu: UP/DOWN select, OK start.
- Snake: UP/DOWN/LEFT/RIGHT steer.
- Flappy Bird: OK flap.
- Dodge: LEFT/RIGHT move.
- Pong: UP/DOWN move the player paddle.
- Breakout: LEFT/RIGHT move the paddle.
- Reaction Test: OK when prompted.
- BACK returns to the game menu.

## Build
From this directory:
```sh
pio run -e esp32-s3-devkitc-1
```
The generated firmware is independent of Bruce source code.
