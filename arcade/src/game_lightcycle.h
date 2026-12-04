#pragma once
// Light Cycle: grid trail duel against a simple CPU rider.
#define LC_ID 20
static uint8_t lcMap[16][8]; static int8_t lcX,lcY,lcDx,lcDy,lcAX,lcAY,lcAdx,lcAdy;
static uint16_t lcScore,lcHi; static uint8_t lcLvl; static bool lcOver; static uint32_t lcTick;
static bool lcBlocked(int x,int y){return x<0||x>=16||y<0||y>=8||lcMap[x][y]!=0;}
static void lcInit(){memset(lcMap,0,sizeof lcMap);lcX=2;lcY=4;lcDx=1;lcDy=0;lcAX=13;lcAY=4;lcAdx=-1;lcAdy=0;lcScore=0;lcLvl=1;lcOver=false;lcHi=hiGet(LC_ID);lcTick=millis();lcMap[lcX][lcY]=1;lcMap[lcAX][lcAY]=2;}
static void lcUpdate(){if(lcOver){if(overKeys())lcInit();return;}if(in.dx&&lcDx==0){lcDx=in.dx;lcDy=0;}else if(in.dy&&lcDy==0){lcDx=0;lcDy=in.dy;}if(millis()-lcTick<(uint32_t)max(55,170-(int)lcLvl*9-(int)cfg.difficulty*20))return;lcTick=millis();
 int nx=lcX+lcDx,ny=lcY+lcDy;if(lcBlocked(nx,ny)){lcOver=true;endRun(LC_ID,lcScore,lcHi);return;}lcX=nx;lcY=ny;lcMap[nx][ny]=1;lcScore++;
 int ax=lcAX+lcAdx,ay=lcAY+lcAdy;if(lcBlocked(ax,ay)){int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}};bool found=false;for(uint8_t j=0;j<4;j++){int tx=lcAX+dirs[j][0],ty=lcAY+dirs[j][1];if(!lcBlocked(tx,ty)){lcAdx=dirs[j][0];lcAdy=dirs[j][1];ax=tx;ay=ty;found=true;break;}}if(!found){lcOver=true;endRun(LC_ID,lcScore,lcHi);return;}}
 lcAX=ax;lcAY=ay;lcMap[ax][ay]=2;if(lcScore%25==0){lcLvl++;bannerLevel(lcLvl);fx(SFX_LEVEL,C_CYAN,180);}if(lcX==lcAX&&lcY==lcAY){lcOver=true;endRun(LC_ID,lcScore,lcHi);}
}
static void lcDraw(){char b[24];u8g2.setFont(FONT_S);snprintf(b,sizeof b,"S%u LV%u HI%u",lcScore,lcLvl,lcHi);u8g2.drawStr(1,7,b);for(uint8_t x=0;x<16;x++)for(uint8_t y=0;y<8;y++)if(lcMap[x][y]){if(lcMap[x][y]==1)u8g2.drawBox(x*8,9+y*6,6,4);else u8g2.drawFrame(x*8,9+y*6,6,4);}if(lcOver)overBox(lcScore,lcHi);}
static void lcIcon(int x,int y){for(int i=0;i<6;i++){u8g2.drawBox(x+3+i*4,y+7+i*3,3,3);u8g2.drawFrame(x+25-i*3,y+23-i*3,4,4);}}
