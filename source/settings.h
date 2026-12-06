#pragma once
#include "core.h"

enum {
  /* system */
  S_THEME, S_BG, S_SHAPE, S_TRAIL, S_WIPE, S_SOUND, S_MUSIC, S_3D, S_TILT, S_CSTICK, S_SHAKE, S_CALLOUTS,
  /* Flappy Philly */
  F_SPEED, F_POWERUPS, F_XCOLS, F_MOVERS, F_FLIP, F_CLOSE, F_RAMP,
  /* Philly Stack */
  K_SPEED, K_BONUS, K_TRICKS, K_GROW, K_ORBIT, K_GHOSTS,
  /* Philly Sweeper */
  W_BOARD, W_XS, W_STARS, W_FLAGS, W_CHORD, W_LEVELUP,
  SET_COUNT
};
enum { G_FLAPPY, G_STACK, G_SWEEP, GAME_COUNT };

typedef struct { const char *key, *label, *help; int count; const char *opts[11]; int def; } SetDef;
extern const SetDef SETDEF[SET_COUNT];
extern int SET[SET_COUNT];
extern int BEST[GAME_COUNT], PLAYED[GAME_COUNT], LIVE[GAME_COUNT];   /* LIVE: the current run's score, so unlocks pop mid-run */

typedef struct { const char *name; int first, last; } SetTab;   /* settings shown on one tab: SET indices first..last */
extern const SetTab SETTABS[4];

void settings_defaults(void);
void settings_load(void);
void settings_save(void);
void settings_apply(void);        /* theme, volume, music */
void best_submit(int game, int score);   /* saves when it's a new best */

/* unlockable colors (kind 0, value = theme) and backgrounds (kind 1, value = S_BG option) */
typedef struct { int kind, value, game, need; } Unlock;     /* game: G_* = reach a score; -1 = games played; -2 = free; -3 = achievement #need */
enum { UK_COLOR, UK_BG, UK_SHAPE, UK_TRAIL, UK_WIPE, UK_KINDS };
extern const Unlock UNLOCKS[];
extern const int UNLOCK_COUNT;
bool is_unlocked(int kind, int value);
int unlock_index(int kind, int value);
int unlock_check(void);                  /* a newly earned unlock's index, or -1 */
const char *unlock_need(int i, char *buf, int n);
int unlock_total(void);
const char *unlock_name(int i);

/* ---- stats (kept forever, saved to the SD card) ---- */
enum { STT_TIME, STT_FLAPS, STT_COLS, STT_POWER, STT_CLOSE, STT_FLIPS, STT_BEST_PU_RUN, STT_BEST_CLOSE_RUN,
       STT_DROPS, STT_PERFECT, STT_COMBO, STT_STACK_LEVEL, STT_OPENED, STT_STARS, STT_BOARDS, STT_NOFLAG, STT_SWEEP_LEVEL, STAT_COUNT };
extern int STAT[STAT_COUNT];
void stat_add(int s, int n);
void stat_max(int s, int v);
void hist_push(int game, int score);     /* remembers the last 20 scores per game */
int hist_get(int game, int *out);        /* oldest first; returns how many */

/* ---- achievements ---- */
typedef struct { const char *name, *desc; int need; } Achievement;
extern const Achievement ACH[];
extern const int ACH_COUNT;
int ach_value(int i);
bool ach_done(int i);
int ach_check(void);                     /* a newly earned achievement, or -1 */
int ach_total(void);
const char *ach_reward(int i);           /* what it unlocks, or NULL */
