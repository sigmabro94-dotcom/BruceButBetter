#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <driver/i2s.h>
#include <math.h>
#include "config.h"

#ifndef ESP_ARDUINO_VERSION_MAJOR
#define ESP_ARDUINO_VERSION_MAJOR 2
#endif

#define FONT_S u8g2_font_5x7_tf
#define FONT_M u8g2_font_6x10_tf
// colour shortcuts: fx(SFX_COIN, C_GOLD, 80)
#define C_GOOD   0,255,0
#define C_BAD    255,0,0
#define C_GOLD   255,190,0
#define C_CYAN   0,200,255
#define C_WHITE  255,255,255
#define C_PURPLE 170,0,255
#define C_ORANGE 255,100,0

static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline bool hitBox(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
static bool gotoMenu = false;   // a game sets this to go back to the launcher

static void applyDisplaySettings();

static void displayInit() {
  Wire.begin(PIN_SDA, PIN_SCL);
  u8g2.begin();
  u8g2.setBusClock(I2C_HZ);
  applyDisplaySettings();
  u8g2.setFont(FONT_M);
}
static void textC(const char* s, int y) { u8g2.drawStr((128 - u8g2.getStrWidth(s)) / 2, y, s); }

// ================================================================ settings (saved in flash)
struct Cfg { bool sound; uint8_t led; bool buzzActive; uint8_t brightness; uint8_t repeat; uint8_t difficulty; uint8_t volume; };
static Cfg cfg = {true, 0, false, 200, 1, 1, 70};
static const uint8_t LED_LEVELS[4] = {0, 12, 40, 110};
static const uint8_t BRIGHTNESS_LEVELS[10] = {26, 51, 77, 102, 128, 153, 179, 204, 230, 255};
static const char* const REPEAT_NAMES[3] = {"SLOW", "NORMAL", "FAST"};
static void applyDisplaySettings() {
  u8g2.setContrast(BRIGHTNESS_LEVELS[cfg.brightness > 9 ? 7 : cfg.brightness]);
}
static void cfgLoad() {
  Preferences p; p.begin("cfg", false);
  cfg.sound = p.getBool("sound", true);
  cfg.led = 0; cfg.buzzActive = false;
  cfg.brightness = p.getUChar("bright", 7);
  cfg.repeat = p.getUChar("repeat", 1);
  cfg.difficulty = p.getUChar("diff", 1);
  cfg.volume = p.getUChar("volume", 70);
  p.end();
  if (cfg.brightness > 9) cfg.brightness = 7;
  if (cfg.repeat > 2) cfg.repeat = 1;
  if (cfg.difficulty > 2) cfg.difficulty = 1;
  if (cfg.volume > 100) cfg.volume = 70;
}
static void cfgSave() {
  Preferences p; p.begin("cfg", false);
  p.putUChar("bright", cfg.brightness);
  p.putUChar("repeat", cfg.repeat);
  p.putUChar("diff", cfg.difficulty);
  p.putBool("sound", cfg.sound); p.putUChar("volume", cfg.volume);
  p.end();
}

// ================================================================ digital six-button input (ESP32-S3)
struct Input {
  int8_t dx, dy, px, py, rx, ry, ax, ay;
  bool a, b, sw, touch;
  bool aP, bP, swP, touchP;
};
static Input in;
static void inputInit() {
  pinMode(PIN_UP, INPUT_PULLUP); pinMode(PIN_DOWN, INPUT_PULLUP);
  pinMode(PIN_LEFT, INPUT_PULLUP); pinMode(PIN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_OK, INPUT_PULLUP); pinMode(PIN_BACK, INPUT_PULLUP);
}
static void inputUpdate() {
  static bool pu=false,pd=false,pl=false,pr=false,pa=false,pb=false;
  static int8_t rpx=0,rpy=0; static uint32_t nx=0,ny=0,backAt=0; static bool pauseFired=false;
  in.dx = (digitalRead(PIN_RIGHT)==LOW) - (digitalRead(PIN_LEFT)==LOW);
  in.dy = (digitalRead(PIN_DOWN)==LOW) - (digitalRead(PIN_UP)==LOW);
  in.px = (in.dx && in.dx != (int8_t)(pr-pl)) ? in.dx : 0;
  in.py = (in.dy && in.dy != (int8_t)(pd-pu)) ? in.dy : 0;
  pr = in.dx>0; pl = in.dx<0; pd = in.dy>0; pu = in.dy<0;
  in.ax = in.dx * 100; in.ay = in.dy * 100;
  auto repeat = [](int8_t d,int8_t &prev,uint32_t &next,int8_t &out) {
    out=0; uint32_t now=millis(); if(!d){prev=0;return;}
    if(d!=prev){prev=d;out=d;next=now+(cfg.repeat==0?360:(cfg.repeat==2?120:220));} else if((int32_t)(now-next)>=0){out=d;next=now+(cfg.repeat==0?150:(cfg.repeat==2?45:90));}
  };
  repeat(in.dx,rpx,nx,in.rx); repeat(in.dy,rpy,ny,in.ry);
  in.a = digitalRead(PIN_OK)==LOW; in.aP=in.a&&!pa; pa=in.a;
  in.b = digitalRead(PIN_BACK)==LOW; in.bP=in.b&&!pb; pb=in.b;
  in.sw=in.b; in.swP=false;
  if(in.b){ if(!backAt) backAt=millis(); if(!pauseFired && millis()-backAt>=700){in.swP=true;pauseFired=true;} }
  else {backAt=0;pauseFired=false;}
  in.touch=false; in.touchP=false;
}

// ================================================================ sound engine
// Tones are kept in the 1.5-4.2 kHz range: small buzzers are LOUD there and very quiet below ~1 kHz.
enum Sfx : uint8_t { SFX_NONE, SFX_MOVE, SFX_SELECT, SFX_BACK, SFX_JUMP, SFX_COIN, SFX_HIT, SFX_SHOOT,
                     SFX_BOOM, SFX_POWER, SFX_LEVEL, SFX_OVER, SFX_BEST, SFX_START, SFX_LINE, SFX_DUCK, SFX_BOOT, SFX_COUNT };
struct Note { uint16_t f, ms; };   // {0,0} ends a sequence
static const Note S_MOVE[]   = {{2600,10},{0,0}};
static const Note S_SELECT[] = {{2200,35},{3200,55},{0,0}};
static const Note S_BACK[]   = {{3000,35},{2000,55},{0,0}};
static const Note S_JUMP[]   = {{1800,22},{2600,32},{0,0}};
static const Note S_COIN[]   = {{3300,30},{4200,80},{0,0}};
static const Note S_HIT[]    = {{2200,40},{1400,60},{900,110},{0,0}};
static const Note S_SHOOT[]  = {{3900,12},{3000,12},{0,0}};
static const Note S_BOOM[]   = {{1500,35},{900,45},{500,70},{300,120},{0,0}};
static const Note S_POWER[]  = {{2000,40},{2600,40},{3200,40},{3900,90},{0,0}};
static const Note S_LEVEL[]  = {{2200,70},{2800,70},{3400,70},{4200,150},{0,0}};
static const Note S_OVER[]   = {{2600,130},{2100,130},{1700,130},{1100,320},{0,0}};
static const Note S_BEST[]   = {{2500,90},{3100,90},{3700,90},{3100,70},{4200,250},{0,0}};
static const Note S_START[]  = {{2200,60},{3000,60},{4000,100},{0,0}};
static const Note S_LINE[]   = {{2800,50},{3400,50},{4000,110},{0,0}};
static const Note S_DUCK[]   = {{1500,20},{1100,25},{0,0}};
static const Note S_BOOT[]   = {{1700,70},{2300,70},{2900,70},{0,40},{3400,60},{4200,220},{0,0}};
static const Note* const SFX_TAB[] = {nullptr, S_MOVE, S_SELECT, S_BACK, S_JUMP, S_COIN, S_HIT, S_SHOOT,
                                      S_BOOM, S_POWER, S_LEVEL, S_OVER, S_BEST, S_START, S_LINE, S_DUCK, S_BOOT};
static const uint8_t SFX_PRI[] = {0, 1, 2, 2, 1, 2, 2, 0, 2, 2, 3, 3, 3, 2, 2, 1, 3};
static_assert(sizeof(SFX_TAB) / sizeof(SFX_TAB[0]) == SFX_COUNT, "sfx table size");

static const Note* seq = nullptr; static uint32_t seqNext = 0; static uint8_t seqPri = 0;
static Note dynNote[2];

static bool audioReady = false;
static void audioInit() {
 if(audioReady)return;
 i2s_config_t c={}; c.mode=(i2s_mode_t)(I2S_MODE_MASTER|I2S_MODE_TX); c.sample_rate=22050;
 c.bits_per_sample=I2S_BITS_PER_SAMPLE_16BIT; c.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;
 c.communication_format=I2S_COMM_FORMAT_STAND_I2S; c.intr_alloc_flags=0;
 c.dma_buf_count=12; c.dma_buf_len=512; c.use_apll=false; c.tx_desc_auto_clear=true; c.fixed_mclk=0;
 if(i2s_driver_install(I2S_NUM_0,&c,0,nullptr)!=ESP_OK)return;
 i2s_pin_config_t pins={}; pins.bck_io_num=4; pins.ws_io_num=5; pins.data_out_num=6; pins.data_in_num=I2S_PIN_NO_CHANGE;
 if(i2s_set_pin(I2S_NUM_0,&pins)!=ESP_OK){i2s_driver_uninstall(I2S_NUM_0);return;}
 i2s_zero_dma_buffer(I2S_NUM_0); audioReady=true;
}
static void toneWrite(uint16_t f) {
 if(!audioReady)return;
 static int16_t pcm[440]; const size_t frames=110;
 if(!f){i2s_zero_dma_buffer(I2S_NUM_0);return;}
 static float phase=0; const float step=6.2831853f*(float)f/22050.0f;
 const float amp=5000.0f*cfg.volume/100.0f;
 for(size_t i=0;i<frames;i++){int16_t v=(int16_t)(sinf(phase)*amp);phase+=step;if(phase>=6.2831853f)phase-=6.2831853f;pcm[i*2]=v;pcm[i*2+1]=v;}
 size_t written=0; i2s_write(I2S_NUM_0,pcm,frames*4,&written,pdMS_TO_TICKS(20));
}

static void audioStop() { seq = nullptr; seqPri = 0; toneWrite(0); }
static void sfxPlay(const Note* s, uint8_t pri) {
  if (!cfg.sound || !s) return;
  if (seq && pri < seqPri) return;
  seq = s; seqPri = pri; toneWrite(s->f); seqNext = millis() + s->ms;
}
static void sfx(Sfx id) { sfxPlay(SFX_TAB[id], SFX_PRI[id]); }
static void sfxTone(uint16_t f, uint16_t ms) { dynNote[0] = {f, ms}; dynNote[1] = {0, 0}; sfxPlay(dynNote, 2); }
static void audioUpdate() {
  if (!seq || (int32_t)(millis() - seqNext) < 0) return;
  seq++;
  if (seq->ms == 0) { seq = nullptr; seqPri = 0; toneWrite(0); }
  else { toneWrite(seq->f); seqNext += seq->ms; }
}

// ================================================================ LED (WS2812) - synced with sound via fx()
static uint8_t ledBase[3] = {0, 0, 0};
static int16_t ledCur[3] = {-1, -1, -1};
static uint32_t ledFlashEnd = 0;
static void ledApply(uint8_t r, uint8_t g, uint8_t b) { (void)r; (void)g; (void)b; }

static void ledReset() { ledCur[0] = ledCur[1] = ledCur[2] = -1; ledApply(ledBase[0], ledBase[1], ledBase[2]); }
static void ledSetBase(uint8_t r, uint8_t g, uint8_t b) { ledBase[0] = r; ledBase[1] = g; ledBase[2] = b; if (!ledFlashEnd) ledApply(r, g, b); }
static void ledFlash(uint8_t r, uint8_t g, uint8_t b, uint16_t ms) { ledApply(r, g, b); ledFlashEnd = millis() + ms; }
static void ledUpdate() {
  if (ledFlashEnd && (int32_t)(millis() - ledFlashEnd) >= 0) { ledFlashEnd = 0; ledApply(ledBase[0], ledBase[1], ledBase[2]); }
}
// one call = sound + LED flash together
static void fx(Sfx s, uint8_t r, uint8_t g, uint8_t b, uint16_t ms = 120) { sfx(s); ledFlash(r, g, b, ms); }

// ================================================================ high scores
static uint16_t hiGet(uint8_t id) {
  char k[8]; snprintf(k, sizeof k, "g%u", id);
  Preferences p; p.begin("hs", false); uint16_t v = p.getUShort(k, 0); p.end(); return v;
}
static void hiSet(uint8_t id, uint16_t v) {
  char k[8]; snprintf(k, sizeof k, "g%u", id);
  Preferences p; p.begin("hs", false); p.putUShort(k, v); p.end();
}

// ================================================================ UI helpers
static char toastMsg[20]; static uint32_t toastUntil = 0;
static char bannerMsg[16]; static uint32_t bannerUntil = 0;
static void toast(const char* m) { strncpy(toastMsg, m, 19); toastMsg[19] = 0; toastUntil = millis() + 1300; }
static void banner(const char* m) { strncpy(bannerMsg, m, 15); bannerMsg[15] = 0; bannerUntil = millis() + 1300; }
static void bannerLevel(uint16_t lv) { char b[16]; snprintf(b, sizeof b, "LEVEL %u", lv); banner(b); }
static void toastDraw() {
  if (!toastUntil) return;
  if ((int32_t)(millis() - toastUntil) >= 0) { toastUntil = 0; return; }
  u8g2.setFont(FONT_S); int w = u8g2.getStrWidth(toastMsg) + 8, x = (128 - w) / 2;
  u8g2.setDrawColor(0); u8g2.drawBox(x, 52, w, 11); u8g2.setDrawColor(1);
  u8g2.drawFrame(x, 52, w, 11); u8g2.drawStr(x + 4, 60, toastMsg);
}
static void bannerDraw() {
  if (!bannerUntil) return;
  if ((int32_t)(millis() - bannerUntil) >= 0) { bannerUntil = 0; return; }
  u8g2.setFont(FONT_M); int w = u8g2.getStrWidth(bannerMsg) + 14, x = (128 - w) / 2;
  u8g2.setDrawColor(0); u8g2.drawBox(x, 22, w, 18); u8g2.setDrawColor(1);
  u8g2.drawFrame(x, 22, w, 18); textC(bannerMsg, 35);
}
static void drawSpeaker(int x, int y, bool on) {   // 9x7 icon in the current draw colour
  u8g2.drawBox(x, y + 2, 2, 3); u8g2.drawBox(x + 2, y + 1, 1, 5); u8g2.drawBox(x + 3, y, 1, 7);
  if (on) { u8g2.drawPixel(x + 5, y + 2); u8g2.drawPixel(x + 5, y + 4); u8g2.drawPixel(x + 6, y + 1); u8g2.drawPixel(x + 6, y + 5); }
  else { for (int i = 0; i < 4; i++) { u8g2.drawPixel(x + 5 + i, y + 1 + i); u8g2.drawPixel(x + 5 + i, y + 5 - i); } }
}
static void overlay(const char* l1, const char* l2) {
  u8g2.setDrawColor(0); u8g2.drawBox(14, 16, 100, 32);
  u8g2.setDrawColor(1); u8g2.drawFrame(14, 16, 100, 32);
  u8g2.setFont(FONT_M); textC(l1, 31); u8g2.setFont(FONT_S); textC(l2, 42);
}

// ---- common "run finished" handling
static uint32_t overAt = 0; static bool newBest = false;
static void endRun(uint8_t id, uint16_t score, uint16_t &hi) {
  newBest = score > hi; if (newBest) { hi = score; hiSet(id, score); }
  overAt = millis();
  if (newBest) fx(SFX_BEST, C_GOLD, 700); else fx(SFX_OVER, C_BAD, 500);
}
static bool overKeys() {                 // true = restart. B goes back to the menu.
  if (millis() - overAt < 500) return false;
  if (in.bP) { gotoMenu = true; return false; }
  return in.aP;
}
static void overBox(uint16_t score, uint16_t hi) {
  u8g2.setDrawColor(0); u8g2.drawBox(10, 8, 108, 48);
  u8g2.setDrawColor(1); u8g2.drawFrame(10, 8, 108, 48);
  char b[28]; u8g2.setFont(FONT_M); textC("GAME OVER", 20);
  u8g2.setFont(FONT_S); snprintf(b, sizeof b, "SCORE %u   BEST %u", score, hi); textC(b, 30);
  if (newBest && ((millis() / 300) & 1)) textC("* NEW BEST! *", 39);
  textC("A:again   B:menu", 51);
}
