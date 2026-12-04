#pragma once
// Asteroids: steer with arrows, OK fires. Waves get faster and denser.
#define AS_ID 17
struct AsRock{float x,y,vx,vy;uint8_t r;bool on;};
static AsRock asR[7];static float asX,asY,asShotX,asShotY;static bool asShot,asOver;static uint16_t asScore,asHi;static uint8_t asLives,asLvl;static uint32_t asFire;
static void asSpawn(){for(uint8_t i=0;i<7;i++){asR[i].on=true;asR[i].r=3+random(3);asR[i].x=random(128);asR[i].y=random(10,64);asR[i].vx=(random(2)?1:-1)*(.35f+asLvl*.04f);asR[i].vy=(random(2)?1:-1)*(.25f+asLvl*.03f);}}
static void asInit(){asX=64;asY=36;asShot=false;asOver=false;asScore=0;asLives=3;asLvl=1;asHi=hiGet(AS_ID);asFire=0;asSpawn();}
static void asUpdate(){if(asOver){if(overKeys())asInit();return;}asX+=in.dx*1.7f;asY+=in.dy*1.5f;if(asX<3)asX=3;if(asX>124)asX=124;if(asY<12)asY=12;if(asY>61)asY=61;
 if(in.aP&&!asShot&&millis()-asFire>220){asShot=true;asShotX=asX;asShotY=asY-5;asFire=millis();sfx(SFX_SHOOT);}if(asShot){asShotY-=4;if(asShotY<9)asShot=false;}
 for(uint8_t i=0;i<7;i++)if(asR[i].on){asR[i].x+=asR[i].vx;asR[i].y+=asR[i].vy;if(asR[i].x<1||asR[i].x>127)asR[i].vx=-asR[i].vx;if(asR[i].y<9||asR[i].y>63)asR[i].vy=-asR[i].vy;
 if(asShot&&fabsf(asShotX-asR[i].x)<asR[i].r+2&&fabsf(asShotY-asR[i].y)<asR[i].r+2){asR[i].on=false;asShot=false;asScore+=2;fx(SFX_COIN,C_GOLD,70);}
 if(fabsf(asX-asR[i].x)<asR[i].r+3&&fabsf(asY-asR[i].y)<asR[i].r+3){asR[i].on=false;asLives--;fx(SFX_HIT,C_BAD,180);if(!asLives){asOver=true;endRun(AS_ID,asScore,asHi);}}}
 bool any=false;for(uint8_t i=0;i<7;i++)any|=asR[i].on;if(!any){asLvl++;bannerLevel(asLvl);asSpawn();fx(SFX_LEVEL,C_CYAN,180);}
}
static void asDraw(){char b[28];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"%u LV%u LIFE%u HI%u",asScore,asLvl,asLives,asHi);u8g2.drawStr(1,7,b);for(uint8_t i=0;i<7;i++)if(asR[i].on)u8g2.drawCircle((int)asR[i].x,(int)asR[i].y,asR[i].r);u8g2.drawTriangle((int)asX,(int)asY-5,(int)asX-4,(int)asY+4,(int)asX+4,(int)asY+4);if(asShot)u8g2.drawVLine((int)asShotX,(int)asShotY,4);if(asOver)overBox(asScore,asHi);}
static void asIcon(int x,int y){u8g2.drawTriangle(x+16,y+3,x+5,y+28,x+27,y+28);u8g2.drawCircle(x+7,y+8,3);u8g2.drawCircle(x+25,y+8,4);u8g2.drawCircle(x+24,y+25,2);}
