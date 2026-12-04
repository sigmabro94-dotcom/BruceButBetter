#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>

// Hardware follows boards/ESP-General in BruceButBetter:
// SH1106 128x64 OLED, SDA=17, SCL=18, active-low button GPIO38.
static constexpr int OLED_SDA = 17;
static constexpr int OLED_SCL = 18;
static constexpr int BUTTON_PIN = 38;
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Preferences prefs;

enum Screen { MENU, SNAKE, FLAPPY, DODGE, REACTION };
Screen screen = MENU;
const char* gameNames[] = {"Snake", "Flappy", "Dodge", "Reaction"};
int menuIndex = 0;
bool lastRaw = HIGH, stable = HIGH;
uint32_t rawChangedAt = 0, pressedAt = 0, lastActionAt = 0;
bool shortEvent = false, longEvent = false;
uint16_t bestScore[4] = {0,0,0,0};
int score = 0;
bool gameOver = false;

void buttonUpdate() {
  shortEvent = longEvent = false;
  bool raw = digitalRead(BUTTON_PIN);
  if (raw != lastRaw) { lastRaw = raw; rawChangedAt = millis(); }
  if (millis() - rawChangedAt > 25 && raw != stable) {
    stable = raw;
    if (stable == LOW) { pressedAt = millis(); }
    else if (millis() - pressedAt < 650) shortEvent = true;
  }
  if (stable == LOW && pressedAt && millis() - pressedAt >= 650) {
    longEvent = true; pressedAt = 0;
  }
}
void textCenter(const char* s, int y) {
  oled.drawStr((128 - oled.getStrWidth(s))/2, y, s);
}
void saveBest(int idx) {
  if (score > bestScore[idx]) {
    bestScore[idx] = score;
    char key[4]; snprintf(key, sizeof(key), "b%d", idx);
    prefs.putUShort(key, bestScore[idx]);
  }
}
void showMenu() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  textCenter("ESP32 ARCADE", 11);
  oled.drawHLine(0, 15, 128);
  for (int i=0;i<4;i++) {
    int y=28+i*9;
    if (i==menuIndex) oled.drawBox(4,y-8,120,9);
    oled.setDrawColor(i==menuIndex?0:1);
    oled.drawStr(9,y,gameNames[i]);
    char b[18]; snprintf(b,sizeof(b),"BEST %u",bestScore[i]);
    oled.drawStr(78,y,b);
    oled.setDrawColor(1);
  }
  oled.setFont(u8g2_font_5x7_tf);
  oled.drawStr(2,63,"Tap: next   Hold: play");
  oled.sendBuffer();
}
void finishGame(int idx) {
  saveBest(idx); gameOver=true;
}
void startGame(Screen s) {
  screen=s; score=0; gameOver=false; lastActionAt=millis();
  if (s==SNAKE) {
    // Snake uses one-button steering: each tap turns clockwise.
    extern void resetSnake();
    resetSnake();
  }
}
int sx[100], sy[100], snakeLen=4, dir=1, foodX=8, foodY=4;
void resetSnake() {
  snakeLen=4; dir=1;
  for(int i=0;i<snakeLen;i++){sx[i]=5-i;sy[i]=4;}
  foodX=random(1,15); foodY=random(1,7);
}
void drawSnake() {
  if (!gameOver && millis()-lastActionAt>180) {
    lastActionAt=millis();
    for(int i=snakeLen-1;i>0;i--){sx[i]=sx[i-1];sy[i]=sy[i-1];}
    if(dir==0) sy[0]--; if(dir==1) sx[0]++; if(dir==2) sy[0]++; if(dir==3) sx[0]--;
    if(sx[0]<0||sx[0]>=16||sy[0]<0||sy[0]>=8) finishGame(0);
    for(int i=1;i<snakeLen;i++) if(sx[0]==sx[i]&&sy[0]==sy[i]) finishGame(0);
    if(sx[0]==foodX&&sy[0]==foodY){if(snakeLen<99)snakeLen++;score++;foodX=random(1,15);foodY=random(1,7);}
  }
  oled.clearBuffer();
  for(int i=0;i<snakeLen;i++) oled.drawBox(sx[i]*8,sy[i]*8,7,7);
  oled.drawFrame(foodX*8,foodY*8,7,7);
  oled.setFont(u8g2_font_5x7_tf); char b[16];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(0,7,b);
  if(gameOver){oled.drawBox(22,23,84,20);oled.setDrawColor(0);oled.setFont(u8g2_font_6x12_tf);oled.drawStr(38,36,"GAME OVER");oled.setDrawColor(1);}
  oled.sendBuffer();
}
int birdY=30, birdV=0, pipeX=128, gapY=30; bool pipePassed=false;
void resetFlappy(){birdY=30;birdV=0;pipeX=128;gapY=random(20,45);pipePassed=false;}
void drawFlappy(){
  if(!gameOver){
    birdV+=1; birdY+=birdV/3; pipeX-=2;
    if(pipeX< -8){pipeX=128;gapY=random(18,45);pipePassed=false;}
    if(pipeX<24&&pipeX>10&&!pipePassed){score++;pipePassed=true;}
    if(birdY<2||birdY>62||(pipeX<27&&pipeX>8&&(birdY<gapY-12||birdY>gapY+12)))finishGame(1);
  }
  oled.clearBuffer();oled.drawDisc(20,birdY,3);
  oled.drawBox(pipeX,0,8,max(0,gapY-12));oled.drawBox(pipeX,gapY+12,8,64-(gapY+12));
  oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(0,7,b);
  if(gameOver){oled.setFont(u8g2_font_6x12_tf);textCenter("GAME OVER",36);}
  oled.sendBuffer();
}
int playerX=60, obstacleX=128, obstacleY=30;
void resetDodge(){playerX=60;obstacleX=128;obstacleY=random(12,58);}
void drawDodge(){
  if(!gameOver&&millis()-lastActionAt>35){lastActionAt=millis();obstacleX-=2;if(obstacleX< -5){obstacleX=128;obstacleY=random(10,58);score++;}}
  oled.clearBuffer();oled.drawFrame(0,0,128,64);oled.drawBox(playerX-3,55,7,6);oled.drawBox(obstacleX,obstacleY,6,6);
  if(!gameOver&&obstacleX<playerX+4&&obstacleX>playerX-6&&obstacleY>48)finishGame(2);
  oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(3,8,b);
  if(gameOver){oled.setFont(u8g2_font_6x12_tf);textCenter("GAME OVER",36);}
  oled.sendBuffer();
}
uint32_t reactionStart=0; bool reactionReady=false; bool reactionGo=false;
void resetReaction(){reactionReady=false;reactionGo=false;reactionStart=millis()+random(1500,4000);}
void drawReaction(){
  oled.clearBuffer();oled.setFont(u8g2_font_6x12_tf);
  if(!reactionReady){textCenter("WAIT FOR IT...",30);if(millis()>reactionStart)reactionReady=true;}
  else if(!reactionGo){oled.drawBox(0,0,128,64);oled.setDrawColor(0);textCenter("TAP NOW!",35);oled.setDrawColor(1);reactionGo=true;reactionStart=millis();}
  else {char b[24];snprintf(b,sizeof(b),"%lu ms",(unsigned long)(millis()-reactionStart));textCenter(b,30);}
  oled.sendBuffer();
}
void setup(){
  pinMode(BUTTON_PIN,INPUT_PULLUP);
  Wire.begin(OLED_SDA,OLED_SCL);
  oled.begin();oled.setBusClock(400000);randomSeed(esp_random());
  prefs.begin("arcade",false);
  for(int i=0;i<4;i++){ char key[4]; snprintf(key, sizeof(key), "b%d", i); bestScore[i]=prefs.getUShort(key,0); }
  oled.setFont(u8g2_font_6x12_tf);textCenter("ESP32 ARCADE",30);oled.sendBuffer();delay(700);
}
void loop(){
  buttonUpdate();
  if(screen==MENU){
    if(shortEvent)menuIndex=(menuIndex+1)%4;
    if(longEvent){Screen s=(Screen)(menuIndex+1);startGame(s);if(s==FLAPPY)resetFlappy();if(s==DODGE)resetDodge();if(s==REACTION)resetReaction();}
    showMenu();
  } else {
    int idx=(int)screen-1;
    if(longEvent){screen=MENU;gameOver=false;}
    else if(shortEvent){
      if(gameOver){screen=MENU;gameOver=false;}
      else if(screen==SNAKE)dir=(dir+1)%4;
      else if(screen==FLAPPY)birdV=-7;
      else if(screen==DODGE)playerX=(playerX<90)?playerX+12:24;
      else if(screen==REACTION&&reactionGo){score=millis()-reactionStart;finishGame(3);}
      else if(screen==REACTION&&!reactionReady){score=9999;finishGame(3);}
    }
    if(screen==SNAKE)drawSnake();
    else if(screen==FLAPPY)drawFlappy();
    else if(screen==DODGE)drawDodge();
    else if(screen==REACTION)drawReaction();
  }
  delay(12);
}
