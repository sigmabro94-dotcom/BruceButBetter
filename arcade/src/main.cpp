#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>

// Standalone games firmware for the Bruce-style ESP32-S3 N16R8 build.
// SH1106 OLED: SDA=17, SCL=18. Six active-LOW buttons to GND.
static constexpr int OLED_SDA=17, OLED_SCL=18;
static constexpr int PIN_UP=15, PIN_DOWN=16, PIN_LEFT=38;
static constexpr int PIN_RIGHT=39, PIN_OK=40, PIN_BACK=41;
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0,U8X8_PIN_NONE);
Preferences prefs;

struct Keys { bool up,down,left,right,ok,back; };
Keys key, oldKey;
bool edge(bool now,bool before){return now&&!before;}
void readKeys(){
  oldKey=key;
  key={digitalRead(PIN_UP)==LOW,digitalRead(PIN_DOWN)==LOW,
       digitalRead(PIN_LEFT)==LOW,digitalRead(PIN_RIGHT)==LOW,
       digitalRead(PIN_OK)==LOW,digitalRead(PIN_BACK)==LOW};
}
bool just(bool Keys::*m){return key.*m && !(oldKey.*m);}
void center(const char*s,int y){oled.drawStr((128- oled.getStrWidth(s))/2,y,s);}
enum Game { MENU, SNAKE, FLAPPY, DODGE, PONG, BREAKOUT, REACTION };
Game game=MENU;
const char* names[]={"Snake","Flappy Bird","Dodge","Pong","Breakout","Reaction"};
int selected=0, score=0;
uint16_t best[6]={};
bool over=false;
uint32_t tick=0;
void saveBest(int i){if(score>best[i]){best[i]=score;char k[5];snprintf(k,sizeof(k),"b%d",i);prefs.putUShort(k,best[i]);}}
void endGame(int i){over=true;saveBest(i);}
void header(const char*s){oled.clearBuffer();oled.setFont(u8g2_font_5x7_tf);oled.drawStr(2,7,s);}
void menuDraw(){
  oled.clearBuffer();oled.setFont(u8g2_font_6x12_tf);center("BRUCE ARCADE",10);oled.drawHLine(0,13,128);
  for(int i=0;i<6;i++){int y=23+i*8;if(i==selected)oled.drawBox(2,y-7,124,8);oled.setDrawColor(i==selected?0:1);oled.drawStr(7,y,names[i]);char b[16];snprintf(b,sizeof(b),"%u",best[i]);oled.drawStr(116,y,b);oled.setDrawColor(1);}
  oled.setFont(u8g2_font_5x7_tf);oled.drawStr(2,63,"UP/DN select  OK play  BACK");
  oled.sendBuffer();
}
int sx[90],sy[90],sn=4,dir=1,fx=9,fy=4;
int bx=20,by=30,bv=0,pipeX=128,gap=30;
int dx=60,ox=128,oy=50;
int py=26, ai=26, ballX=64,ballY=32,ballVX=2,ballVY=1;
int paddle=52, bricks[4][10], lives=3;
uint32_t reactionAt=0; bool reactionGo=false, reactionDone=false;
void resetGame(Game g){
  game=g;score=0;over=false;tick=millis();
  if(g==SNAKE){sn=4;dir=1;for(int i=0;i<sn;i++){sx[i]=6-i;sy[i]=4;}fx=random(1,15);fy=random(1,7);}
  if(g==FLAPPY){bx=20;by=30;bv=0;pipeX=128;gap=random(18,45);}
  if(g==DODGE){dx=60;ox=128;oy=random(12,55);}
  if(g==PONG){py=26;ai=26;ballX=64;ballY=32;ballVX=2;ballVY=1;}
  if(g==BREAKOUT){paddle=52;ballX=64;ballY=50;ballVX=2;ballVY=-2;lives=3;for(int y=0;y<4;y++)for(int x=0;x<10;x++)bricks[y][x]=1;}
  if(g==REACTION){reactionAt=millis()+random(1500,4000);reactionGo=false;reactionDone=false;}
}
void drawOver(){
  oled.setDrawColor(1);oled.drawBox(18,21,92,23);oled.setDrawColor(0);oled.setFont(u8g2_font_6x12_tf);center("GAME OVER",31);char b[20];snprintf(b,sizeof(b),"SCORE %d",score);center(b,41);oled.setDrawColor(1);
}
void snake(){
  if(millis()-tick>170&&!over){tick=millis();for(int i=sn-1;i>0;i--){sx[i]=sx[i-1];sy[i]=sy[i-1];}
    if(dir==0)sy[0]--;if(dir==1)sx[0]++;if(dir==2)sy[0]++;if(dir==3)sx[0]--;
    if(sx[0]<0||sx[0]>15||sy[0]<0||sy[0]>7)endGame(0);
    for(int i=1;i<sn;i++)if(sx[0]==sx[i]&&sy[0]==sy[i])endGame(0);
    if(sx[0]==fx&&sy[0]==fy){if(sn<89)sn++;score++;fx=random(1,15);fy=random(1,7);}
  }
  oled.clearBuffer();for(int i=0;i<sn;i++)oled.drawBox(sx[i]*8,sy[i]*8,7,7);oled.drawFrame(fx*8,fy*8,7,7);
  oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(1,7,b);if(over)drawOver();oled.sendBuffer();
}
void flappy(){
  if(!over&&millis()-tick>35){tick=millis();bv+=1;by+=bv/3;pipeX-=2;if(pipeX< -8){pipeX=128;gap=random(18,45);}
    if(pipeX==20)score++;if(by<2||by>62||(pipeX<25&&pipeX>8&&(by<gap-12||by>gap+12)))endGame(1);}
  oled.clearBuffer();oled.drawDisc(20,by,3);oled.drawBox(pipeX,0,8,max(0,gap-12));oled.drawBox(pipeX,gap+12,8,64-gap-12);
  oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(1,7,b);if(over)drawOver();oled.sendBuffer();
}
void dodge(){
  if(!over&&millis()-tick>35){tick=millis();ox-=2;if(ox< -6){ox=128;oy=random(12,55);score++;}if(ox<dx+5&&ox>dx-5&&oy>48)endGame(2);}
  oled.clearBuffer();oled.drawFrame(0,0,128,64);oled.drawBox(dx-4,54,8,7);oled.drawBox(ox,oy,6,6);
  oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(2,8,b);if(over)drawOver();oled.sendBuffer();
}
void pong(){
  if(!over&&millis()-tick>25){tick=millis();if(key.up)py=max(0,py-3);if(key.down)py=min(48,py+3);ai+=((ballY+3)-(ai+8))/5;
    ballX+=ballVX;ballY+=ballVY;if(ballY<2||ballY>62)ballVY=-ballVY;
    if(ballX<8&&ballY>=py&&ballY<=py+16){ballVX=abs(ballVX);score++;}
    if(ballX>120&&ballY>=ai&&ballY<=ai+16)ballVX=-abs(ballVX);
    if(ballX<0)endGame(3);if(ballX>128){ballX=64;ballY=32;ballVX=-2;}
  }
  oled.clearBuffer();oled.drawVLine(64,0,64);oled.drawBox(3,py,3,16);oled.drawBox(122,ai,3,16);oled.drawDisc(ballX,ballY,3);
  oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"YOU %d",score);oled.drawStr(2,7,b);if(over)drawOver();oled.sendBuffer();
}
void breakout(){
  if(!over&&millis()-tick>25){tick=millis();if(key.left)paddle=max(0,paddle-3);if(key.right)paddle=min(104,paddle+3);
    ballX+=ballVX;ballY+=ballVY;if(ballX<3||ballX>125)ballVX=-ballVX;if(ballY<10)ballVY=abs(ballVY);
    if(ballY>55&&ballX>=paddle&&ballX<=paddle+24)ballVY=-abs(ballVY);
    if(ballY>64){if(--lives<=0)endGame(4);else{ballX=64;ballY=50;ballVY=-2;}}
    int row=ballY/8;if(row>=1&&row<=4){int col=ballX/13;if(col>=0&&col<10&&bricks[row-1][col]){bricks[row-1][col]=0;ballVY=-ballVY;score++;}}
    bool any=false;for(int y=0;y<4;y++)for(int x=0;x<10;x++)any|=bricks[y][x];if(!any)endGame(4);
  }
  oled.clearBuffer();for(int y=0;y<4;y++)for(int x=0;x<10;x++)if(bricks[y][x])oled.drawBox(x*13+1,y*7+2,10,4);
  oled.drawBox(paddle,58,24,4);oled.drawDisc(ballX,ballY,2);oled.setFont(u8g2_font_5x7_tf);char b[16];snprintf(b,sizeof(b),"S%d L%d",score,lives);oled.drawStr(2,63,b);if(over)drawOver();oled.sendBuffer();
}
void reaction(){
  oled.clearBuffer();oled.setFont(u8g2_font_6x12_tf);
  if(!reactionGo){center("WAIT FOR GREEN",25);if(millis()>reactionAt){reactionGo=true;reactionAt=millis();}}
  else if(!reactionDone){oled.drawBox(0,0,128,64);oled.setDrawColor(0);center("TAP OK!",30);oled.setDrawColor(1);}
  else {char b[24];snprintf(b,sizeof(b),"%d ms",score);center(b,30);center("OK: retry",48);}
  oled.sendBuffer();
}
void setup(){
  pinMode(PIN_UP,INPUT_PULLUP);pinMode(PIN_DOWN,INPUT_PULLUP);pinMode(PIN_LEFT,INPUT_PULLUP);pinMode(PIN_RIGHT,INPUT_PULLUP);pinMode(PIN_OK,INPUT_PULLUP);pinMode(PIN_BACK,INPUT_PULLUP);
  Wire.begin(OLED_SDA,OLED_SCL);Wire.setClock(400000);oled.begin();randomSeed(esp_random());
  prefs.begin("arcade",false);for(int i=0;i<6;i++){char k[5];snprintf(k,sizeof(k),"b%d",i);best[i]=prefs.getUShort(k,0);}
  oled.setFont(u8g2_font_6x12_tf);center("BRUCE ARCADE",30);oled.sendBuffer();delay(700);
}
void loop(){
  readKeys();
  if(game==MENU){
    if(just(&Keys::up))selected=(selected+5)%6;
    if(just(&Keys::down))selected=(selected+1)%6;
    if(just(&Keys::ok))resetGame((Game)(selected+1));
    menuDraw();
  }else{
    if(just(&Keys::back)){game=MENU;over=false;}
    else if(over&&just(&Keys::ok)){game=MENU;over=false;}
    else if(!over){
      if(game==SNAKE){if(just(&Keys::up)&&dir!=2)dir=0;if(just(&Keys::right)&&dir!=3)dir=1;if(just(&Keys::down)&&dir!=0)dir=2;if(just(&Keys::left)&&dir!=1)dir=3;snake();}
      else if(game==FLAPPY){if(just(&Keys::ok))bv=-7;flappy();}
      else if(game==DODGE){if(just(&Keys::left))dx=max(8,dx-12);if(just(&Keys::right))dx=min(120,dx+12);dodge();}
      else if(game==PONG)pong();
      else if(game==BREAKOUT)breakout();
      else if(game==REACTION){if(reactionGo&&!reactionDone&&just(&Keys::ok)){score=millis()-reactionAt;reactionDone=true;endGame(5);}if(!reactionGo&&just(&Keys::ok)){score=9999;reactionDone=true;endGame(5);}reaction();}
    }else if(game==REACTION&&just(&Keys::ok)){resetGame(REACTION);}
  }
  delay(10);
}
