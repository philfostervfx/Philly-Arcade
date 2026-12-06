#include "settings.h"
#include "sfx.h"

#define ONOFF 2, {"OFF", "ON"}
const SetDef SETDEF[SET_COUNT] = {
  [S_THEME]   = {"theme",   "COLOR",        "THE WHOLE ARCADE CHANGES COLOR", 6, {"YELLOW", "NIGHT", "PINK", "CYAN", "GAMEBOY", "PAPER"}, 0},
  [S_BG]      = {"bg",      "BACKGROUND",   "A LIGHT TEXTURE FAR BEHIND THE GAME", 6, {"GRID", "DOTS", "LINES", "PLAIN", "STARS", "X'S"}, 0},
  [S_SOUND]   = {"sound",   "SOUND",        "SOUND EFFECTS VOLUME", 11, {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 8},
  [S_MUSIC]   = {"music",   "MUSIC",        "CHIPTUNE IN THE MENUS", 11, {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 6},
  [S_3D]      = {"depth",   "3D DEPTH",     "HOW FAR THINGS POP. RAISE THE 3D SLIDER", 4, {"OFF", "LOW", "MEDIUM", "HIGH"}, 1},
  [S_TILT]    = {"tilt",    "TILT CAMERA",  "TILT THE 3DS TO LOOK AROUND THE SCENE", 3, {"OFF", "ON", "INVERTED"}, 1},
  [S_CSTICK]  = {"cstick",  "C-STICK LOOK", "NUDGE THE CAMERA WITH THE C-STICK", ONOFF, 1},
  [S_SHAKE]   = {"shake",   "SCREEN SHAKE", "THE SCREEN SHAKES WHEN YOU CRASH", ONOFF, 1},
  [S_CALLOUTS]= {"callouts","CALLOUTS",     "PIXEL WORDS THAT POP UP AS YOU PLAY", ONOFF, 1},

  [F_SPEED]   = {"f_speed", "GAME SPEED",   "HOW FAST EVERYTHING MOVES", 3, {"SLOW", "NORMAL", "FAST"}, 1},
  [F_POWERUPS]= {"f_power", "POWER-UPS",    "PLAY TRIANGLES: 2X, SLOW-MO, SHIELD, +5", ONOFF, 1},
  [F_XCOLS]   = {"f_xcols", "X COLUMNS",    "OPEN COLUMNS WITH 3 X'S IN THE MIDDLE", ONOFF, 1},
  [F_MOVERS]  = {"f_movers","MOVING COLUMNS","PINK COLUMNS THAT SHIFT UP AND DOWN", ONOFF, 1},
  [F_FLIP]    = {"f_flip",  "UPSIDE DOWN",  "AFTER 50: 10 COLUMNS WHERE YOU FALL UP", ONOFF, 1},
  [F_CLOSE]   = {"f_close", "CLOSE CALLS",  "+1 FOR SQUEEZING THROUGH TIGHT", ONOFF, 1},
  [F_RAMP]    = {"f_ramp",  "SPEED UP",     "GETS A LITTLE FASTER OVER 150 COLUMNS", ONOFF, 1},

  [K_SPEED]   = {"k_speed", "BLOCK SPEED",  "HOW FAST THE BLOCK SLIDES", 3, {"SLOW", "NORMAL", "FAST"}, 1},
  [K_BONUS]   = {"k_bonus", "BONUS ROWS",   "COLORED ROWS: +3, SLOW-MO, HOT, GROW", ONOFF, 1},
  [K_TRICKS]  = {"k_tricks","TRICK BLOCKS", "EASED AND HOPPING BLOCKS LATER ON", ONOFF, 1},
  [K_GHOSTS]  = {"k_ghost", "GHOST ROWS",   "BLINKING ROWS AFTER LEVEL 20. +5", ONOFF, 1},
  [K_GROW]    = {"k_grow",  "GROW BACK",    "3 PERFECTS IN A ROW = +1 PIXEL", ONOFF, 1},
  [K_ORBIT]   = {"k_orbit", "TOWER CAMERA", "A GENTLE SWAY AROUND THE TOWER", 3, {"STILL", "SWAY", "MORE SWAY"}, 0},

  [W_BOARD]   = {"w_board", "BOARD SIZE",   "HOW MANY SQUARES", 3, {"SMALL", "MEDIUM", "LARGE"}, 1},
  [W_XS]      = {"w_xs",    "X'S",          "HOW MANY X'S ARE HIDDEN", 3, {"EASY", "NORMAL", "HARD"}, 1},
  [W_STARS]   = {"w_stars", "STARS",        "HIDDEN STARS THAT FIND AN X FOR YOU", 5, {"0", "1", "2", "3", "4"}, 2},
  [W_FLAGS]   = {"w_flags", "FLAGS",        "MARK X'S YOURSELF WITH Y OR THE FLAG BUTTON", ONOFF, 1},
  [W_CHORD]   = {"w_chord", "QUICK CLEAR",  "TAP A NUMBER TO CLEAR AROUND MARKED X'S", ONOFF, 1},
  [W_LEVELUP] = {"w_level", "LEVEL UP",     "CLEAR A BOARD AND THE NEXT HAS MORE X'S", ONOFF, 1},
};
const SetTab SETTABS[4] = {{"SYSTEM", S_THEME, S_CALLOUTS}, {"FLAPPY", F_SPEED, F_RAMP}, {"STACK", K_SPEED, K_GHOSTS}, {"SWEEPER", W_BOARD, W_LEVELUP}};
int SET[SET_COUNT];
int BEST[GAME_COUNT], PLAYED[GAME_COUNT], LIVE[GAME_COUNT];
static uint32_t UNLOCKED = 0;
static const char *GKEY[GAME_COUNT] = {"flappy", "stack", "sweeper"};

void settings_defaults(void) { for (int i = 0; i < SET_COUNT; i++) SET[i] = SETDEF[i].def; }
void settings_apply(void) {
  TH = &THEMES[SET[S_THEME] % THEME_COUNT];
  sfx_volume(SET[S_SOUND] / 10.f);
  music_volume(SET[S_MUSIC] / 10.f);
}
void settings_load(void) {
  settings_defaults();
  char *t = plat_load(); if (!t) return;
  for (char *line = strtok(t, "\n"); line; line = strtok(NULL, "\n")) {
    char *eq = strchr(line, '='); if (!eq) continue; *eq = 0; int v = atoi(eq + 1);
    for (int i = 0; i < SET_COUNT; i++) if (!strcmp(line, SETDEF[i].key) && v >= 0 && v < SETDEF[i].count) SET[i] = v;
    if (!strcmp(line, "unlocks")) UNLOCKED = (uint32_t)strtoul(eq + 1, NULL, 10);
    for (int g = 0; g < GAME_COUNT; g++) {
      char k[32]; snprintf(k, sizeof k, "best_%s", GKEY[g]); if (!strcmp(line, k)) BEST[g] = v;
      snprintf(k, sizeof k, "played_%s", GKEY[g]); if (!strcmp(line, k)) PLAYED[g] = v;
    }
  }
  free(t);
  if (!is_unlocked(0, SET[S_THEME])) SET[S_THEME] = 0;
  if (!is_unlocked(1, SET[S_BG])) SET[S_BG] = 0;
}
void settings_save(void) {
  char buf[2048]; int n = 0;
  for (int i = 0; i < SET_COUNT; i++) n += snprintf(buf + n, sizeof buf - n, "%s=%d\n", SETDEF[i].key, SET[i]);
  for (int g = 0; g < GAME_COUNT; g++) n += snprintf(buf + n, sizeof buf - n, "best_%s=%d\nplayed_%s=%d\n", GKEY[g], BEST[g], GKEY[g], PLAYED[g]);
  n += snprintf(buf + n, sizeof buf - n, "unlocks=%u\n", (unsigned)UNLOCKED);
  plat_save(buf);
}
void best_submit(int game, int score) { if (score > BEST[game]) { BEST[game] = score; settings_save(); } }

/* ---------------- unlocks ---------------- */
const Unlock UNLOCKS[] = {
  {0, 0, -2, 0}, {0, 5, -2, 0}, {0, 1, G_FLAPPY, 25}, {0, 2, G_STACK, 20}, {0, 3, G_SWEEP, 150}, {0, 4, -1, 50},
  {1, 3, -2, 0}, {1, 0, -2, 0}, {1, 1, G_FLAPPY, 50}, {1, 2, G_STACK, 40}, {1, 4, G_SWEEP, 300}, {1, 5, G_FLAPPY, 100},
};
const int UNLOCK_COUNT = sizeof(UNLOCKS) / sizeof(UNLOCKS[0]);
static const char *GNAME[GAME_COUNT] = {"FLAPPY PHILLY", "PHILLY STACK", "PHILLY SWEEPER"};
static bool earned(int i) {
  const Unlock *u = &UNLOCKS[i]; if (u->game == -2) return true;
  if (u->game == -1) { int t = 0; for (int g = 0; g < GAME_COUNT; g++) t += PLAYED[g]; return t >= u->need; }
  return BEST[u->game] >= u->need || LIVE[u->game] >= u->need;
}
int unlock_index(int kind, int value) { for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].kind == kind && UNLOCKS[i].value == value) return i; return -1; }
bool is_unlocked(int kind, int value) { int i = unlock_index(kind, value); return i < 0 || UNLOCKS[i].game == -2 || (UNLOCKED >> i & 1); }
int unlock_check(void) {
  for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].game != -2 && !(UNLOCKED >> i & 1) && earned(i)) { UNLOCKED |= 1u << i; settings_save(); return i; }
  return -1;
}
int unlock_total(void) { int n = 0; for (int i = 0; i < UNLOCK_COUNT; i++) n += is_unlocked(UNLOCKS[i].kind, UNLOCKS[i].value); return n; }
const char *unlock_need(int i, char *buf, int n) {
  const Unlock *u = &UNLOCKS[i];
  if (u->game == -2) snprintf(buf, n, "UNLOCKED FROM THE START");
  else if (u->game == -1) { int t = 0; for (int g = 0; g < GAME_COUNT; g++) t += PLAYED[g]; snprintf(buf, n, "PLAY %d GAMES (%d SO FAR)", u->need, t); }
  else snprintf(buf, n, "SCORE %d IN %s (BEST %d)", u->need, GNAME[u->game], BEST[u->game]);
  return buf;
}
