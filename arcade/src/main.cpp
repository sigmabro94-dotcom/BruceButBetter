#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>

// ESP32-S3 N16R8 | SH1106 128x64 | six active-low buttons
static constexpr int OLED_SDA=8, OLED_SCL=18;
static constexpr int PIN_UP=15, PIN_DOWN=16, PIN_LEFT=38;
static constexpr int PIN_RIGHT=39, PIN_OK=40, PIN_BACK=41;
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0,U8X8_PIN_NONE);
Preferences prefs;
struct Keys { bool up,down,left,right,ok,back; };
Keys key{},oldKey{};
bool just(bool Keys::*m){return key.*m && !(oldKey.*m);}
void readKeys(){oldKey=key;key={digitalRead(PIN_UP)==LOW,digitalRead(PIN_DOWN)==LOW,digitalRead(PIN_LEFT)==LOW,digitalRead(PIN_RIGHT)==LOW,digitalRead(PIN_OK)==LOW,digitalRead(PIN_BACK)==LOW};}
void center(const char*s,int y){oled.drawStr((128- oled.getStrWidth(s))/2,y,s);}
enum Screen { MENU, TETRIS, INVADERS, MAZE, RACER, SNAKE, BREAKOUT, TRAFFIC, FORMULA, DRAG, TANK, ALIEN, DOODLE, FLAPPY, PONGAI, TICTACTOE, MEMORY, DUNGEON, AIRHOCKEY };
Screen screen=MENU;
const char* names[]={"TETRIS","SPACE INVADERS","MAZE RUNNER","NIGHT RACER","SNAKE DX","BREAKOUT","TRAFFIC RACER","FORMULA RACE","DRAG RACING","TANK BATTLE","ALIEN SHOOTER","DOODLE JUMP","FLAPPY BIRD","PONG VS AI","TIC TAC TOE","MEMORY MATCH","DUNGEON ESCAPE","AIR HOCKEY"};
const char* hints[]={"Rotate / move","Move / fire","Find the dots","Dodge traffic","Eat & grow","Move paddle"};
uint16_t best[18]={};
int selected=0,score=0,lives=3,level=1;
bool over=false,paused=false;
uint32_t tick=0;
void saveBest(int i){if(i>=0&&i<18&&score>best[i]){best[i]=score;char k[5];snprintf(k,sizeof(k),"b%d",i);prefs.putUShort(k,best[i]);}}
void finish(int i){if(!over){over=true;saveBest(i);}}
// Game-state declarations used by the common launcher.
extern uint8_t grid[18][10]; void newPiece();
extern uint8_t aliens[3][8]; extern int playerX,shotY,shotX,alienX,alienDir;
extern char maze[8][17]; extern int playerY,dots;
extern int carX,roadOffset,trafficX[4],trafficY[4];
extern int snakeX[90],snakeY[90],snakeLen,snakeDir,foodX,foodY;
extern int paddleX,ballX,ballY,ballVX,ballVY; extern uint8_t bricks[4][10];
extern int ex,ey,ex2,edir,exs[5],eys[5];
void startGame(Screen s){screen=s;score=0;lives=3;level=1;over=false;paused=false;tick=millis();
 if(s==TETRIS){for(int y=0;y<18;y++)for(int x=0;x<10;x++)grid[y][x]=0;newPiece();}
 if(s==INVADERS){playerX=62;shotY=-1;for(int y=0;y<3;y++)for(int x=0;x<8;x++)aliens[y][x]=1;alienDir=1;alienX=10;}
 if(s==MAZE){playerX=1;playerY=1;dots=0;for(int y=0;y<8;y++)for(int x=0;x<16;x++)if(maze[y][x]=='.')dots++;}
 if(s==RACER){carX=60;roadOffset=0;for(int i=0;i<4;i++){trafficX[i]=random(18,105);trafficY[i]=i*19-20;}}
 if(s==SNAKE){snakeLen=4;for(int i=0;i<snakeLen;i++){snakeX[i]=6-i;snakeY[i]=4;}snakeDir=1;foodX=random(1,15);foodY=random(1,7);}
 if(s==BREAKOUT){paddleX=52;ballX=64;ballY=48;ballVX=2;ballVY=-2;for(int y=0;y<4;y++)for(int x=0;x<10;x++)bricks[y][x]=1;}\n if(s>=TRAFFIC){ex=64;ey=45;ex2=64;edir=1;for(int i=0;i<5;i++){exs[i]=random(5,123);eys[i]=random(-60,0);}}
}
void drawHeader(const char*t){oled.clearBuffer();oled.setFont(u8g2_font_5x7_tf);oled.drawStr(2,7,t);oled.drawHLine(0,10,128);}
void drawIcon(int n,int x,int y){
 oled.drawFrame(x,y,20,16);
 switch(n%6){
 case 0: oled.drawBox(x+5,y+4,3,3);oled.drawBox(x+9,y+4,3,3);oled.drawBox(x+7,y+8,3,3);break;
 case 1: oled.drawTriangle(x+10,y+3,x+4,y+12,x+16,y+12);break;
 case 2: oled.drawFrame(x+4,y+3,12,10);oled.drawLine(x+4,y+3,x+16,y+13);break;
 case 3: oled.drawRFrame(x+4,y+5,12,8,2);oled.drawDisc(x+7,y+13,2);oled.drawDisc(x+14,y+13,2);break;
 case 4: oled.drawDisc(x+10,y+8,5);oled.drawDisc(x+10,y+8,2);break;
 default: oled.drawFrame(x+4,y+4,12,8);oled.drawVLine(x+10,y+2,3);break;
 }
}
void menuDraw(){
 oled.clearBuffer();oled.setFont(u8g2_font_7x14B_tf);center("PIXEL ARCADE",12);
 int page=selected/6,first=page*6;
 for(int j=0;j<6;j++){int i=first+j;int col=j%3,row=j/3,x=4+col*42,y=16+row*20;
  if(i==selected)oled.drawRFrame(x,y,38,19,2);
  drawIcon(i,x+9,y+1);
 }
 oled.drawHLine(0,57,128);oled.setFont(u8g2_font_5x7_tf);
 oled.drawStr(2,63,names[selected]);char p[8];snprintf(p,sizeof(p),"%d/3",page+1);oled.drawStr(105,63,p);
 oled.sendBuffer();
}
void drawStatus(const char*t){oled.setFont(u8g2_font_5x7_tf);oled.drawStr(2,7,t);char b[18];snprintf(b,sizeof(b),"SCORE %d",score);oled.drawStr(82,7,b);}
void drawEnd(){oled.setDrawColor(1);oled.drawBox(19,19,90,28);oled.setDrawColor(0);oled.setFont(u8g2_font_6x12_tf);center("GAME OVER",30);char b[20];snprintf(b,sizeof(b),"SCORE %d",score);center(b,42);oled.setDrawColor(1);oled.setFont(u8g2_font_5x7_tf);center("OK: MENU  BACK: EXIT",61);}
void drawPause(){oled.setDrawColor(1);oled.drawBox(34,23,60,18);oled.setDrawColor(0);oled.setFont(u8g2_font_6x12_tf);center("PAUSED",36);oled.setDrawColor(1);}
void bootScreen(){
 for(int f=0;f<18;f++){oled.clearBuffer();oled.drawFrame(9,8,110,48);oled.setFont(u8g2_font_7x14B_tf);center("PIXEL ARCADE",29);oled.setFont(u8g2_font_5x7_tf);center("POWERED BY ESP32-S3",40);oled.drawFrame(25,48,78,5);oled.drawBox(27,50,(f*74)/17,1);oled.sendBuffer();delay(45);}
}

// TETRIS
uint8_t grid[18][10];int piece=0,rot=0,px=3,py=0;
const uint16_t shapes[7][4]={{0x0F00,0x2222,0x00F0,0x4444},{0x0660,0x0660,0x0660,0x0660},{0x0E40,0x4C40,0x4E00,0x4640},{0x0E20,0x44C0,0x8E00,0xC440},{0x06C0,0x8C40,0x6C00,0x4620},{0x0C60,0x4C80,0xC600,0x2640},{0x0E80,0xC440,0x2E00,0x4460}};
bool cell(int p,int r,int x,int y){uint16_t m=shapes[p][r];return (m>>(15-(y*4+x)))&1;}
bool collide(int nx,int ny,int nr){for(int y=0;y<4;y++)for(int x=0;x<4;x++)if(cell(piece,nr,x,y)){int gx=nx+x,gy=ny+y;if(gx<0||gx>=10||gy>=18||(gy>=0&&grid[gy][gx]))return true;}return false;}
void newPiece(){piece=random(0,7);rot=0;px=3;py=0;if(collide(px,py,rot))finish(0);}
void tetris(){
 if(millis()-tick>420-(level-1)*25&&!paused&&!over){tick=millis();if(!collide(px,py+1,rot))py++;else{for(int y=0;y<4;y++)for(int x=0;x<4;x++)if(cell(piece,rot,x,y)&&py+y>=0)grid[py+y][px+x]=1;
  for(int y=17;y>=0;y--){bool full=true;for(int x=0;x<10;x++)if(!grid[y][x])full=false;if(full){for(int yy=y;yy>0;yy--)for(int x=0;x<10;x++)grid[yy][x]=grid[yy-1][x];for(int x=0;x<10;x++)grid[0][x]=0;score+=100;level=1+score/500;y++;}}
  newPiece();}}
 if(!paused&&!over){if(just(&Keys::left)&&!collide(px-1,py,rot))px--;if(just(&Keys::right)&&!collide(px+1,py,rot))px++;if(just(&Keys::down)){if(!collide(px,py+1,rot))py++;else tick=0;}if(just(&Keys::ok)&&!collide(px,py,(rot+1)%4))rot=(rot+1)%4;}
 oled.clearBuffer();drawStatus("TETRIS");for(int y=0;y<18;y++)for(int x=0;x<10;x++)if(grid[y][x])oled.drawBox(43+x*4,12+y*2,3,2);
 for(int y=0;y<4;y++)for(int x=0;x<4;x++)if(cell(piece,rot,x,y)&&py+y>=0)oled.drawBox(43+(px+x)*4,12+(py+y)*2,3,2);
 oled.drawFrame(42,11,42,38);if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}

// SPACE INVADERS
uint8_t aliens[3][8];int playerX=62,shotY=-1,shotX=0,alienX=10,alienDir=1;
void invaders(){
 if(!paused&&!over&&millis()-tick>55){tick=millis();alienX+=alienDir;bool edgeHit=false;for(int y=0;y<3;y++)for(int x=0;x<8;x++)if(aliens[y][x]&&(alienX+x*9<2||alienX+x*9>117))edgeHit=true;if(edgeHit){alienDir=-alienDir;for(int y=0;y<3;y++)for(int x=0;x<8;x++)if(aliens[y][x]){} }
  if(shotY>=0){shotY-=4;for(int y=0;y<3;y++)for(int x=0;x<8;x++)if(aliens[y][x]&&shotX>=alienX+x*9&&shotX<=alienX+x*9+6&&shotY>=15+y*9&&shotY<=21+y*9){aliens[y][x]=0;shotY=-1;score+=10;}}
  if(shotY<0){}for(int y=0;y<3;y++)for(int x=0;x<8;x++)if(aliens[y][x]&&15+y*9>52)finish(1);
  bool any=false;for(int y=0;y<3;y++)for(int x=0;x<8;x++)any|=aliens[y][x];if(!any){level++;for(int y=0;y<3;y++)for(int x=0;x<8;x++)aliens[y][x]=1;alienX=10;}
 }
 if(!paused&&!over){if(key.left)playerX=max(4,playerX-2);if(key.right)playerX=min(120,playerX+2);if(just(&Keys::ok)&&shotY<0){shotX=playerX;shotY=51;}}
 oled.clearBuffer();drawStatus("INVADERS");oled.drawTriangle(playerX,52,playerX-5,61,playerX+5,61);if(shotY>=0)oled.drawVLine(shotX,shotY,4);
 for(int y=0;y<3;y++)for(int x=0;x<8;x++)if(aliens[y][x])oled.drawFrame(alienX+x*9,15+y*9,6,5);
 if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}

// MAZE RUNNER
char maze[8][17]={"################"," #....#....#...#"," #.##.#.##.#.#.#"," #....#....#...#"," ###.####.###.##"," #...#....#....#"," #.#...##...#..#","################"};
int playerY=1,dots=0;
bool wall(int x,int y){if(x<0||x>=16||y<0||y>=8)return true;return maze[y][x]=='#';}
void mazeGame(){
 if(!paused&&!over&&millis()-tick>130){tick=millis();int nx=playerX,ny=playerY;if(key.left)nx--;else if(key.right)nx++;else if(key.up)ny--;else if(key.down)ny++;if(!wall(nx,ny)){playerX=nx;playerY=ny;if(maze[ny][nx]=='.'){score+=10;maze[ny][nx]=' ';}if(score>=dots*10)finish(2);}}
 oled.clearBuffer();drawStatus("MAZE");for(int y=0;y<8;y++)for(int x=0;x<16;x++){int xx=x*8,yy=12+y*6;if(maze[y][x]=='#')oled.drawBox(xx,yy,7,5);else if(maze[y][x]=='.')oled.drawPixel(xx+3,yy+2);}
 oled.drawDisc(playerX*8+3,playerY*6+2,2);if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}

// NIGHT RACER
int carX=60,roadOffset=0,trafficX[4],trafficY[4];
void racer(){
 if(!paused&&!over&&millis()-tick>45){tick=millis();roadOffset=(roadOffset+3)%12;for(int i=0;i<4;i++){trafficY[i]+=2+level/2;if(trafficY[i]>64){trafficY[i]=-10;trafficX[i]=random(28,101);score+=5;level=1+score/100;}if(trafficY[i]>47&&trafficY[i]<62&&abs(trafficX[i]-carX)<12)finish(3);}}
 if(!paused&&!over){if(key.left)carX=max(25,carX-3);if(key.right)carX=min(103,carX+3);}
 oled.clearBuffer();drawStatus("NIGHT RACER");oled.drawVLine(19,12,52);oled.drawVLine(109,12,52);for(int y=-12;y<64;y+=12)oled.drawBox(63,y+roadOffset,2,6);
 oled.drawRFrame(carX-6,51,12,11,2);oled.drawBox(carX-3,54,6,5);for(int i=0;i<4;i++){oled.drawFrame(trafficX[i]-5,trafficY[i],10,10);}
 if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}

// SNAKE DX
int snakeX[90],snakeY[90],snakeLen=4,snakeDir=1,foodX=8,foodY=4;
void snake(){
 if(!paused&&!over&&millis()-tick>145){tick=millis();for(int i=snakeLen-1;i>0;i--){snakeX[i]=snakeX[i-1];snakeY[i]=snakeY[i-1];}if(snakeDir==0)snakeY[0]--;if(snakeDir==1)snakeX[0]++;if(snakeDir==2)snakeY[0]++;if(snakeDir==3)snakeX[0]--;
 if(snakeX[0]<0||snakeX[0]>15||snakeY[0]<0||snakeY[0]>7)finish(4);for(int i=1;i<snakeLen;i++)if(snakeX[0]==snakeX[i]&&snakeY[0]==snakeY[i])finish(4);
 if(snakeX[0]==foodX&&snakeY[0]==foodY){if(snakeLen<89)snakeLen++;score+=10;foodX=random(0,16);foodY=random(0,8);}}
 if(!paused&&!over){if(just(&Keys::up)&&snakeDir!=2)snakeDir=0;if(just(&Keys::right)&&snakeDir!=3)snakeDir=1;if(just(&Keys::down)&&snakeDir!=0)snakeDir=2;if(just(&Keys::left)&&snakeDir!=1)snakeDir=3;}
 oled.clearBuffer();drawStatus("SNAKE DX");for(int i=0;i<snakeLen;i++)oled.drawBox(snakeX[i]*8,snakeY[i]*8,7,7);oled.drawFrame(foodX*8+1,foodY*8+1,5,5);if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}

// BREAKOUT
int paddleX=52,ballX=64,ballY=48,ballVX=2,ballVY=-2;uint8_t bricks[4][10];
void breakout(){
 if(!paused&&!over&&millis()-tick>25){tick=millis();if(key.left)paddleX=max(0,paddleX-3);if(key.right)paddleX=min(104,paddleX+3);ballX+=ballVX;ballY+=ballVY;if(ballX<3||ballX>125)ballVX=-ballVX;if(ballY<12)ballVY=abs(ballVY);
 if(ballY>55&&ballX>=paddleX&&ballX<=paddleX+24)ballVY=-abs(ballVY);if(ballY>64){if(--lives<=0)finish(5);else{ballX=64;ballY=48;ballVY=-2;}}
 int row=(ballY-12)/6,col=ballX/13;if(row>=0&&row<4&&col>=0&&col<10&&bricks[row][col]){bricks[row][col]=0;ballVY=-ballVY;score+=10;}
 bool any=false;for(int y=0;y<4;y++)for(int x=0;x<10;x++)any|=bricks[y][x];if(!any){level++;for(int y=0;y<4;y++)for(int x=0;x<10;x++)bricks[y][x]=1;ballVX+=ballVX>0?1:-1;}}
 oled.clearBuffer();drawStatus("BREAKOUT");for(int y=0;y<4;y++)for(int x=0;x<10;x++)if(bricks[y][x])oled.drawBox(x*13+1,12+y*6,10,4);oled.drawRBox(paddleX,58,24,4,2);oled.drawDisc(ballX,ballY,2);if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}

// Extra compact arcade modes. These share a small real-time game engine.
int ex=64,ey=45,ex2=64,edir=1,exs[5],eys[5];
void extraGame(){
 int id=(int)screen-(int)TETRIS;
 if(!paused&&!over){
  if(key.left)ex=max(4,ex-2);if(key.right)ex=min(124,ex+2);
  if(key.up)ey=max(13,ey-2);if(key.down)ey=min(58,ey+2);
  if(millis()-tick>85){tick=millis();
   if(id==6||id==7||id==8||id==9||id==10||id==16){
    for(int i=0;i<5;i++){eys[i]+=2+(id==7?1:0);if(eys[i]>64){eys[i]=-8;exs[i]=random(5,123);score+=5;}
     if(abs(ex-exs[i])<8&&abs(ey-eys[i])<8)finish(selected);}
   }else if(id==11||id==12){ey-=edir*2;if(ey<15){ey=55;score+=10;}if(ey>55)edir=-1;if(ey<25)edir=1;for(int i=0;i<5;i++){eys[i]+=2;if(eys[i]>64){eys[i]=-10;exs[i]=random(5,123);}}}
   else if(id==13||id==17){ex2+=edir*3;if(ex2<8||ex2>120)edir=-edir;score++;if(just(&Keys::ok))edir=-edir;}
   else if(id==14||id==15){if(just(&Keys::ok)){score+=10;if(score>=60)finish(selected);}}
  }
 }
 oled.clearBuffer();drawStatus(names[id]);
 if(id==6||id==7||id==8){oled.drawFrame(18,13,92,50);oled.drawBox(ex-5,54,10,7);for(int i=0;i<5;i++)oled.drawFrame(exs[i]-4,eys[i],8,8);}
 else if(id==9||id==10||id==16){oled.drawFrame(2,12,124,51);oled.drawBox(ex-4,ey-4,8,8);for(int i=0;i<5;i++)oled.drawFrame(exs[i]-3,eys[i]-3,7,7);}
 else if(id==11||id==12){oled.drawFrame(2,12,124,51);oled.drawDisc(ex,ey,3);for(int i=0;i<5;i++)oled.drawBox(exs[i],eys[i],5,5);}
 else if(id==13||id==17){oled.drawHLine(4,32,120);oled.drawDisc(ex2,32,4);oled.drawFrame(ex-5,ey-8,10,16);oled.setFont(u8g2_font_5x7_tf);oled.drawStr(4,62,"OK: HIT / CHANGE");}
 else {for(int y=0;y<3;y++)for(int x=0;x<3;x++)oled.drawFrame(34+x*20,17+y*13,18,11);oled.setFont(u8g2_font_5x7_tf);center(id==14?"VS COMPUTER":"MATCH PAIRS",61);}
 if(over)drawEnd();if(paused)drawPause();oled.sendBuffer();
}
void setup(){
 pinMode(PIN_UP,INPUT_PULLUP);pinMode(PIN_DOWN,INPUT_PULLUP);pinMode(PIN_LEFT,INPUT_PULLUP);pinMode(PIN_RIGHT,INPUT_PULLUP);pinMode(PIN_OK,INPUT_PULLUP);pinMode(PIN_BACK,INPUT_PULLUP);
 Wire.begin(OLED_SDA,OLED_SCL);Wire.setClock(400000);oled.begin();randomSeed(esp_random());prefs.begin("arcade",false);for(int i=0;i<18;i++){char k[5];snprintf(k,sizeof(k),"b%d",i);best[i]=prefs.getUShort(k,0);}bootScreen();
}
void loop(){
 readKeys();
 if(screen==MENU){if(just(&Keys::up))selected=(selected+15)%18;if(just(&Keys::down))selected=(selected+3)%18;if(just(&Keys::left))selected=(selected+17)%18;if(just(&Keys::right))selected=(selected+1)%18;if(just(&Keys::ok))startGame((Screen)(TETRIS+selected));menuDraw();}
 else{
  if(just(&Keys::back)){screen=MENU;paused=false;over=false;}
  else if(over&&just(&Keys::ok)){screen=MENU;over=false;paused=false;}
  else if(!over&&just(&Keys::ok)&&screen!=TETRIS&&screen!=INVADERS&&screen!=MAZE)paused=!paused;
  else if(!over&&just(&Keys::back))paused=!paused;
  switch(screen){case TETRIS:tetris();break;case INVADERS:invaders();break;case MAZE:mazeGame();break;case RACER:racer();break;case SNAKE:snake();break;case BREAKOUT:breakout();break;default:extraGame();break;}
 }
 delay(8);
}
