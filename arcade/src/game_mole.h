#pragma once
// Whack-a-Mole: move the cursor and hit the lit target before time runs out.
#define WM_ID 14
static uint8_t wmCursor,wmTarget,wmLives;
static uint16_t wmScore,wmHi;
static uint32_t wmEnd,wmNext;
static bool wmOver;
static void wmInit(){wmCursor=4;wmTarget=random(9);wmLives=3;wmScore=0;wmHi=hiGet(WM_ID);wmEnd=millis()+30000;wmNext=millis()+650;wmOver=false;}
static void wmUpdate(){
  if(wmOver){if(overKeys())wmInit();return;}
  if(in.px<0&&wmCursor%3)wmCursor--;if(in.px>0&&wmCursor%3<2)wmCursor++;
  if(in.py<0&&wmCursor>=3)wmCursor-=3;if(in.py>0&&wmCursor<6)wmCursor+=3;
  if((int32_t)(millis()-wmNext)>=0){wmTarget=random(9);wmNext=millis()+random(420,850);}
  if(in.aP){if(wmCursor==wmTarget){wmScore+=10;fx(SFX_COIN,C_GOLD,90);wmTarget=255;wmNext=millis()+180;}else{if(wmLives)wmLives--;sfx(SFX_HIT);}}
  if((int32_t)(millis()-wmEnd)>=0||!wmLives){wmOver=true;endRun(WM_ID,wmScore,wmHi);}
}
static void wmDraw(){
  char b[24];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"SCORE %u LIFE %u",wmScore,wmLives);u8g2.drawStr(2,7,b);
  for(uint8_t i=0;i<9;i++){int x=13+(i%3)*35,y=15+(i/3)*16;u8g2.drawRFrame(x,y,23,12,3);
    if(i==wmTarget){u8g2.drawDisc(x+11,y+6,4);u8g2.setDrawColor(0);u8g2.drawPixel(x+9,y+5);u8g2.drawPixel(x+13,y+5);u8g2.setDrawColor(1);}
    if(i==wmCursor)u8g2.drawFrame(x-2,y-2,27,16);
  }
  if(!wmOver){uint32_t left=(wmEnd>millis()?wmEnd-millis():0)/1000;snprintf(b,sizeof b,"TIME %lus OK:HIT",(unsigned long)left);u8g2.drawStr(2,63,b);}else overBox(wmScore,wmHi);
}
static void wmIcon(int x,int y){u8g2.drawRFrame(x+3,y+5,26,23,4);u8g2.drawDisc(x+16,y+16,6);u8g2.setDrawColor(0);u8g2.drawPixel(x+14,y+14);u8g2.drawPixel(x+18,y+14);u8g2.setDrawColor(1);u8g2.drawHLine(x+13,y+20,7);}
