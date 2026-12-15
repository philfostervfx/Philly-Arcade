#pragma once
#include "core.h"

enum {
  /* system */
  S_THEME, S_BG, S_SHAPE, S_TRAIL, S_WIPE, S_SOUND, S_MUSIC, S_3D, S_TILT, S_CSTICK, S_SHAKE, S_CALLOUTS, S_SWAP, S_REDUCE, S_TILTSTR, S_TILTSM, S_TILTINVX, S_TILTINVY, S_CABINET,
  /* Flappy Philly */
  F_SPEED, F_POWERUPS, F_XCOLS, F_MOVERS, F_FLIP, F_CLOSE, F_RAMP,
  /* Philly Stack */
  K_SPEED, K_BONUS, K_TRICKS, K_GROW, K_ORBIT, K_GHOSTS,
  /* Philly Sweeper */
  W_BOARD, W_XS, W_STARS, W_FLAGS, W_CHORD, W_LEVELUP,
  SET_COUNT
};
enum { G_FLAPPY, G_STACK, G_SWEEP, G_SNAKE, G_PONG, G_ASTRO, G_BLOCKS, G_RUNNER, G_SIMON, G_BRICK, G_MAZE, G_CROSS, G_CYCLE, G_PINBALL, G_POP, G_SHOOT, G_RHYTHMG, G_QUEST, G_DATES, G_ADVENT, GAME_COUNT };
#define FIRST_GENRE G_SHOOT
bool game_locked(int g);   /* genre games stay locked until you finish that part of Flappy's story */

typedef struct { const char *key, *label, *help; int count; const char *opts[11]; int def; } SetDef;
extern const SetDef SETDEF[SET_COUNT];
extern int SET[SET_COUNT];
extern int BEST[GAME_COUNT], PLAYED[GAME_COUNT], LIVE[GAME_COUNT];   /* LIVE: the current run's score, so unlocks pop mid-run */


/* ---- modes: every game has three, each with its own best score ---- */
#define MODE_COUNT 4                      /* a game can leave its last modes empty (name NULL) */
typedef struct { const char *name, *desc; } ModeDef;
extern const ModeDef MODES[GAME_COUNT][MODE_COUNT];
extern int MODE;                          /* the mode being played */
extern int BESTM[GAME_COUNT][MODE_COUNT];
int best_any(int game);                   /* best score in any mode */
void mode_set(int game, int mode);        /* picks the mode; BEST[game] then shows that mode's best */
void erase_all(void);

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
int unlock_price(int i); bool unlock_has(int i); bool unlock_buy(int i);   /* the prize counter */
void unlock_give(int i);                 /* the claw machine's mystery capsule */
int unlocks_left(int game);             /* score unlocks still to earn in this game */
int unlock_next(int game);              /* the closest locked score unlock for this game, or -1 */

/* ---- stats (kept forever, saved to the SD card) ---- */
enum { STT_TIME, STT_FLAPS, STT_COLS, STT_POWER, STT_CLOSE, STT_FLIPS, STT_BEST_PU_RUN, STT_BEST_CLOSE_RUN,
       STT_DROPS, STT_PERFECT, STT_COMBO, STT_STACK_LEVEL, STT_OPENED, STT_STARS, STT_BOARDS, STT_NOFLAG, STT_SWEEP_LEVEL,
       STT_SNAKE_STARS, STT_SNAKE_LEN, STT_PONG_POINTS, STT_PONG_RALLY, STT_PONG_HARD, STT_ROCKS, STT_AST_WAVE, STT_CLEAN_WAVE,
       STT_LINES, STT_QUADS, STT_BLOCK_LEVEL, STT_JUMPS, STT_NIGHT, STT_RUN_DIST, STT_SIMON_ROUND, STT_SIMON_TAPS,
       STT_STORY_CH, STT_STORY_DONE, STT_STORY_DEATHS, STT_STORY_FLAPS, STT_GENRES, STT_TICKETS, STT_DAILY_DAY, STT_DAILY_STREAK, STT_DAILY_BEST,
       STT_XP, STT_PTREE, STT_REROLL_DAY, STT_REROLLS, STT_JACKPOTS, STT_COINS, STAT_COUNT };
int mode_count(int game);
extern int STAT[STAT_COUNT];
void stat_add(int s, int n);
void stat_max(int s, int v);
void hist_push(int game, int score);     /* remembers the last 20 scores per game */
int hist_get(int game, int *out);        /* oldest first; returns how many */

/* ---- skill trees (2.0) ----
   Every run earns XP for you and for the game. Levels give skill points.
   Player tree: 3 branches x 3 tiers (TICKETS, DAILY, XP), each tier needs the one above it. Costs 1, 2, 3 points.
   Game trees: one chain of 3 per game: FAN (+25% tickets in this game), then two perks of its own. Costs 1, 2, 3. */
enum { PT_LUCKY, PT_BARGAIN, PT_JACKPOT, PT_SAVER, PT_DOUBLE, PT_REROLL, PT_STUDY, PT_COLLECT, PT_MASTER, PT_COUNT };
typedef struct { const char *name, *desc; } Perk;
extern const Perk PTREE[PT_COUNT];
extern const Perk GTREE[GAME_COUNT][3];
extern int GXP[GAME_COUNT], GPERK[GAME_COUNT];
extern int CUR_GAME;                      /* the game being played (set by the app), for perk checks inside shared code */
int level_for(int xp, int base);          /* level reached with this much XP */
int level_need(int level, int base);      /* XP needed for a level */
#define PXP_BASE 60
#define GXP_BASE 30
int player_level(void); int player_points(void);
int game_level(int g); int game_points(int g);
bool ptree(int node);                    /* owned? */
bool gperk(int g, int k);                /* owned? k = 0 FAN, 1, 2 */
bool ptree_can(int node); bool gperk_can(int g, int k);   /* next in line and affordable */
bool ptree_buy(int node); bool gperk_buy(int g, int k);
static inline int perk_cost(int tier) { return tier + 1; }
/* shared perk effects for the games */
float pu_mul(void);                      /* power-up durations (LONG POWER-UPS) */
bool shield_start(void);                 /* start the run with a shield (SHIELD START) */
bool my_perk(int k);                     /* the current game's own perk k (1 or 2) */

/* ---- attract mode: while DEMO is set, games can't save, score, count stats or make sound ---- */
extern bool DEMO;
/* ---- arcade high score tables: top 5 per game and mode, with initials ---- */
#define HS_N 5
typedef struct { char ini[4]; int score; } HiScore;
extern HiScore HS[GAME_COUNT][MODE_COUNT][HS_N];
extern char HS_INI[4];                   /* the initials you used last */
int hs_rank(int g, int m, int score);    /* where this score would go (0..4), or -1 */
void hs_insert(int g, int m, const char *ini, int score);

/* ---- achievements ---- */
typedef struct { const char *name, *desc; int need; } Achievement;
extern const Achievement ACH[];
extern const int ACH_COUNT;
int ach_value(int i);
bool ach_done(int i);
int ach_check(void);                     /* a newly earned achievement, or -1 */
int ach_total(void);
const char *ach_reward(int i);           /* what it unlocks, or NULL */
