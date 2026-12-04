#pragma once
// Air Hockey vs a simple computer opponent.
#define AH_ID 16
static float ahX, ahY, ahVx, ahVy, ahPX, ahAX;
static uint16_t ahScore, ahHi; static uint8_t ahLives, ahLvl; static bool ahOver;
static void ahServe(int dir) { ahX=64; ahY=32; ahVx=(random(2)?1:-1)*(1.2f+ahLvl*.12f); ahVy=random(-10,11)/10.0f; }
static void ahInit(){ ahX=64; ahY=32; ahVx=1.3f; ahVy=.7f; ahPX=54; ahAX=54; ahScore=0; ahLives=3; ahLvl=1; ahOver=false; ahHi=hiGet(AH_ID); ahServe(-1); }
static void ahUpdate(){
 if(ahOver){if(overKeys())ahInit();return;}
 ahPX+=in.dx*1.8f; if(ahPX<8)ahPX=8;if(ahPX>120)ahPX=120;
 float target=(ahVx>0?ahX:64)-5; ahAX+=(target-ahAX)*(.08f+cfg.difficulty*.035f);
 if(ahAX<8)ahAX=8;if(ahAX>120)ahAX=120;
 ahX+=ahVx; ahY+=ahVy;
 if(ahY<11||ahY>53){ahVy=-ahVy;ahY=constrain(ahY,11,53);}
 if(ahX<7 && fabsf(ahY-ahPX)<9){ahX=7;ahVx=fabsf(ahVx)*1.06f;ahVy+=(ahY-ahPX)*.08f;sfx(SFX_SELECT);}
 if(ahX>121 && fabsf(ahY-ahAX)<9){ahX=121;ahVx=-fabsf(ahVx)*1.04f;ahVy+=(ahY-ahAX)*.08f;}
 if(ahX<1){ahLives--;fx(SFX_HIT,C_BAD,180);if(!ahLives){ahOver=true;endRun(AH_ID,ahScore,ahHi);}else ahServe(1);}
 if(ahX>127){ahScore++;uint8_t lv=1+ahScore/5;if(lv>ahLvl){ahLvl=lv;bannerLevel(lv);fx(SFX_LEVEL,C_CYAN,180);}else sfx(SFX_COIN);ahServe(-1);}
}
static void ahDraw(){char b[28];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"S%u L%u LIFE%u HI%u",ahScore,ahLvl,ahLives,ahHi);u8g2.drawStr(1,7,b);u8g2.drawFrame(1,9,126,54);u8g2.drawVLine(64,10,52);u8g2.drawDisc((int)ahX,(int)ahY,2);u8g2.drawBox(3,(int)ahPX-5,4,10);u8g2.drawBox(121,(int)ahAX-5,4,10);if(ahOver)overBox(ahScore,ahHi);}
static void ahIcon(int x,int y){u8g2.drawFrame(x+2,y+2,28,28);u8g2.drawDisc(x+16,y+16,3);u8g2.drawBox(x+5,y+8,3,16);u8g2.drawBox(x+24,y+8,3,16);}
