#pragma once
// Dodge falling blocks; survive and score by time.
#define DG_ID 19
struct DgDrop{float x,y,v;bool on;};static DgDrop dgD[6];static float dgX;static uint16_t dgScore,dgHi;static uint8_t dgLives,dgLvl;static bool dgOver;static uint32_t dgLast;
static void dgInit(){dgX=62;dgScore=0;dgLives=3;dgLvl=1;dgOver=false;dgHi=hiGet(DG_ID);dgLast=millis();for(uint8_t i=0;i<6;i++){dgD[i]={ (float)random(4,124),(float)random(-64,0),1.0f+random(10)/10.0f,true};}}
static void dgUpdate(){if(dgOver){if(overKeys())dgInit();return;}dgX+=in.dx*2.2f;if(dgX<3)dgX=3;if(dgX>121)dgX=121;for(uint8_t i=0;i<6;i++){dgD[i].y+=dgD[i].v*(1+dgLvl*.12f+cfg.difficulty*.18f);if(dgD[i].y>64){dgD[i].y=-random(8,40);dgD[i].x=random(4,124);dgScore++;}if(hitBox(dgD[i].x,dgD[i].y,5,5,dgX-3,55,7,6)){dgD[i].y=-random(20,60);dgLives--;fx(SFX_HIT,C_BAD,160);if(!dgLives){dgOver=true;endRun(DG_ID,dgScore,dgHi);}}}
 uint8_t nl=1+dgScore/15;if(nl>dgLvl){dgLvl=nl;bannerLevel(nl);fx(SFX_LEVEL,C_CYAN,180);}}
static void dgDraw(){char b[24];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"S%u LV%u LIFE%u HI%u",dgScore,dgLvl,dgLives,dgHi);u8g2.drawStr(1,7,b);for(uint8_t i=0;i<6;i++)u8g2.drawBox((int)dgD[i].x,(int)dgD[i].y,5,5);u8g2.drawBox((int)dgX-3,56,7,5);if(dgOver)overBox(dgScore,dgHi);}
static void dgIcon(int x,int y){u8g2.drawBox(x+14,y+24,6,6);for(int i=0;i<4;i++)u8g2.drawBox(x+4+i*7,y+3+(i&1)*7,4,4);}
