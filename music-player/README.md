# ESP32-S3 Wi-Fi Music Player

Separate firmware project for the YD ESP32-S3 N16R8, SH1106 OLED and MAX98357A I2S amplifier.

## Hardware
- ESP32-S3 N16R8 (16MB flash, 8MB OPI PSRAM)
- SH1106 128x64 OLED: SDA GPIO8, SCL GPIO18, VCC 3.3V, GND
- MAX98357A: BCLK GPIO4, LRC/WS GPIO5, DIN GPIO6, VIN to suitable supply, GND common
- Speaker connected to amplifier speaker outputs (not directly to ESP32)
- Buttons active LOW to GND: UP15, DOWN16, LEFT38, RIGHT39, OK40, BACK41

## Phone setup
1. Flash the full-flash image at address 0x0.
2. Connect phone Wi-Fi to **ESP32-MUSIC**, password **music1234**.
3. Open **http://192.168.4.1** in the phone browser.
4. Upload supported audio files from the phone and tap Play.
5. To use internet radio, enter a direct audio-stream URL in the web page.
6. For internet access, enter a nearby Wi-Fi or phone-hotspot name and password on the page. The ESP32 keeps its setup hotspot running.

The local upload library uses the on-board LittleFS partition. No SD card is required. The custom partition table allocates 8MB to the app and the remaining flash to LittleFS.

## Buttons
- UP/DOWN: volume up/down
- LEFT/RIGHT: previous/next saved song
- OK: play/pause
- BACK: stop

## Notes
- The phone uploads songs to the ESP32 over its local Wi-Fi access point; songs are stored in LittleFS.
- Internet radio requires the ESP32 to also join a Wi-Fi network with internet access. A direct stream URL is required; ordinary webpage URLs are not audio streams.
- This is a separate firmware branch and does not overwrite the arcade branch.
- The MAX98357A is a mono amplifier. Use a suitable speaker and stable supply.


Builds are checked automatically by the ESP32-S3 Music Player GitHub Actions workflow.

Build retry after pinning the audio library release tag.
