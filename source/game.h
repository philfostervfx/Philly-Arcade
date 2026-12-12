#pragma once
#include "common.h"

typedef struct {
  const char *title;
  int id;                                   /* G_FLAPPY ... */
  void (*start)(void);                      /* a fresh run (also called after settings change) */
  void (*update)(const Input *in, float dt);
  void (*draw_top)(void);
  void (*draw_bottom)(void);
  float (*shake)(void);
  void (*camera)(float t, float *yaw, float *pitch);   /* extra camera motion for this game (can be NULL) */
  bool (*running)(void);                    /* mid-run: START opens the pause menu */
  int (*score)(void);                       /* this run's score */
  bool (*over)(void);                       /* the run has ended: the app shows the results */
  bool (*hud)(bool draw);                   /* browser one-screen HUD over the play area (draw=false: just asks if it has one now). NULL = not redesigned yet */
} GameDef;

extern const GameDef GAME_FLAPPY, GAME_STACK, GAME_SWEEP, GAME_SNAKE, GAME_PONG, GAME_ASTRO, GAME_BLOCKS, GAME_RUNNER, GAME_SIMON, GAME_SHOOT, GAME_RHYTHMG, GAME_QUEST, GAME_DATES, GAME_ADVENT;
extern const GameDef *const GAMES[GAME_COUNT];

/* faint brand shapes floating far behind the play area, for depth (shared by the games and menus) */
void backdrop(float sx, float sy);
/* time scale from a SLOW / NORMAL / FAST setting */
/* draws the player in the shape picked in Customize (used by Flappy's previews and Runner) */
const char *story_status(void);            /* Flappy story progress for the mode list */
extern int STORY_EXIT; extern bool STORY_NOQUIT;
void player_shape(int sh, float x, float y, float s, float ang, Col c);
static inline float speed_scale(int v) { return v == 0 ? .8f : v == 2 ? 1.2f : 1.f; }
