/* Pieces shared by the three games: the grid wipe, star bursts, pixel callouts, the crash ripple. */
#pragma once
#include "gfx.h"
#include "sfx.h"
#include "settings.h"

/* depths on the top screen (world units; 0 = the screen surface, + = toward you) */
#define Z_FAR    (-1.00f)     /* the background texture */
#define Z_BACK   (-0.25f)     /* the play grid: columns, rows, board */
#define Z_MID    (-0.05f)     /* power-ups, covered squares */
#define Z_PLAYER (0.12f)      /* the star, the moving block */
#define Z_SPARK  (0.18f)
#define Z_POP    (0.26f)
#define Z_WIPE   (0.34f)      /* kept shallow on purpose: the 3D should be subtle */
#define CUBE     (0.34f)      /* a grid pixel is a cube: 34 game units deep */

/* ---- grid wipe (the reset): fill the screen with pixels, reset underneath, wipe them off left to right ---- */
typedef struct { float t; bool done; } Wipe;
#define WIPE_FILL .5f
#define WIPE_HOLD .1f
#define WIPE_CLEAR .55f
void wipe_start(Wipe *w);
bool wipe_active(const Wipe *w);
bool wipe_step(Wipe *w, float dt);           /* returns true on the frame the screen is fully covered */
void wipe_draw(const Wipe *w, float cell, float pad, float r, float ox, float oy);

/* ---- star bursts ---- */
typedef struct { float x, y, vx, vy, ang, spin, size, age, life, grav; Col col; } Spark;
#define MAX_SPARKS 160
typedef struct { Spark s[MAX_SPARKS]; int n; } Sparks;
void sparks_clear(Sparks *p);
void sparks_add(Sparks *p, float x, float y, float vx, float vy, float size, float life);
void burst(Sparks *p, float x, float y, int n, float sp0, float sp1, float life, float size0);
void sparks_step(Sparks *p, float dt, float grav);
void sparks_draw(const Sparks *p);
Col burst_col(void);                        /* mostly pink + cyan, the odd ink one */

/* ---- pixel callouts ---- */
typedef struct { char text[40]; float x, y, px, age, life; Col col, bg; bool hasBg; } Pop;
#define MAX_POPS 12
typedef struct { Pop p[MAX_POPS]; int n; } Pops;
void pops_clear(Pops *p);
void pops_add(Pops *p, const char *text, float x, float y, Col col, const Col *bg, float px, float delay);
void pops_step(Pops *p, float dt, float drift);
void pops_draw(const Pops *p);

/* ---- crash ripple: after a crash, a wave spreads from the crash point and turns everything it passes into outlines ---- */
#define RIPPLE 1100.f
#define SHAKE_MAX 14.f
static inline bool rippled(bool lost, float dead, float cx, float cy, float x, float y) { return lost && dead * RIPPLE > hypotf(x - cx, y - cy); }

/* a grid pixel: a rounded cube, or its outline */
void pixel_cube(float x, float y, float s, float r, Col c, bool outline);

/* pick one of n strings, never the same one twice in a row */
const char *pick_line(const char *const *list, int n, const char *last);

/* bottom-screen helpers shared by the game HUDs */
void hud_frame(const char *title);
void hud_score(int score, int best);
void hud_message(const char *msg, const char *sub);
void hud_hint(const char *s);

/* ---- power-ups, the same four in every game ---- */
enum { PK_PINK, PK_BLUE, PK_GREEN, PK_RED, PK_COUNT };    /* 2X (two play triangles), SLOW-MO (hourglass), SHIELD (plus on green), +5 (bolt coin) */
Col pk_col(int k);
void draw_pickup(int kind, float x, float y, float s, Col col, bool solid);

/* the score card every newer game uses on the bottom screen (Flappy's style #2) */
void score_card(const char *title, int score, int best, const char *status, const char *hint);
/* the black footer with round A and B buttons; footer_hit: 1 = B side tapped, 2 = A side */
void footer(const char *a, const char *b);
int footer_hit(const Input *in);
/* a little picture of each game */
void game_icon(int g, float x, float y, float s, Col fg);
Col tint(float a);                          /* between the background (0) and ink (1) */
