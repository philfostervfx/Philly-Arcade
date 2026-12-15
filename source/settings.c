#include "settings.h"
#include "sfx.h"

#define ONOFF 2, {"OFF", "ON"}
const SetDef SETDEF[SET_COUNT] = {
  [S_THEME]   = {"theme",   "COLOR",        "THE WHOLE ARCADE CHANGES COLOR", 11, {"YELLOW", "NIGHT", "PINK", "CYAN", "GAMEBOY", "PAPER", "MIDNIGHT", "NEON", "BUBBLEGUM", "LEMONADE", "HOT"}, 0},
  [S_BG]      = {"bg",      "BACKGROUND",   "A LIGHT TEXTURE FAR BEHIND THE GAME", 8, {"GRID", "DOTS", "LINES", "PLAIN", "STARS", "X'S", "PLUSES", "SQUARES"}, 0},
  [S_SHAPE]   = {"shape",   "PLAYER SHAPE", "YOUR SHAPE IN FLAPPY, RUNNER AND CROSSER", 11, {"STAR", "X", "TRIANGLE", "BOLT", "PIXEL", "BALL", "DIAMOND", "RING", "PLUS", "HOURGLASS", "HEART"}, 0},
  [S_TRAIL]   = {"trail",   "BURSTS",       "THE LITTLE SHAPES THAT FLY OUT", 8, {"CLASSIC", "PINK", "X'S", "PIXELS", "TRIANGLES", "BOLTS", "NONE", "CONFETTI"}, 0},
  [S_WIPE]    = {"wipe",    "WIPE",         "HOW THE SCREEN WIPES BETWEEN THINGS", 4, {"PIXELS", "TRIANGLES", "X CUT", "SHUTTER"}, 0},
  [S_SOUND]   = {"sound",   "SOUND FX",     "SOUND EFFECTS VOLUME", 11, {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 8},
  [S_MUSIC]   = {"music",   "MUSIC",        "MUSIC VOLUME", 11, {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 6},
  [S_3D]      = {"depth",   "3D DEPTH",     "", 4, {"OFF", "LOW", "MEDIUM", "HIGH"}, 1},
  [S_TILT]    = {"tilt3",   "TILT LOOK",    "TILT THE SYSTEM TO LOOK AROUND", 3, {"OFF", "HOLD ZR", "ALWAYS"}, 1},
  [S_CSTICK]  = {"cstick",  "C-STICK LOOK", "PUSH THE C-STICK TO LOOK AROUND", ONOFF, 1},
  [S_TILTSTR] = {"tilt_str","STRENGTH",     "HOW FAR THE VIEW MOVES WHEN YOU TILT", 10, {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 4},
  [S_TILTSM]  = {"tilt_sm", "SMOOTHING",    "HIGHER IS SLOWER AND FLOATIER", 10, {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10"}, 4},
  [S_TILTINVX]= {"tilt_ix", "FLIP LEFT/RIGHT", "TURN THE VIEW THE OTHER WAY", ONOFF, 0},
  [S_TILTINVY]= {"tilt_iy", "FLIP UP/DOWN", "TIP THE VIEW THE OTHER WAY", ONOFF, 0},
  [S_CABINET] = {"cabinet", "CABINET FRAME", "PLAY EVERY GAME INSIDE AN ARCADE CABINET", ONOFF, 1},
  [S_SHAKE]   = {"shake",   "SCREEN SHAKE", "THE SCREEN SHAKES WHEN YOU CRASH", ONOFF, 1},
  [S_CALLOUTS]= {"callouts","CALLOUTS",     "", ONOFF, 1},
  [S_SWAP]    = {"swap",    "SWAP A/B",     "B GOES FORWARD, A GOES BACK", ONOFF, 0},
  [S_REDUCE]  = {"reduce",  "REDUCE MOTION","NO CAMERA SWAY, TILT OR SHAKE. CALMER FLASHES", ONOFF, 0},

  [F_SPEED]   = {"f_speed", "", "", 3, {"SLOW", "NORMAL", "FAST"}, 1},
  [F_POWERUPS]= {"f_power", "", "", ONOFF, 1},
  [F_XCOLS]   = {"f_xcols", "", "", ONOFF, 1},
  [F_MOVERS]  = {"f_movers","", "", ONOFF, 1},
  [F_FLIP]    = {"f_flip",  "", "", ONOFF, 1},
  [F_CLOSE]   = {"f_close", "", "", ONOFF, 1},
  [F_RAMP]    = {"f_ramp",  "", "", ONOFF, 1},
  [K_SPEED]   = {"k_speed", "", "", 3, {"SLOW", "NORMAL", "FAST"}, 1},
  [K_BONUS]   = {"k_bonus", "", "", ONOFF, 1},
  [K_TRICKS]  = {"k_tricks","", "", ONOFF, 1},
  [K_GHOSTS]  = {"k_ghost", "", "", ONOFF, 1},
  [K_GROW]    = {"k_grow",  "", "", ONOFF, 1},
  [K_ORBIT]   = {"k_orbit", "", "", 3, {"STILL", "SWAY", "MORE SWAY"}, 1},
  [W_BOARD]   = {"w_board", "", "", 3, {"SMALL", "MEDIUM", "LARGE"}, 1},
  [W_XS]      = {"w_xs",    "", "", 3, {"EASY", "NORMAL", "HARD"}, 1},
  [W_STARS]   = {"w_stars", "", "", 5, {"0", "1", "2", "3", "4"}, 2},
  [W_FLAGS]   = {"w_flags", "", "", ONOFF, 1},
  [W_CHORD]   = {"w_chord", "", "", ONOFF, 1},
  [W_LEVELUP] = {"w_level", "", "", ONOFF, 1},
};
const ModeDef MODES[GAME_COUNT][MODE_COUNT] = {
  [G_FLAPPY] = {{"CLASSIC", "POWER-UPS, X COLUMNS, THE FLIP"}, {"PURE", "JUST YOU AND THE COLUMNS"}, {"TURBO", "EVERYTHING, BUT FAST"}, {"STORY", "IT IS NOT FLAPPY BIRD. IT WOULD LIKE YOU TO KNOW"}},
  [G_STACK]  = {{"CLASSIC", "BONUS ROWS AND TRICK BLOCKS"}, {"PURE", "NO BONUSES. JUST TIMING"}, {"TURBO", "THE BLOCK FLIES"}},
  [G_SWEEP]  = {{"EASY", "SMALL BOARD, FEW X'S"}, {"NORMAL", "THE CLASSIC BOARD"}, {"HARD", "BIG BOARD, LOTS OF X'S"}},
  [G_SNAKE]  = {{"CLASSIC", "THE WALLS WILL GET YOU"}, {"NO WALLS", "GO OFF ONE SIDE, COME BACK THE OTHER"}, {"SPEED RUN", "60 SECONDS. EAT FAST"}},
  [G_PONG]   = {{"CLASSIC", "BEAT 3 CPUS, FIRST TO 5"}, {"LONG GAME", "ONE MATCH, FIRST TO 11"}, {"WALL", "SOLO. HOW LONG CAN YOU RALLY?"}},
  [G_ASTRO]  = {{"CLASSIC", "3 SHIPS. CLEAR THE WAVES"}, {"ONE LIFE", "ONE SHIP, DOUBLE POINTS"}, {"TIME ATTACK", "2 MINUTES. SHIPS COME BACK"}},
  [G_BLOCKS] = {{"MARATHON", "GOES UNTIL YOU TOP OUT"}, {"ULTRA", "2 MINUTES. SCORE ALL YOU CAN"}, {"40 LINES", "CLEAR 40. FASTER = MORE POINTS"}},
  [G_RUNNER] = {{"CLASSIC", "RUN, JUMP, GRAB POWER-UPS"}, {"HARD", "STARTS FAST, MORE X'S"}, {"PURE", "NO POWER-UPS"}},
  [G_SIMON]  = {{"CLASSIC", "WATCH IT, THEN REPEAT IT"}, {"REVERSE", "REPEAT IT BACKWARDS"}, {"SPEED", "IT PLAYS FASTER EVERY ROUND"}},
  [G_BRICK]  = {{"CLASSIC", "3 BALLS. CLEAR THE WALL, GET A NEW ONE"}, {"ONE BALL", "ONE BALL. NO MISTAKES"}, {"ENDLESS", "THE WALL CREEPS DOWN. KEEP IT UP THERE"}},
  [G_MAZE]   = {{"CLASSIC", "3 LIVES. EAT A STAR, CHASE THE X'S"}, {"NO STARS", "NO POWER STARS. JUST RUN"}, {"TURBO", "EVERYTHING MOVES FASTER"}},
  [G_CROSS]  = {{"CLASSIC", "ROADS AND RIVERS. RIDE THE LOGS"}, {"ROADS ONLY", "JUST TRAFFIC. LOTS OF IT"}, {"RUSH", "TRAFFIC AND THE SCREEN KEEP SPEEDING UP"}},
  [G_CYCLE]  = {{"DUEL", "YOU VS ONE RIDER. EVERY ROUND IS FASTER"}, {"FREE FOR ALL", "YOU VS THREE RIDERS"}, {"BOOST", "TWO RIDERS. HOLD B TO BOOST"}},
  [G_PINBALL]= {{"CLASSIC", "3 BALLS. CLEAR THE TARGETS FOR MULTIBALL"}, {"ONE BALL", "ONE BALL. MAKE IT COUNT"}, {"FRENZY", "TWO BALLS AT ONCE. BUMPERS SCORE DOUBLE"}},
  [G_POP]    = {{"CLASSIC", "A NEW ROW AFTER 6 SHOTS THAT DON'T POP"}, {"ENDLESS", "A NEW ROW EVERY 5 SHOTS, NO MATTER WHAT"}, {"TIMED", "A NEW ROW EVERY 9 SECONDS"}},
  [G_SHOOT]  = {{"CLASSIC", "EVERY OTHER COLUMN IS SOLID. PINK CELLS ARE ARMOR"}, {"NO GAPS", "EVERY COLUMN IS SOLID"}, {"RAPID FIRE", "YOU NEVER STOP SHOOTING"}},
  [G_RHYTHMG]= {{"SLOW JAM", "A NICE EASY TEMPO"}, {"MAIN THEME", "A LITTLE FASTER"}, {"DOUBLE TIME", "GOOD LUCK"}},
  [G_QUEST]  = {{"NORMAL", "10 HP, 2 POTIONS. HOW DEEP CAN YOU GO?"}, {"HARD", "THE COLUMNS HIT HARDER"}, {"IRON STAR", "5 HP. NO POTIONS. NO LOOT"}},
  [G_DATES]  = {{"COLUMN", "SHY. STEADY. WANTS SOMEONE WHO STAYS"}, {"PIPE", "GREEN. CONFIDENT. FROM A DIFFERENT GAME"}, {"X", "TROUBLE. ENDS RUNS. LIKES DANGER"}},
  [G_ADVENT] = {{"THE GOLDEN FLAP", "FIND IT IN AS FEW MOVES AS YOU CAN"}},
};
int MODE = 0;
bool game_locked(int g) { static const int BIT[5] = {2, 4, 1, 8, 16}; return g >= G_SHOOT && !(STAT[STT_GENRES] & BIT[g - G_SHOOT]); }
int mode_count(int g) { int n = 0; while (n < MODE_COUNT && MODES[g][n].name) n++; return n; }
int BESTM[GAME_COUNT][MODE_COUNT];
int SET[SET_COUNT];
int BEST[GAME_COUNT], PLAYED[GAME_COUNT], LIVE[GAME_COUNT];
static uint64_t UNLOCKED = 0; static uint32_t ACHDONE = 0;
int STAT[STAT_COUNT];
static int HIST[GAME_COUNT][20], HISTN[GAME_COUNT];
static const char *STKEY[STAT_COUNT] = {"time", "flaps", "cols", "power", "close", "flips", "pu_run", "close_run", "drops", "perfect", "combo", "stack_lv", "opened", "stars", "boards", "noflag", "sweep_lv",
  "sn_stars", "sn_len", "pg_pts", "pg_rally", "pg_hard", "rocks", "ast_wave", "clean_wave", "lines", "quads", "blk_lv", "jumps", "night", "run_dist", "simon", "simon_taps", "story2_step", "story2_ends", "story_deaths", "story2_vars", "genres", "tickets", "daily_day", "daily_streak", "daily_best", "xp", "ptree", "reroll_day", "rerolls", "jackpots", "coins"};
static const char *GKEY[GAME_COUNT] = {"flappy", "stack", "sweeper", "snake", "pong", "asteroids", "blocks", "runner", "simon", "breaker", "maze", "crosser", "cycles", "pinball", "pop", "shooter", "rhythm", "quest", "dates", "adventure"};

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
    if (!strcmp(line, "hs_ini")) snprintf(HS_INI, 4, "%.3s", eq + 1);
    if (!strcmp(line, "unlocks")) UNLOCKED = (uint64_t)strtoull(eq + 1, NULL, 10);
    if (!strcmp(line, "achievements")) ACHDONE = (uint32_t)strtoul(eq + 1, NULL, 10);
    for (int i = 0; i < STAT_COUNT; i++) { char k[32]; snprintf(k, sizeof k, "stat_%s", STKEY[i]); if (!strcmp(line, k)) STAT[i] = v; }
    for (int g = 0; g < GAME_COUNT; g++) { char k[32], k2[32];
      /* history was saved by number before 2.0 (14 games, the genre games at 9..13) */
      snprintf(k, sizeof k, "hist_%s", GKEY[g]); int old = g < G_BRICK ? g : g >= G_SHOOT ? g - (G_SHOOT - G_BRICK) : -1; snprintf(k2, sizeof k2, "hist_%d", old);
      if (!strcmp(line, k) || (old >= 0 && !strcmp(line, k2))) { HISTN[g] = 0; for (char *p = eq + 1; *p && HISTN[g] < 20; ) { HIST[g][HISTN[g]++] = (int)strtol(p, &p, 10); if (*p == ',') p++; else break; } } }
    for (int g = 0; g < GAME_COUNT; g++) {
      char k[32]; snprintf(k, sizeof k, "best_%s", GKEY[g]); if (!strcmp(line, k) && v > BESTM[g][0]) BESTM[g][0] = v;   /* from before modes */
      for (int m = 0; m < MODE_COUNT; m++) { snprintf(k, sizeof k, "best_%s_%d", GKEY[g], m); if (!strcmp(line, k)) BESTM[g][m] = v; }
      snprintf(k, sizeof k, "played_%s", GKEY[g]); if (!strcmp(line, k)) PLAYED[g] = v;
      snprintf(k, sizeof k, "gxp_%s", GKEY[g]); if (!strcmp(line, k)) GXP[g] = v;
      for (int m = 0; m < MODE_COUNT; m++) { snprintf(k, sizeof k, "hs_%s_%d", GKEY[g], m); if (strcmp(line, k)) continue;
        int i = 0; for (char *p = eq + 1; *p && i < HS_N; i++) { char ini[4] = "---"; int sc = 0, used = 0;
          if (sscanf(p, "%3[A-Z-]:%d%n", ini, &sc, &used) < 2) break; snprintf(HS[g][m][i].ini, 4, "%s", ini); HS[g][m][i].score = sc; p += used; if (*p == ',') p++; } }
      snprintf(k, sizeof k, "gperk_%s", GKEY[g]); if (!strcmp(line, k)) GPERK[g] = v & 7;
    }
  }
  free(t);
  if (SET[S_SWAP] > 1) SET[S_SWAP] = 0;
  for (int g = 0; g < GAME_COUNT; g++) BEST[g] = BESTM[g][0];
  if (!is_unlocked(0, SET[S_THEME])) SET[S_THEME] = 0;
  if (!is_unlocked(1, SET[S_BG])) SET[S_BG] = 0;
  if (!is_unlocked(UK_SHAPE, SET[S_SHAPE])) SET[S_SHAPE] = 0;
  if (!is_unlocked(UK_TRAIL, SET[S_TRAIL])) SET[S_TRAIL] = 0;
  if (!is_unlocked(UK_WIPE, SET[S_WIPE])) SET[S_WIPE] = 0;
}
void settings_save(void) {
  if (DEMO) return;
  static char buf[32768]; int n = 0;
  for (int i = 0; i < SET_COUNT; i++) n += snprintf(buf + n, sizeof buf - n, "%s=%d\n", SETDEF[i].key, SET[i]);
  n += snprintf(buf + n, sizeof buf - n, "hs_ini=%s\n", HS_INI);
  for (int g = 0; g < GAME_COUNT; g++) for (int m = 0; m < MODE_COUNT; m++) { if (!HS[g][m][0].score) continue;
    n += snprintf(buf + n, sizeof buf - n, "hs_%s_%d=", GKEY[g], m);
    for (int k = 0; k < HS_N && HS[g][m][k].score; k++) n += snprintf(buf + n, sizeof buf - n, "%s%s:%d", k ? "," : "", HS[g][m][k].ini, HS[g][m][k].score);
    n += snprintf(buf + n, sizeof buf - n, "\n"); }
  for (int g = 0; g < GAME_COUNT; g++) n += snprintf(buf + n, sizeof buf - n, "gxp_%s=%d\ngperk_%s=%d\n", GKEY[g], GXP[g], GKEY[g], GPERK[g]);
  for (int g = 0; g < GAME_COUNT; g++) { n += snprintf(buf + n, sizeof buf - n, "played_%s=%d\n", GKEY[g], PLAYED[g]);
    for (int m = 0; m < MODE_COUNT; m++) n += snprintf(buf + n, sizeof buf - n, "best_%s_%d=%d\n", GKEY[g], m, BESTM[g][m]); }
  n += snprintf(buf + n, sizeof buf - n, "unlocks=%llu\nachievements=%u\n", (unsigned long long)UNLOCKED, (unsigned)ACHDONE);
  for (int i = 0; i < STAT_COUNT; i++) n += snprintf(buf + n, sizeof buf - n, "stat_%s=%d\n", STKEY[i], STAT[i]);
  for (int g = 0; g < GAME_COUNT; g++) { n += snprintf(buf + n, sizeof buf - n, "hist_%s=", GKEY[g]);
    for (int i = 0; i < HISTN[g]; i++) n += snprintf(buf + n, sizeof buf - n, i ? ",%d" : "%d", HIST[g][i]); n += snprintf(buf + n, sizeof buf - n, "\n"); }
  plat_save(buf);
}
void best_submit(int game, int score) {
  if (DEMO) return;
  if (score > BEST[game]) BEST[game] = score;
  if (score > BESTM[game][MODE]) { BESTM[game][MODE] = score; settings_save(); }
}
int best_any(int g) { int b = 0; for (int m = 0; m < MODE_COUNT; m++) if (BESTM[g][m] > b) b = BESTM[g][m]; return b; }
void mode_set(int g, int m) {
  MODE = m; CUR_GAME = g; BEST[g] = BESTM[g][m];
  /* the older games' modes are made from their old settings */
  if (g == G_FLAPPY && m == 3) { SET[F_SPEED] = 1; SET[F_POWERUPS] = 1; SET[F_XCOLS] = SET[F_MOVERS] = SET[F_FLIP] = SET[F_CLOSE] = SET[F_RAMP] = 0; return; }
  if (g == G_FLAPPY) { int pure = m == 1; SET[F_SPEED] = m == 2 ? 2 : 1; SET[F_POWERUPS] = SET[F_XCOLS] = SET[F_MOVERS] = SET[F_FLIP] = SET[F_CLOSE] = !pure; SET[F_RAMP] = 1; }
  if (g == G_STACK) { int pure = m == 1; SET[K_SPEED] = m == 2 ? 2 : 1; SET[K_BONUS] = SET[K_TRICKS] = SET[K_GHOSTS] = SET[K_GROW] = !pure; }
  if (g == G_SWEEP) { SET[W_BOARD] = m; SET[W_XS] = m; SET[W_STARS] = 2; SET[W_FLAGS] = SET[W_CHORD] = SET[W_LEVELUP] = 1; }
  if (SET[S_REDUCE]) SET[K_ORBIT] = 0; else SET[K_ORBIT] = 1;
}
void erase_all(void) {
  memset(BESTM, 0, sizeof BESTM); memset(BEST, 0, sizeof BEST); memset(PLAYED, 0, sizeof PLAYED); memset(LIVE, 0, sizeof LIVE);
  memset(STAT, 0, sizeof STAT); memset(GXP, 0, sizeof GXP); memset(HS, 0, sizeof HS); memset(GPERK, 0, sizeof GPERK); memset(HISTN, 0, sizeof HISTN); UNLOCKED = 0; ACHDONE = 0;
  settings_defaults(); settings_apply(); settings_save();
}

/* ---------------- unlocks ---------------- */
const Unlock UNLOCKS[] = {
  {0, 0, -2, 0}, {0, 5, -2, 0}, {0, 1, G_FLAPPY, 25}, {0, 2, G_STACK, 20}, {0, 3, G_SWEEP, 150}, {0, 4, -1, 50},
  {1, 3, -2, 0}, {1, 0, -2, 0}, {1, 1, G_FLAPPY, 50}, {1, 2, G_STACK, 40}, {1, 4, G_SWEEP, 300}, {1, 5, G_FLAPPY, 100},
  /* new entries go at the end so saved unlocks keep their slots */
  {UK_SHAPE, 0, -2, 0}, {UK_SHAPE, 1, G_FLAPPY, 30}, {UK_SHAPE, 2, -3, 1}, {UK_SHAPE, 3, -3, 9}, {UK_SHAPE, 4, G_STACK, 30},
  {UK_TRAIL, 0, -2, 0}, {UK_TRAIL, 1, -3, 0}, {UK_TRAIL, 2, -3, 4}, {UK_TRAIL, 3, -3, 2}, {UK_TRAIL, 4, -3, 3}, {UK_TRAIL, 5, G_FLAPPY, 75},
  {UK_WIPE, 0, -2, 0}, {UK_WIPE, 1, -3, 11}, {UK_WIPE, 2, -3, 7}, {UK_WIPE, 3, -3, 6},
  /* from the six newer games */
  {UK_COLOR, 6, G_SNAKE, 30}, {UK_COLOR, 7, G_RUNNER, 800}, {UK_COLOR, 8, G_ASTRO, 3000}, {UK_COLOR, 9, -3, 27},
  {UK_BG, 6, -3, 16}, {UK_BG, 7, G_BLOCKS, 5000},
  {UK_TRAIL, 6, -2, 0},
  /* prize counter only */
  {UK_COLOR, 10, -4, 250}, {UK_TRAIL, 7, -4, 200},
  /* 2.0: a player shape from each new game */
  {UK_SHAPE, 5, G_BRICK, 60}, {UK_SHAPE, 6, G_MAZE, 300}, {UK_SHAPE, 7, G_CROSS, 50}, {UK_SHAPE, 8, G_CYCLE, 40}, {UK_SHAPE, 9, G_PINBALL, 2000}, {UK_SHAPE, 10, G_POP, 150},
};
const int UNLOCK_COUNT = sizeof(UNLOCKS) / sizeof(UNLOCKS[0]);
static const char *GNAME[GAME_COUNT] = {"FLAPPY PHILLY", "PHILLY STACK", "PHILLY SWEEPER", "PHILLY SNAKE", "PHILLY PONG", "PHILLY ASTEROIDS", "PHILLY BLOCKS", "PHILLY RUNNER", "PHILLY SIMON", "PHILLY BREAKER", "PHILLY MAZE", "PHILLY CROSSER", "PHILLY CYCLES", "PHILLY PINBALL", "PHILLY POP", "PHILLY SHOOTER", "PHILLY RHYTHM", "PHILLY QUEST", "PHILLY DATES", "PHILLY ADVENTURE"};
static bool earned(int i) {
  const Unlock *u = &UNLOCKS[i]; if (u->game == -2) return true; if (u->game == -4) return false;
  if (u->game == -1) { int t = 0; for (int g = 0; g < GAME_COUNT; g++) t += PLAYED[g]; return t >= u->need; }
  if (u->game == -3) return ach_done(u->need);
  return best_any(u->game) >= u->need || LIVE[u->game] >= u->need;
}
int unlock_index(int kind, int value) { for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].kind == kind && UNLOCKS[i].value == value) return i; return -1; }
bool is_unlocked(int kind, int value) { int i = unlock_index(kind, value); return i < 0 || UNLOCKS[i].game == -2 || (UNLOCKED >> i & 1ull); }
int unlock_check(void) {
  for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].game != -2 && !(UNLOCKED >> i & 1ull) && earned(i)) { UNLOCKED |= 1ull << i; settings_save(); return i; }
  return -1;
}
int unlock_total(void) { int n = 0; for (int i = 0; i < UNLOCK_COUNT; i++) n += is_unlocked(UNLOCKS[i].kind, UNLOCKS[i].value); return n; }
const char *unlock_need(int i, char *buf, int n) {
  const Unlock *u = &UNLOCKS[i];
  if (u->game == -2) snprintf(buf, n, "UNLOCKED FROM THE START");
  else if (u->game == -3) snprintf(buf, n, "ACHIEVEMENT: %s", ACH[u->need].name);
  else if (u->game == -4) snprintf(buf, n, "ONLY AT THE PRIZE COUNTER: %d TICKETS", u->need);
  else if (u->game == -1) { int t = 0; for (int g = 0; g < GAME_COUNT; g++) t += PLAYED[g]; snprintf(buf, n, "PLAY %d GAMES (%d SO FAR)", u->need, t); }
  else snprintf(buf, n, "SCORE %d IN %s (BEST %d)", u->need, GNAME[u->game], best_any(u->game));
  return buf;
}

const char *unlock_name(int i) {
  const Unlock *u = &UNLOCKS[i];
  return u->kind == UK_COLOR ? THEMES[u->value].name : u->kind == UK_BG ? SETDEF[S_BG].opts[u->value] : u->kind == UK_SHAPE ? SETDEF[S_SHAPE].opts[u->value]
       : u->kind == UK_TRAIL ? SETDEF[S_TRAIL].opts[u->value] : SETDEF[S_WIPE].opts[u->value];
}

int unlock_price_full(int i);
int unlock_price(int i) { int p = unlock_price_full(i); return ptree(PT_BARGAIN) ? p * 4 / 5 : p; }
int unlock_price_full(int i) { const Unlock *u = &UNLOCKS[i]; if (u->game == -4) return u->need; if (u->game == -3) return 150; if (u->game == -1) return 50;
  return u->kind == UK_SHAPE ? 90 : u->kind <= UK_BG ? 60 : 75; }
void unlock_give(int i) { if (i >= 0 && i < UNLOCK_COUNT) { UNLOCKED |= 1ull << i; settings_save(); } }
bool unlock_has(int i) { return UNLOCKS[i].game == -2 || (UNLOCKED >> i & 1ull); }
bool unlock_buy(int i) { if (unlock_has(i) || STAT[STT_TICKETS] < unlock_price(i)) return false; STAT[STT_TICKETS] -= unlock_price(i); UNLOCKED |= 1ull << i; settings_save(); return true; }
int unlocks_left(int g) { int n = 0; for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].game == g && !(UNLOCKED >> i & 1ull)) n++; return n; }
int unlock_next(int g) { int b = -1; for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].game == g && !(UNLOCKED >> i & 1ull) && (b < 0 || UNLOCKS[i].need < UNLOCKS[b].need)) b = i; return b; }

/* ---------------- stats ---------------- */
void stat_add(int s, int n) { if (!DEMO) STAT[s] += n; }
void stat_max(int s, int v) { if (!DEMO && v > STAT[s]) STAT[s] = v; }
void hist_push(int g, int score) {
  if (DEMO) return;
  if (HISTN[g] == 20) { memmove(HIST[g], HIST[g] + 1, sizeof(int) * 19); HISTN[g]--; }
  HIST[g][HISTN[g]++] = score;
}
int hist_get(int g, int *out) { memcpy(out, HIST[g], sizeof(int) * HISTN[g]); return HISTN[g]; }

/* ---------------- achievements ---------------- */
const Achievement ACH[] = {
  {"HAT TRICK", "3 POWER-UPS IN ONE FLAPPY RUN", 3},            /* 0 */
  {"UPSIDE DOWN", "MAKE IT BACK FROM THE FLIP", 1},              /* 1 */
  {"CLOSE SHAVE", "10 CLOSE CALLS IN ONE RUN", 10},              /* 2 */
  {"CLEAN CUT", "5 PERFECT DROPS IN A ROW", 5},                  /* 3 */
  {"NO FLAGS NEEDED", "CLEAR A SWEEPER BOARD, NO FLAGS", 1},      /* 4 */
  {"HIGH FLYER", "SCORE 100 IN FLAPPY PHILLY", 100},            /* 5 */
  {"SKYSCRAPER", "REACH LEVEL 50 IN PHILLY STACK", 50},          /* 6 */
  {"BOMB SQUAD", "CLEAR SWEEPER LEVEL 5", 5},                    /* 7 */
  {"STARGAZER", "FIND 10 STARS IN SWEEPER", 10},                 /* 8 */
  {"FREQUENT FLYER", "FLAP 1,000 TIMES", 1000},                  /* 9 */
  {"REGULAR", "PLAY 50 GAMES", 50},                              /* 10 */
  {"THE FULL ARCADE", "PLAY ALL 9 GAMES", 9},                    /* 11 */
  {"SNACK TIME", "EAT 100 STARS IN SNAKE", 100},                 /* 12 */
  {"LONG BOY", "GROW YOUR SNAKE TO 30", 30},                     /* 13 */
  {"FAST FOOD", "SCORE 25 IN SNAKE SPEED RUN", 25},              /* 14 */
  {"RALLY", "A 20-HIT RALLY IN PONG", 20},                       /* 15 */
  {"GIANT SLAYER", "BEAT THE HARD CPU IN PONG", 1},              /* 16 */
  {"WALL BALL", "SCORE 50 IN PONG WALL", 50},                    /* 17 */
  {"DEMOLITION", "BREAK 500 STARS IN ASTEROIDS", 500},           /* 18 */
  {"WAVE RIDER", "REACH WAVE 10 IN ASTEROIDS", 10},              /* 19 */
  {"UNTOUCHABLE", "CLEAR A WAVE WITHOUT GETTING HIT", 1},        /* 20 */
  {"FOUR AT ONCE", "CLEAR 4 LINES AT ONCE IN BLOCKS", 1},        /* 21 */
  {"LINE COOK", "CLEAR 100 LINES IN BLOCKS", 100},               /* 22 */
  {"LEVEL TEN", "REACH LEVEL 10 IN BLOCKS", 10},                 /* 23 */
  {"GO THE DISTANCE", "SCORE 1,000 IN RUNNER", 1000},            /* 24 */
  {"HOPPER", "JUMP 500 TIMES IN RUNNER", 500},                   /* 25 */
  {"NIGHT OWL", "RUN UNTIL NIGHT FALLS", 1},                     /* 26 */
  {"GOOD MEMORY", "REACH ROUND 10 IN SIMON", 10},                /* 27 */
  {"BACKWARDS", "ROUND 8 IN SIMON REVERSE", 8},                  /* 28 */
  {"TOTAL RECALL", "REACH ROUND 20 IN SIMON", 20},               /* 29 */
};
const int ACH_COUNT = sizeof(ACH) / sizeof(ACH[0]);
int ach_value(int i) {
  int t = 0, every = 0; for (int g = 0; g < GAME_COUNT; g++) { t += PLAYED[g]; every += PLAYED[g] > 0; }
  switch (i) {
    case 0: return STAT[STT_BEST_PU_RUN]; case 1: return STAT[STT_FLIPS]; case 2: return STAT[STT_BEST_CLOSE_RUN];
    case 3: return STAT[STT_COMBO]; case 4: return STAT[STT_NOFLAG]; case 5: return maxf(best_any(G_FLAPPY), LIVE[G_FLAPPY]);
    case 6: return STAT[STT_STACK_LEVEL]; case 7: return STAT[STT_SWEEP_LEVEL]; case 8: return STAT[STT_STARS]; case 9: return STAT[STT_FLAPS];
    case 10: return t; case 11: return every;
    case 12: return STAT[STT_SNAKE_STARS]; case 13: return STAT[STT_SNAKE_LEN]; case 14: return BESTM[G_SNAKE][2];
    case 15: return STAT[STT_PONG_RALLY]; case 16: return STAT[STT_PONG_HARD]; case 17: return BESTM[G_PONG][2];
    case 18: return STAT[STT_ROCKS]; case 19: return STAT[STT_AST_WAVE]; case 20: return STAT[STT_CLEAN_WAVE];
    case 21: return STAT[STT_QUADS]; case 22: return STAT[STT_LINES]; case 23: return STAT[STT_BLOCK_LEVEL];
    case 24: return maxf(best_any(G_RUNNER), LIVE[G_RUNNER]); case 25: return STAT[STT_JUMPS]; case 26: return STAT[STT_NIGHT];
    case 27: return STAT[STT_SIMON_ROUND]; case 28: return BESTM[G_SIMON][1]; default: return STAT[STT_SIMON_ROUND];
  }
}
bool ach_done(int i) { return ACHDONE >> i & 1; }
int ach_check(void) {
  for (int i = 0; i < ACH_COUNT; i++) if (!ach_done(i) && ach_value(i) >= ACH[i].need) { ACHDONE |= 1u << i; settings_save(); return i; }
  return -1;
}
int ach_total(void) { int n = 0; for (int i = 0; i < ACH_COUNT; i++) n += ach_done(i); return n; }
const char *ach_reward(int i) {
  static char b[48];
  for (int k = 0; k < UNLOCK_COUNT; k++) if (UNLOCKS[k].game == -3 && UNLOCKS[k].need == i) {
    static const char *KN[UK_KINDS] = {"COLOR", "BACKGROUND", "SHAPE", "BURSTS", "WIPE"};
    snprintf(b, sizeof b, "%s %s", unlock_name(k), KN[UNLOCKS[k].kind]); return b; }
  return NULL;
}

/* ---------------- skill trees ---------------- */
int GXP[GAME_COUNT], GPERK[GAME_COUNT], CUR_GAME;
const Perk PTREE[PT_COUNT] = {
  {"LUCKY", "+15% TICKETS FROM EVERY RUN"}, {"BARGAIN", "EVERYTHING AT THE PRIZE COUNTER IS 20% OFF"}, {"JACKPOT", "1 RUN IN 10 PAYS TRIPLE TICKETS"},
  {"STREAK SAVER", "MISS ONE DAY AND YOUR DAILY STREAK SURVIVES"}, {"DOUBLE DAILY", "DAILY CHALLENGE REWARDS ARE DOUBLED"}, {"REROLL", "PRESS X ON THE DAILY SCREEN FOR A NEW CHALLENGE, ONCE A DAY"},
  {"QUICK STUDY", "+25% XP FOR YOU AND THE GAME"}, {"COLLECTOR", "+1 TICKET FOR EVERY POWER-UP YOU GRAB"}, {"MASTER", "+1 SKILL POINT IN EVERY GAME'S TREE"},
};
#define FAN {"FAN", "+25% TICKETS FROM THIS GAME"}
#define SHIELDS FAN, {"SHIELD START", "EVERY RUN STARTS WITH A SHIELD"}, {"LONG POWER-UPS", "POWER-UPS LAST 50% LONGER"}
const Perk GTREE[GAME_COUNT][3] = {
  [G_FLAPPY] = {SHIELDS}, [G_SNAKE] = {SHIELDS}, [G_PONG] = {SHIELDS}, [G_ASTRO] = {SHIELDS}, [G_RUNNER] = {SHIELDS},
  [G_BRICK] = {SHIELDS}, [G_MAZE] = {SHIELDS}, [G_CROSS] = {SHIELDS},
  [G_SHOOT] = {SHIELDS}, [G_RHYTHMG] = {SHIELDS}, [G_QUEST] = {SHIELDS}, [G_DATES] = {SHIELDS}, [G_ADVENT] = {SHIELDS},
  [G_STACK] = {FAN, {"WIDE START", "YOUR FIRST BLOCK IS ONE PIXEL WIDER"}, {"SLOW START", "THE BLOCK STARTS 20% SLOWER"}},
  [G_SWEEP] = {FAN, {"SECOND CHANCE", "THE FIRST X YOU HIT EACH RUN IS FORGIVEN"}, {"STAR HUNTER", "STARS ARE WORTH DOUBLE"}},
  [G_BLOCKS] = {FAN, {"SLOW DROP", "PIECES FALL 25% SLOWER"}, {"SOFT LANDING", "MORE TIME TO SLIDE A PIECE BEFORE IT LOCKS"}},
  [G_SIMON] = {FAN, {"ONE MISTAKE", "THE FIRST WRONG TAP REPLAYS THE PATTERN"}, {"SLOW SHOW", "THE PATTERN PLAYS 30% SLOWER"}},
  [G_CYCLE] = {FAN, {"HEAD START", "THE OTHER RIDERS WAIT A MOMENT EACH ROUND"}, {"STEADY", "THE OTHER RIDERS ARE 10% SLOWER"}},
  [G_PINBALL] = {FAN, {"LONG SAVE", "BALL SAVE LASTS 12 SECONDS"}, {"EXTRA BALL", "ONE MORE BALL EVERY GAME"}},
  [G_POP] = {FAN, {"BREATHER", "TWO MORE SHOTS BEFORE A NEW ROW"}, {"BIG POPPER", "BIG POPS NEED 6, NOT 8, AND LAST LONGER"}},
};
int level_need(int level, int base) { return base * level * (level + 1) / 2; }
int level_for(int xp, int base) { int l = 0; while (level_need(l + 1, base) <= xp && l < 99) l++; return l; }
static int spent_player(void) { int s = 0; for (int i = 0; i < PT_COUNT; i++) if (STAT[STT_PTREE] >> i & 1) s += perk_cost(i % 3); return s; }
static int spent_game(int g) { int s = 0; for (int k = 0; k < 3; k++) if (GPERK[g] >> k & 1) s += perk_cost(k); return s; }
int player_level(void) { return level_for(STAT[STT_XP], PXP_BASE); }
int player_points(void) { return player_level() - spent_player(); }
int game_level(int g) { return level_for(GXP[g], GXP_BASE); }
int game_points(int g) { return game_level(g) + (ptree(PT_MASTER) ? 1 : 0) - spent_game(g); }
bool ptree(int node) { return STAT[STT_PTREE] >> node & 1; }
bool gperk(int g, int k) { return g >= 0 && g < GAME_COUNT && (GPERK[g] >> k & 1); }
bool ptree_can(int node) { return !ptree(node) && (node % 3 == 0 || ptree(node - 1)) && player_points() >= perk_cost(node % 3); }
bool gperk_can(int g, int k) { return !gperk(g, k) && (k == 0 || gperk(g, k - 1)) && game_points(g) >= perk_cost(k); }
bool ptree_buy(int node) { if (!ptree_can(node)) return false; STAT[STT_PTREE] |= 1 << node; settings_save(); return true; }
bool gperk_buy(int g, int k) { if (!gperk_can(g, k)) return false; GPERK[g] |= 1 << k; settings_save(); return true; }
float pu_mul(void) { return gperk(CUR_GAME, 2) && GTREE[CUR_GAME][2].name[0] == 'L' ? 1.5f : 1; }
bool shield_start(void) { return gperk(CUR_GAME, 1) && GTREE[CUR_GAME][1].name[0] == 'S' && GTREE[CUR_GAME][1].name[1] == 'H'; }
bool my_perk(int k) { return gperk(CUR_GAME, k); }

/* ---------------- attract mode and high score tables ---------------- */
bool DEMO = false;
HiScore HS[GAME_COUNT][MODE_COUNT][HS_N];
char HS_INI[4] = "AAA";
int hs_rank(int g, int m, int score) {
  if (score <= 0) return -1;
  for (int i = 0; i < HS_N; i++) if (score > HS[g][m][i].score) return i;
  return -1;
}
void hs_insert(int g, int m, const char *ini, int score) {
  int r = hs_rank(g, m, score); if (r < 0) return;
  memmove(&HS[g][m][r + 1], &HS[g][m][r], sizeof(HiScore) * (HS_N - 1 - r));
  snprintf(HS[g][m][r].ini, 4, "%.3s", ini); HS[g][m][r].score = score; snprintf(HS_INI, 4, "%.3s", ini); settings_save();
}
