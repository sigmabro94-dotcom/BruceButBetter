#include "core/display.h"
#include "core/powerSave.h"
#include "core/utils.h"
#include "single_button.h"
#include <Wire.h>
#include <interface.h>

/***************************************************************************************
** Function name: _setup_gpio()
** Description:   Initial hardware setup called before tft.init()
***************************************************************************************/
void _setup_gpio() {
    // Start I2C: shared bus for OLED (0x3C) + PN532 (0x24) + Si5351 (0x60)
    Wire.begin(GROVE_SDA, GROVE_SCL);
    // Fast-mode I2C (400kHz): speeds up OLED rendering. All devices on the
    // bus (SH1106, PN532, Si5351) support 400kHz.
    Wire.setClock(400000);

    // Hold SPI chip-select pins high to avoid bus contention
    pinMode(CC1101_SS_PIN, OUTPUT);
    digitalWrite(CC1101_SS_PIN, HIGH);
    pinMode(NRF24_SS_PIN, OUTPUT);
    digitalWrite(NRF24_SS_PIN, HIGH);
#ifdef NRF24_2_SS_PIN
    // Radio 2 shares MISO: a floating/LOW CSN can corrupt radio 1's first probe.
    pinMode(NRF24_2_SS_PIN, OUTPUT);
    digitalWrite(NRF24_2_SS_PIN, HIGH);
#endif
    pinMode(NRF24_CE_PIN, OUTPUT);
    digitalWrite(NRF24_CE_PIN, LOW);
#ifdef NRF24_2_CE_PIN
    pinMode(NRF24_2_CE_PIN, OUTPUT);
    digitalWrite(NRF24_2_CE_PIN, LOW);
#endif
    pinMode(SDCARD_CS, OUTPUT);
    digitalWrite(SDCARD_CS, HIGH);

    // The single button is active-LOW with the internal pull-up enabled.
    pinMode(SEL_BTN, INPUT_PULLUP);

    // Mark CC1101 as the default RF module
    bruceConfigPins.rfModule = CC1101_SPI_MODULE;
    bruceConfigPins.irRx     = RXLED;
}

/***************************************************************************************
** Function name: getBattery()
** Description:   No battery present, always return 0
***************************************************************************************/
int getBattery() { return 0; }

/***************************************************************************************
** Function name: isCharging()
***************************************************************************************/
bool isCharging() { return false; }

/***************************************************************************************
** Function name: _setBrightness()
** Description:   OLED has no built-in brightness control
***************************************************************************************/
void _setBrightness(uint8_t brightval) { (void)brightval; }

/***************************************************************************************
** Function name: InputHandler()
** Description:   One active-LOW button with internal pull-up.
**                Short press: next, double press: back, 1000 ms hold: select.
***************************************************************************************/
void InputHandler(void) {
    static SingleButtonGesture button;
    static bool buttonWasDown = false;
    static bool suppressGesture = false;
    const uint32_t now = millis();

    const auto events = button.update(digitalRead(SEL_BTN) == BTN_ACT, now);
    if (button.pressed() && !buttonWasDown) suppressGesture = wakeUpScreen();
    buttonWasDown = button.pressed();

    if (!suppressGesture && (events.next || events.back || events.select)) {
        AnyKeyPress = true;
        if (events.next) NextPress = true;
        if (events.back) EscPress = true;
        if (events.select) SelPress = true;
    }
    if (suppressGesture && button.idle()) suppressGesture = false;
}

/***************************************************************************************
** Function name: powerOff()
** Description:   Enter deep sleep. GPIO38 is not an RTC wake-up pin on the ESP32-S3,
**                so restart or reset the board to wake it.
***************************************************************************************/
void powerOff() {
    // The OLED keeps its last frame while the ESP32 sleeps, so blank it first.
    tft.fillScreen(TFT_BLACK);
    Serial.println("powerOff: GPIO38 cannot wake the ESP32-S3 from deep sleep; reset to wake");
    esp_deep_sleep_start();
}

/***************************************************************************************
** Function name: checkReboot()
** Description:   No two-button reboot shortcut is available on this board.
***************************************************************************************/
void checkReboot() {}
