#pragma once
// Memory Match: flip matching pairs with the six-button controls.
#define MM_ID 13
static uint8_t mmCard[12], mmFound[12], mmCursor, mmMoves, mmPairs;
static int8_t mmOpenA, mmOpenB;
static bool mmWait, mmOver;
static uint32_t mmFlipAt;
static uint16_t mmHi;
static uint16_t mmScore(){ return mmMoves>=60?0:(uint16_t)(120-mmMoves*2); }
static void mmInit() {
  for(uint8_t i=0;i<12;i++){mmCard[i]=i/2+1;mmFound[i]=0;}
  for(int i=11;i>0;i--){int j=random(i+1);uint8_t t=mmCard[i];mmCard[i]=mmCard[j];mmCard[j]=t;}
  mmCursor=0;mmMoves=0;mmPairs=0;mmOpenA=mmOpenB=-1;mmWait=false;mmOver=false;mmHi=hiGet(MM_ID);
}
static void mmUpdate() {
  if(mmOver){if(overKeys())mmInit();return;}
  if(mmWait){if(millis()-mmFlipAt>700){if(mmOpenA>=0)mmFound[mmOpenA]=0;if(mmOpenB>=0)mmFound[mmOpenB]=0;mmOpenA=mmOpenB=-1;mmWait=false;}return;}
  if(in.px<0&&mmCursor%4)mmCursor--;
  if(in.px>0&&mmCursor%4<3)mmCursor++;
  if(in.py<0&&mmCursor>=4)mmCursor-=4;
  if(in.py>0&&mmCursor<8)mmCursor+=4;
  if(in.aP&&!mmFound[mmCursor]&&mmCursor!=mmOpenA){
    mmFound[mmCursor]=1;
    if(mmOpenA<0)mmOpenA=mmCursor;
    else{mmOpenB=mmCursor;mmMoves++;
      if(mmCard[mmOpenA]==mmCard[mmOpenB]){mmPairs++;mmOpenA=mmOpenB=-1;fx(SFX_COIN,C_GOOD,100);if(mmPairs==6){mmOver=true;endRun(MM_ID,mmScore(),mmHi);}}
      else{mmWait=true;mmFlipAt=millis();sfx(SFX_HIT);}
    }
  }
}
static void mmDraw(){
  char b[24];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"PAIRS %u/6 MOVES %u",mmPairs,mmMoves);u8g2.drawStr(2,7,b);
  for(uint8_t i=0;i<12;i++){int x=4+(i%4)*31,y=12+(i/4)*17;bool open=mmFound[i]||i==mmOpenA||i==mmOpenB;
    if(i==mmCursor)u8g2.drawRFrame(x-2,y-2,27,16,2);
    if(open){u8g2.drawRBox(x,y,23,12,2);u8g2.setDrawColor(0);char c[2]={(char)('0'+mmCard[i]),0};u8g2.setFont(FONT_M);u8g2.drawStr(x+8,y+10,c);u8g2.setDrawColor(1);u8g2.setFont(FONT_S);}
    else{u8g2.drawRFrame(x,y,23,12,2);u8g2.drawDisc(x+11,y+6,2);}
  }
  if(mmOver)overBox(mmScore(),mmHi);
}
static void mmIcon(int x,int y){for(int r=0;r<2;r++)for(int c=0;c<2;c++){int xx=x+4+c*13,yy=y+5+r*13;u8g2.drawRFrame(xx,yy,10,10,2);u8g2.drawPixel(xx+5,yy+5);}u8g2.drawStr(x+5,y+31,"?");}
