# Bruce Arcade (standalone games firmware)

This is an independent games-only PlatformIO project. It does not include Bruce networking, RF, RFID, IR, or other utility features and does not replace the Bruce firmware.

## Hardware
- ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM)
- 1.3-inch SH1106 128x64 I2C OLED, address 0x3C
- OLED SDA GPIO8, SCL GPIO18
- Six active-LOW buttons, each wired between its GPIO and GND:
  - UP GPIO15, DOWN GPIO16, LEFT GPIO38, RIGHT GPIO39
  - OK GPIO40, BACK GPIO41
- All buttons use INPUT_PULLUP; no SD card is required.

## Games
Dino Run, Space Defender, Tetris, Road Racer, Cave Copter, Snake, Breakout, Pong vs AI, Flappy, Simon, Cricket, Bounce Ball, Temple Dash, Memory Match, Whack-a-Mole, and Mini Golf. Settings and Hardware Test are also available. Best scores are stored in ESP32 NVS.

## Controls
- Menu: LEFT/RIGHT select, OK opens the game card.
- In games: use the directions and OK as shown on each intro card.
- Hold BACK to open the pause menu; BACK returns from the intro card.
- Memory Match: arrows move, OK flips a card.
- Whack-a-Mole: arrows move the cursor, OK hits the target.
- Mini Golf: arrows aim, OK shoots.

## Build
From this directory:
```sh
pio run -e esp32-s3-devkitc-1
```
