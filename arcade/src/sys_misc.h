#pragma once
// Settings menu for ESP32-S3 + SH1106 + six buttons.
static uint8_t stSel = 0, stHold = 0;
static void stInit() { stSel = 0; stHold = 0; }
static void stChange(int dir) {
  switch (stSel) {
    case 0:
      cfg.brightness = (cfg.brightness + 10 + dir) % 10;
      applyDisplaySettings(); cfgSave(); sfx(SFX_MOVE); break;
    case 1:
      cfg.repeat = (cfg.repeat + 3 + dir) % 3;
      cfgSave(); sfx(SFX_MOVE); break;
    case 2: cfg.sound=!cfg.sound; cfgSave(); if(!cfg.sound)audioStop(); else sfx(SFX_SELECT); break;
    case 3: cfg.volume=(uint8_t)constrain((int)cfg.volume+dir*10,0,100); cfgSave(); sfx(SFX_MOVE); break;
  }
}
static void stUpdate() {
  const uint8_t N = 6;
  if (in.py < 0) { stSel = (stSel + N - 1) % N; sfx(SFX_MOVE); }
  if (in.py > 0) { stSel = (stSel + 1) % N; sfx(SFX_MOVE); }
  if (in.bP) { gotoMenu = true; return; }
  if (stSel == 0 || stSel == 1) {
    if (in.px < 0) stChange(-1);
    if (in.px > 0 || in.aP) stChange(1);
  } else if (stSel == 2 && in.aP) { stChange(1);
  } else if (stSel == 3) { if(in.px<0)stChange(-1); if(in.px>0)stChange(1);
  } else if (stSel == 4) {
    if (in.px < 0) { cfg.difficulty = (cfg.difficulty + 2) % 3; cfgSave(); sfx(SFX_MOVE); }
    if (in.px > 0 || in.aP) { cfg.difficulty = (cfg.difficulty + 1) % 3; cfgSave(); sfx(SFX_MOVE); }
  } else if (stSel == 5) {
    if (in.a) { if (stHold < 30) ++stHold; }
    else if (stHold) {
      if (stHold >= 30) { for (uint8_t i = 0; i < 21; i++) hiSet(i, 0); toast("SCORES CLEARED"); }
      stHold = 0;
    }
  }
}
static void stDraw() {
  char v[16];
  u8g2.setFont(FONT_S); u8g2.setDrawColor(1); u8g2.drawBox(0, 0, 128, 9); u8g2.setDrawColor(0);
  u8g2.drawStr(2, 7, "SETTINGS"); u8g2.drawStr(96, 7, "BACK"); u8g2.setDrawColor(1);
  const char* const lab[6] = {"OLED brightness", "Button repeat", "Game audio", "Audio volume", "Difficulty", "Reset scores"};
  for (uint8_t i = 0; i < 6; i++) {
    int y = 15 + i * 8; bool on = (i == stSel);
    if (on) u8g2.drawBox(0, y - 8, 128, 10);
    u8g2.setDrawColor(on ? 0 : 1); u8g2.drawStr(3, y, lab[i]);
    v[0] = 0;
    if (i == 0) { snprintf(v, sizeof v, "%u%%", (cfg.brightness + 1) * 10); }
    else if (i == 1) { strcpy(v, REPEAT_NAMES[cfg.repeat]); }
    else if (i == 2) { strcpy(v, cfg.sound ? (audioReady ? "ON" : "I2S FAIL") : "OFF"); }
    else if (i == 3) { snprintf(v, sizeof v, "%u%%", cfg.volume); }
    else if (i == 4) { strcpy(v, cfg.difficulty == 0 ? "EASY" : (cfg.difficulty == 1 ? "NORMAL" : "HARD")); }
    else { strcpy(v, stHold ? "HOLD..." : "HOLD OK"); }
    u8g2.drawStr(125 - u8g2.getStrWidth(v), y, v);
    u8g2.setDrawColor(1);
    if (i == 5 && stHold) { int w = stHold * 4; if (w > 120) w = 120; u8g2.drawBox(4, y + 2, w, 1); }
  }
  u8g2.setFont(FONT_S); u8g2.drawStr(2, 63, "LEFT/RIGHT: change  OK: select");
}
static void stIcon(int x, int y) {
  u8g2.drawCircle(x + 16, y + 16, 8); u8g2.drawDisc(x + 16, y + 16, 3);
  for (int i = 0; i < 8; i++) { float a = i * 0.7854f; u8g2.drawBox(x + 15 + (int)(cosf(a) * 12), y + 15 + (int)(sinf(a) * 12), 3, 3); }
}
// Hardware test
static void tsInit() {}
static void tsUpdate() { if (in.bP) gotoMenu = true; }
static void tsDraw() {
  char b[28]; u8g2.setFont(FONT_S); textC("BUTTON TEST", 7);
  snprintf(b, sizeof b, "DX:%2d DY:%2d", in.dx, in.dy); u8g2.drawStr(2, 20, b);
  snprintf(b, sizeof b, "OK:%d BACK:%d", in.a, in.b); u8g2.drawStr(2, 32, b);
  u8g2.drawStr(2, 45, "UP/DN/LT/RT = MOVE");
  u8g2.drawStr(2, 58, "BACK = EXIT");
}
static void tsIcon(int x, int y) {
  u8g2.drawBox(x + 4, y + 22, 24, 6); u8g2.drawBox(x + 14, y + 10, 4, 12); u8g2.drawDisc(x + 16, y + 8, 5);
  u8g2.drawFrame(x + 2, y + 2, 5, 5); u8g2.drawFrame(x + 25, y + 2, 5, 5);
}
