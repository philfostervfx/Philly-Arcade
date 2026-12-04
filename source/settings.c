#include "settings.h"
#include "sfx.h"

#define ONOFF 2, {"OFF", "ON"}
const SetDef SETDEF[SET_COUNT] = {
  [S_THEME]   = {"theme",   "COLOR",        "THE WHOLE ARCADE CHANGES COLOR", 6, {"YELLOW", "NIGHT", "PINK", "CYAN", "GAMEBOY", "PAPER"}, 0},
  [S_SOUND]   = {"sound",   "SOUND",        "SOUND EFFECTS VOLUME", 11, {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 8},
  [S_MUSIC]   = {"music",   "MUSIC",        "CHIPTUNE IN THE MENUS", 11, {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 6},
  [S_3D]      = {"depth",   "3D DEPTH",     "HOW FAR THINGS POP. RAISE THE 3D SLIDER", 4, {"OFF", "LOW", "MEDIUM", "HIGH"}, 2},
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
  [K_ORBIT]   = {"k_orbit", "TOWER CAMERA", "THE CAMERA CIRCLES THE TOWER", 3, {"STILL", "SWAY", "ORBIT"}, 1},

  [W_BOARD]   = {"w_board", "BOARD SIZE",   "HOW MANY SQUARES", 3, {"SMALL", "MEDIUM", "LARGE"}, 1},
  [W_XS]      = {"w_xs",    "X'S",          "HOW MANY X'S ARE HIDDEN", 3, {"EASY", "NORMAL", "HARD"}, 1},
  [W_STARS]   = {"w_stars", "STARS",        "HIDDEN STARS THAT FIND AN X FOR YOU", 5, {"0", "1", "2", "3", "4"}, 2},
  [W_FLAGS]   = {"w_flags", "FLAGS",        "MARK X'S YOURSELF WITH Y OR THE FLAG BUTTON", ONOFF, 1},
  [W_CHORD]   = {"w_chord", "QUICK CLEAR",  "TAP A NUMBER TO CLEAR AROUND MARKED X'S", ONOFF, 1},
  [W_LEVELUP] = {"w_level", "LEVEL UP",     "CLEAR A BOARD AND THE NEXT HAS MORE X'S", ONOFF, 1},
};
const SetTab SETTABS[4] = {{"SYSTEM", S_THEME, S_CALLOUTS}, {"FLAPPY", F_SPEED, F_RAMP}, {"STACK", K_SPEED, K_GHOSTS}, {"SWEEPER", W_BOARD, W_LEVELUP}};
int SET[SET_COUNT];
int BEST[GAME_COUNT], PLAYED[GAME_COUNT];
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
    for (int g = 0; g < GAME_COUNT; g++) {
      char k[32]; snprintf(k, sizeof k, "best_%s", GKEY[g]); if (!strcmp(line, k)) BEST[g] = v;
      snprintf(k, sizeof k, "played_%s", GKEY[g]); if (!strcmp(line, k)) PLAYED[g] = v;
    }
  }
  free(t);
}
void settings_save(void) {
  char buf[2048]; int n = 0;
  for (int i = 0; i < SET_COUNT; i++) n += snprintf(buf + n, sizeof buf - n, "%s=%d\n", SETDEF[i].key, SET[i]);
  for (int g = 0; g < GAME_COUNT; g++) n += snprintf(buf + n, sizeof buf - n, "best_%s=%d\nplayed_%s=%d\n", GKEY[g], BEST[g], GKEY[g], PLAYED[g]);
  plat_save(buf);
}
void best_submit(int game, int score) { if (score > BEST[game]) { BEST[game] = score; settings_save(); } }
