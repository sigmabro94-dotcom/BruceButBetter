#pragma once
// Frogger: cross moving traffic; every five crossings increases speed.
#define FG_ID 18
static int8_t fgLane[5];static float fgCar[5];static uint8_t fgY,fgLives,fgLvl;static uint16_t fgScore,fgHi;static bool fgOver;static uint32_t fgTick;
static void fgInit(){fgY=7;fgLives=3;fgLvl=1;fgScore=0;fgOver=false;fgHi=hiGet(FG_ID);fgTick=millis();for(uint8_t i=0;i<5;i++){fgLane[i]=(i&1)?1:-1;fgCar[i]=random(128);}}
static void fgUpdate(){if(fgOver){if(overKeys())fgInit();return;}if(in.px||in.py){int nx=fgCar[0];(void)nx; if(in.px){/* horizontal moves are intentionally one cell */} if(in.py<0&&fgY>0)fgY--;if(in.py>0&&fgY<7)fgY++;if(in.px<0){} }
 if(in.px){static uint32_t moveAt=0;if(millis()-moveAt>90){moveAt=millis();}}
 if(fgY==0){fgScore++;fgY=7;uint8_t nl=1+fgScore/5;if(nl>fgLvl){fgLvl=nl;bannerLevel(nl);fx(SFX_LEVEL,C_CYAN,180);}else sfx(SFX_COIN);}
 if(millis()-fgTick<35)return;fgTick=millis();for(uint8_t i=0;i<5;i++){fgCar[i]+=fgLane[i]*(.7f+fgLvl*.18f+cfg.difficulty*.25f);if(fgCar[i]<-12)fgCar[i]=128;if(fgCar[i]>128)fgCar[i]=-12;}
 if(fgY>=1&&fgY<=5){uint8_t lane=fgY-1;for(int k=-1;k<=1;k++){float x=fgCar[lane]+k*48;if(x>=0&&x<128&&fabsf(x-64)<8){fgLives--;fgY=7;fx(SFX_HIT,C_BAD,180);if(!fgLives){fgOver=true;endRun(FG_ID,fgScore,fgHi);}break;}}}
}
static void fgDraw(){char b[24];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"S%u LV%u LIFE%u HI%u",fgScore,fgLvl,fgLives,fgHi);u8g2.drawStr(1,7,b);for(uint8_t l=0;l<5;l++){int y=12+l*9;for(int k=-1;k<=1;k++){int x=(int)fgCar[l]+k*48;if(x>-10&&x<128){u8g2.drawBox(x,y,10,5);u8g2.drawPixel(x+2,y+1);u8g2.drawPixel(x+7,y+1);}}}u8g2.drawFrame(61,57,7,6);u8g2.drawDisc(64,60-fgY*7,3);if(fgOver)overBox(fgScore,fgHi);}
static void fgIcon(int x,int y){u8g2.drawBox(x+2,y+5,28,3);u8g2.drawBox(x+2,y+14,28,3);u8g2.drawBox(x+2,y+23,28,3);u8g2.drawDisc(x+16,y+16,4);}
