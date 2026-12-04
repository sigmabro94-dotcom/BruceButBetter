#pragma once
// Mini Golf: aim with directions, press OK to shoot. Reach the cup in as few strokes as possible.
#define GF_ID 15
static float gfX,gfY,gfVX,gfVY;
static uint8_t gfAim,gfStrokes;
static bool gfMoving,gfOver;
static uint16_t gfHi;
static uint16_t gfScore(){return gfStrokes>=13?0:(uint16_t)(100-gfStrokes*8);}
static void gfInit(){gfX=13;gfY=49;gfVX=gfVY=0;gfAim=1;gfStrokes=0;gfMoving=false;gfOver=false;gfHi=hiGet(GF_ID);}
static void gfUpdate(){
  if(gfOver){if(overKeys())gfInit();return;}
  if(!gfMoving){if(in.px)gfAim=(gfAim+(in.px>0?1:7))%8;if(in.py)gfAim=(gfAim+(in.py>0?2:6))%8;
    if(in.aP){float a=gfAim*0.785398f;gfVX=cosf(a)*3.8f;gfVY=sinf(a)*3.8f;gfMoving=true;gfStrokes++;sfx(SFX_SHOOT);}
  }else{
    gfX+=gfVX;gfY+=gfVY;gfVX*=0.94f;gfVY*=0.94f;
    if(gfX<4){gfX=4;gfVX=-gfVX*0.65f;}if(gfX>124){gfX=124;gfVX=-gfVX*0.65f;}
    if(gfY<13){gfY=13;gfVY=-gfVY*0.65f;}if(gfY>60){gfY=60;gfVY=-gfVY*0.65f;}
    if(gfX>48&&gfX<72&&gfY>27&&gfY<43){gfVX=-gfVX*0.7f;gfVY=-gfVY*0.7f;}
    if(fabsf(gfVX)+fabsf(gfVY)<0.18f){gfVX=gfVY=0;gfMoving=false;}
    float dx=gfX-112,dy=gfY-17;
    if(dx*dx+dy*dy<25){gfX=112;gfY=17;gfOver=true;endRun(GF_ID,gfScore(),gfHi);}
    else if(gfStrokes>=20&&!gfMoving){gfOver=true;endRun(GF_ID,0,gfHi);}
  }
}
static void gfDraw(){
  char b[24];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"STROKES %u AIM %u",gfStrokes,gfAim);u8g2.drawStr(2,7,b);
  u8g2.drawFrame(1,10,126,53);u8g2.drawFrame(47,26,27,18);u8g2.drawCircle(112,17,5);u8g2.drawDisc(112,17,1);u8g2.drawDisc((int)gfX,(int)gfY,2);
  if(!gfMoving&&!gfOver){float a=gfAim*0.785398f;u8g2.drawLine((int)gfX,(int)gfY,(int)(gfX+cosf(a)*10),(int)(gfY+sinf(a)*10));u8g2.drawStr(3,62,"ARROWS AIM OK SHOOT");}
  if(gfOver)overBox(gfScore(),gfHi);
}
static void gfIcon(int x,int y){u8g2.drawFrame(x+2,y+4,28,25);u8g2.drawCircle(x+24,y+10,4);u8g2.drawDisc(x+8,y+22,2);u8g2.drawLine(x+10,y+21,x+20,y+13);}
