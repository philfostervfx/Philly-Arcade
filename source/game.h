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
} GameDef;

extern const GameDef GAME_FLAPPY, GAME_STACK, GAME_SWEEP;
extern const GameDef *const GAMES[GAME_COUNT];

/* faint brand shapes floating far behind the play area, for depth (shared by the games and menus) */
void backdrop(float t, float scroll);
/* time scale from a SLOW / NORMAL / FAST setting */
static inline float speed_scale(int v) { return v == 0 ? .8f : v == 2 ? 1.2f : 1.f; }
