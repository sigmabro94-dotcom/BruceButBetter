#pragma once
// Add a game_xxx.h, include it here and register it in GAMES[].
// The launcher, intro card, pause menu, sound/LED effects and high scores are shared.
#include "game_dino.h"
#include "game_shooter.h"
#include "game_tetris.h"
#include "game_racer.h"
#include "game_copter.h"
#include "game_snake.h"
#include "game_breakout.h"
#include "game_pong.h"
#include "game_flappy.h"
#include "game_simon.h"
#include "game_cricket.h"
#include "game_bounce.h"
#include "game_temple.h"
#include "game_memory.h"
#include "game_mole.h"
#include "game_golf.h"
#include "game_airhockey.h"
#include "game_asteroids.h"
#include "game_frogger.h"
#include "game_dodge.h"
#include "game_lightcycle.h"
#include "sys_misc.h"
#include "wifi_audio.h"

struct Game {
  const char* name;
  uint8_t r, g, b;
  void (*init)(); void (*update)(); void (*draw)(); void (*icon)(int, int);
  const char* help1; const char* help2;
  uint8_t kind; // 0 = game, 1 = system screen
};
static const Game GAMES[] = {
  {"Dino Run",       0,200,255, dnInit,dnUpdate,dnDraw,dnIcon, "A:jump B:duck", "UP/DOWN too",0},
  {"Space Defender", 0,255,120, sdInit,sdUpdate,sdDraw,sdIcon, "A:fire B:bomb", "Move: arrows",0},
  {"Tetris",       160,  0,255, tInit,tUpdate,tDraw,tIcon, "A:rotate B:drop", "Arrows:move",0},
  {"Road Racer",   255, 60,  0, rcInit,rcUpdate,rcDraw,rcIcon, "A:nitro B:brake", "UP/DN:lane",0},
  {"Cave Copter",  255,200,  0, cpInit,cpUpdate,cpDraw,cpIcon, "Hold A: climb", "Dodge the walls",0},
  {"Snake",          0,255,  0, snInit,snUpdate,snDraw,snIcon, "Arrows: steer", "Eat, dodge rocks",0},
  {"Breakout",     255,120,  0, boInit,boUpdate,boDraw,boIcon, "Arrows: paddle", "A: launch ball",0},
  {"Pong",         255,255,255, pgInit,pgUpdate,pgDraw,pgIcon, "UP/DOWN paddle", "Beat the AI",0},
  {"Flappy",       255,255,  0, fbInit,fbUpdate,fbDraw,fbIcon, "A: flap", "Fly through gaps",0},
  {"Simon",        255,  0,150, smInit,smUpdate,smDraw,smIcon, "Arrows: repeat", "Watch, then copy",0},
  {"Cricket",       60,255, 60, crInit,crUpdate,crDraw,crIcon, "A:drive B:loft", "Arrows: aim",0},
  {"Bounce Ball",    0,160,255, bbInit,bbUpdate,bbDraw,bbIcon, "Arrows: paddle", "Keep it bouncing",0},
  {"Temple Dash",  255,170,  0, trInit,trUpdate,trDraw,trIcon, "A:jump B:slide", "Arrows: lane",0},
  {"Memory Match", 180,120,255, mmInit,mmUpdate,mmDraw,mmIcon, "Arrows: move", "OK: flip cards",0},
  {"Whack-a-Mole", 255,100,120, wmInit,wmUpdate,wmDraw,wmIcon, "Arrows: target", "OK: whack it",0},
  {"Mini Golf",     80,220,120, gfInit,gfUpdate,gfDraw,gfIcon, "Arrows: aim", "OK: shoot",0},
  {"Air Hockey", 0,220,255, ahInit,ahUpdate,ahDraw,ahIcon, "UP/DOWN: move", "Beat the computer",0},
  {"Asteroids", 180,180,255, asInit,asUpdate,asDraw,asIcon, "Arrows: steer", "OK: shoot",0},
  {"Frogger", 80,255,80, fgInit,fgUpdate,fgDraw,fgIcon, "Arrows: move", "Cross the traffic",0},
  {"Dodge", 255,100,80, dgInit,dgUpdate,dgDraw,dgIcon, "LEFT/RIGHT: move", "Avoid falling blocks",0},
  {"Light Cycle", 80,220,255, lcInit,lcUpdate,lcDraw,lcIcon, "Arrows: steer", "Avoid all trails",0},
  {"Settings",     150,150,150, stInit,stUpdate,stDraw,stIcon, "", "",1},
  {"HW Test",      160,  0,255, tsInit,tsUpdate,tsDraw,tsIcon, "", "",1},
  {"Wi-Fi Audio",  0,200,255, waGameInit,waGameUpdate,waGameDraw,waGameIcon, "Phone audio over Wi-Fi", "Join AP; open 192.168.4.1",1},
};
static const uint8_t NGAMES = sizeof(GAMES) / sizeof(GAMES[0]);
static const char* const GAME_DESC[] = {
  "Jump, duck, survive", "Shoot the alien wave", "Stack and clear lines", "Weave through traffic",
  "Fly the tight cave", "Eat, grow, dodge rocks", "Smash every brick", "Beat the AI paddle",
  "Tap through the pipes", "Watch, then repeat", "Bat the chase down", "Gravity paddle bounce",
  "Run, jump, slide, coins", "Find all matching pairs", "Hit the mole in 30 sec",
  "Put the ball in the cup", "Beat the computer", "Shoot the asteroids", "Cross the traffic", "Dodge falling blocks", "Avoid the trails", "OLED, controls, audio", "Test every input", "Stream phone audio"
};
static_assert(sizeof(GAME_DESC)/sizeof(GAME_DESC[0]) == sizeof(GAMES)/sizeof(GAMES[0]), "GAME_DESC must match GAMES[]");
