/* Philly Arcade: the title, the game shelf, modes, pause, results, settings, customize, awards, stats, credits,
   and the frame loop around the nine games. */
#include "app.h"
#include "game.h"

const GameDef *const GAMES[GAME_COUNT] = {&GAME_FLAPPY, &GAME_STACK, &GAME_SWEEP, &GAME_SNAKE, &GAME_PONG, &GAME_ASTRO, &GAME_BLOCKS, &GAME_RUNNER, &GAME_SIMON, &GAME_SHOOT, &GAME_RHYTHMG, &GAME_QUEST, &GAME_DATES, &GAME_ADVENT};
static const char *DESC[GAME_COUNT][2] = {
  {"FLAP THROUGH THE GAPS.", "GRAB POWER-UPS ON THE WAY."}, {"DROP THE BLOCK ON THE STACK.", "WHATEVER HANGS OVER IS GONE."},
  {"OPEN EVERY SQUARE", "WITHOUT HITTING AN X."}, {"EAT STARS, GROW LONGER.", "DON'T BITE YOURSELF."},
  {"YOU VS THE CPU.", "A STAR FOR A BALL."}, {"YOUR SHIP IS THE PLAY BUTTON.", "BREAK THE STARS."},
  {"FALLING BLOCKS. CLEAR LINES.", "DON'T LET THEM REACH THE TOP."}, {"RUN, JUMP THE X'S,", "DUCK THE TRIANGLES."},
  {"WATCH THE PATTERN,", "THEN PLAY IT BACK."},
  {"EVERY FLAP SHOOTS.", "BLAST YOUR OWN GAPS."}, {"FLAP ON THE BEAT.", "THREE SONGS. BUILD A COMBO."},
  {"A DUNGEON OF COLUMNS.", "FLY, FIGHT, LEVEL UP."}, {"THREE COLUMNS TO DATE.", "EVERY FLIGHT IS A DATE."},
  {"A TEXT ADVENTURE.", "FIND THE GOLDEN FLAP."},
};
static const char *SHORT[GAME_COUNT] = {"FLAPPY", "STACK", "SWEEPER", "SNAKE", "PONG", "ASTEROIDS", "BLOCKS", "RUNNER", "SIMON", "SHOOTER", "RHYTHM", "QUEST", "DATES", "ADVENTURE"};

enum { ST_MENU, ST_GAME, ST_PAUSE, ST_SETTINGS, ST_CREDITS, ST_UNLOCKS, ST_TITLE, ST_AWARDS, ST_STATS, ST_MODES, ST_RESULTS, ST_PRIZES, ST_DAILY };
static int state = ST_TITLE, lastGame = 0, gameId = 0, pauseSel = 0, menuBtn = 0, modeSel = 0, lastMode[GAME_COUNT];
static float T = 0, carX = 0, stateT = 0, overT = 0, colorT = 0;
static bool dirty = false;
static char toast[48]; static float toastT = 0; static char toastQ[12][48]; static int toastN = 0;
static int setPage = 0, setRow = 0;
static int shotMsg = 0; static float shotT = 0;
static float baseRoll, basePitch, tiltYaw, tiltPitch, stickYaw, stickPitch; static bool tiltInit = false;
/* the screen wipe used when a game starts or ends */
static Wipe SW = {-1, false}; static int swTo = -1;
/* what was earned during the last run, shown on the results screen */
static char runNew[6][48]; static int runNewN = 0, prevBest = 0; static bool newBest = false;

static bool hit(const Input *in, float x, float y, float w, float h) { return in->touchDown && in->tx >= x && in->tx < x + w && in->ty >= y && in->ty < y + h; }
bool ONE = false;   /* browser build only: see app.h */
static void go(int s) { state = s; stateT = 0; }
static void go_wipe(int s) { if (swTo >= 0) return; swTo = s; wipe_start(&SW); }
static void top_bar(const char *t, const char *r) {
  Col ink = cINK(), bg = cBG(); pen_depth(Z_POP, 0); fill_rect(-200, -200, VW + 400, 270, ink); text_at(t, 24, 18, 5, bg);
  if (r) text_at(r, VW - 24 - text_width(r) * 5, 18, 5, bg);
}
static void pill(const char *t, float y, float u, Col b, Col f) { f = rd(f, b); float w = text_width(t) * u + 60; pen_depth(Z_WIPE - .04f, 0); fill_rrect(VW / 2 - w / 2, y - u * 5, w, u * 10, u * 5, b); pen_depth(Z_WIPE - .02f, 0); text_c(t, VW / 2, y, u, f, NULL); }
static void bot_head(const char *t, const char *r) { Col ink = cINK(), bg = cBG(); fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 30, ink); text_at(t, 10, 8, 2, bg); if (r) text_at(r, BOT_W - 10 - text_width(r) * 2, 8, 2, bg); }
static void row(float y, float h, const char *l, const char *v, bool sel) {
  Col ink = cINK(), pk = cPINK();
  if (sel) fill_rrect(10, y, 300, h, 12, pk); else stroke_rrect(11, y + 1, 298, h - 2, 12, 2, ink);
  Col tc = sel ? on(pk) : ink;
  text_at(l, 24, y + h / 2 - 7, 2, tc);
  if (v) text_at(v, 296 - text_width(v) * 2, y + h / 2 - 7, 2, tc);
}
static Col mix(Col a, Col b, float t) { Col c = {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t)}; return c; }

/* ---------------- shared pieces ---------------- */
static void backdrop_kind(int kind, float sx, float sy) {
  /* a very light texture far behind the game; it drifts slower than the play for a little parallax */
  if (kind == 3) return;
  static const float AMT[8] = {.03f, .07f, .045f, 0, .055f, .05f, .06f, .05f};
  Col bg = cBG(), ink = cINK(); float amt = AMT[kind];
  Col tint = {lerpf(bg.r, ink.r, amt), lerpf(bg.g, ink.g, amt), lerpf(bg.b, ink.b, amt)};
  pen_depth(Z_FAR, 0);
  const float C = 40, M = 120;
  float ox = -fmodf(sx, C), oy = fmodf(sy, C); if (oy > 0) oy -= C;
  if (kind == 0) {
    for (float x = ox - M; x < VW + M; x += C) for (float y = oy - M; y < VH + M; y += C) fill_rrect(x + 3, y + 3, C - 6, C - 6, 7, tint);
  } else if (kind == 1) {
    int r = 0; float D = 20, oxd = -fmodf(sx, D * 2);
    for (float y = oy - M; y < VH + M; y += D, r++) for (float x = oxd - M + (r % 2) * D; x < VW + M; x += D * 2) fill_rect(x - 3, y - 3, 6, 6, tint);
  } else if (kind == 2) {
    for (float x = ox - M; x < VW + M; x += C) fill_rect(x - 1, -M, 2, VH + 2 * M, tint);
    for (float y = oy - M; y < VH + M; y += C) fill_rect(-M, y - 1, VW + 2 * M, 2, tint);
  } else {
    /* scattered little stars or X's on an 80-unit grid, each nudged by a fixed hash */
    const float S = 80; float ox2 = -fmodf(sx, S), oy2 = fmodf(sy, S); if (oy2 > 0) oy2 -= S;
    int base = (int)floorf(sx / S), basey = (int)floorf(-sy / S);
    int i = 0;
    for (float x = ox2 - M; x < VW + M; x += S, i++) { int j = 0; for (float y = oy2 - M; y < VH + M; y += S, j++) {
      int hx = base + i, hy = basey + j; float h = sinf(hx * 12.9898f + hy * 78.233f) * 43758.55f; h -= floorf(h);
      float h2 = sinf(hx * 39.34f + hy * 11.13f) * 2381.9f; h2 -= floorf(h2);
      float px = x + 18 + h * 44, py = y + 18 + h2 * 44, sz = 9 + h * 6;
      if (kind == 4) shape(&MESH_STAR, px, py, sz, h2 * 6.28f, tint, false, 0); else if (kind == 6) shape(&MESH_X, px, py, sz * .8f, (float)M_PI / 4, tint, false, 0);
      else if (kind == 7) stroke_rrect(px - sz * .5f, py - sz * .5f, sz, sz, sz * .25f, 2.5f, tint); else shape(&MESH_X, px, py, sz * .8f, 0, tint, false, 0);
    } }
  }
}
void backdrop(float sx, float sy) { backdrop_kind(SET[S_BG], sx, sy); }

/* ---------------- starting and ending games ---------------- */
static void begin_game(void) {
  settings_apply(); music_track(0); STORY_EXIT = 0; STORY_NOQUIT = false;
  gameId = lastGame; mode_set(gameId, modeSel); lastMode[gameId] = modeSel;
  prevBest = BESTM[gameId][MODE]; runNewN = 0; newBest = false; overT = 0;
  GAMES[gameId]->start(); music(false); settings_save();
}
static void to_menu(void) { settings_apply(); music(false); music_track(0); STORY_NOQUIT = false; STORY_EXIT = 0; settings_save(); go(ST_MENU); menuBtn = 0; music(SET[S_MUSIC] > 0); }

/* ---------------- the game shelf ---------------- */
/* top screen: a row of game cards, the picked one forward in pink. bottom: about the game, PLAY, and four buttons */
static const char *MENU_BTN[6] = {"CUSTOMIZE", "PRIZES", "DAILY", "AWARDS", "STATS", "SETTINGS"};
static int prizeSel = 0, prizeScroll = 0; static float buyT = 0;
static int unlockSel = 0, unlockTab = 0, awardSel = 0, awardScroll = 0, statTab = 0;
static void open_modes(void) { modeSel = lastMode[lastGame]; mode_set(lastGame, modeSel); gameId = lastGame; GAMES[lastGame]->start(); go(ST_MODES); sfx(SFX_SELECT); }
/* one-screen shelf: PLAY plus the six buttons in one row along the bottom */
#define MB_Y 494
#define MB_H 64
static float mbx(int i) { return i == 0 ? 24 : 264 + (i - 1) * 119; }
static float mbw(int i) { return i == 0 ? 226 : 111; }
static void menu_update(const Input *in, Frame *f) {
  int pg = lastGame, pb = menuBtn;
  if (in->down & (K_L | K_ZL)) lastGame = lastGame > 0 ? lastGame - 1 : lastGame;
  if (in->down & (K_R | K_ZR)) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame;
  if (menuBtn == 0) { if (in->down & K_LEFT) lastGame = lastGame > 0 ? lastGame - 1 : lastGame; if (in->down & K_RIGHT) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame; }
  else if (ONE) { if ((in->down & K_LEFT) && menuBtn > 1) menuBtn--; if ((in->down & K_RIGHT) && menuBtn < 6) menuBtn++; }
  else { int c = (menuBtn - 1) % 3; if ((in->down & K_LEFT) && c > 0) menuBtn--; if ((in->down & K_RIGHT) && c < 2) menuBtn++; }
  if (ONE) { if (in->down & K_DOWN) menuBtn = menuBtn ? menuBtn : 1; if (in->down & K_UP) menuBtn = 0; }
  else { if (in->down & K_DOWN) menuBtn = menuBtn == 0 ? 1 : menuBtn <= 3 ? menuBtn + 3 : menuBtn;
    if (in->down & K_UP) menuBtn = menuBtn >= 4 ? menuBtn - 3 : 0; }
  if (in->down & K_X) { int g; do g = irand(GAME_COUNT); while (g == lastGame); lastGame = g; }
  { static int sx = -1; if (in->touchDown) sx = in->tx; if (!in->touching) sx = -1;
    if (sx >= 0 && in->touching && abs(in->tx - sx) > 50) { int d = in->tx < sx ? 1 : -1; lastGame = (int)clampf(lastGame + d, 0, GAME_COUNT - 1); sx = in->tx; } }
  int cardAct = -1;
  if (ONE) {   /* one screen: click a side card to bring it over, click the middle one to play; arrows at the edges */
    for (int g = 0; g < GAME_COUNT; g++) { float x = VW / 2 + (g - carX) * 290, w = g == lastGame ? 240 : 150; if (fabsf(x - VW / 2) > 560) continue;
      if (hit(in, x - w / 2, 100, w, 250)) { if (g == lastGame) cardAct = 0; else lastGame = g; } }
    if (hit(in, 0, 150, 80, 150)) lastGame = lastGame > 0 ? lastGame - 1 : lastGame;
    if (hit(in, VW - 80, 150, 80, 150)) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame;
  } else {
  if (hit(in, 0, 0, 44, 30)) lastGame = lastGame > 0 ? lastGame - 1 : lastGame;
  if (hit(in, BOT_W - 44, 0, 44, 30)) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame; }
  if (lastGame != pg || menuBtn != pb) sfx(SFX_MOVE);
  int act = -1;
  if (in->down & (K_A | K_START)) act = menuBtn;
  if (in->down & K_Y) act = 1;
  if (ONE) { if (cardAct == 0) act = 0; for (int i = 0; i < 7; i++) if (hit(in, mbx(i), MB_Y, mbw(i), MB_H)) act = i; }
  else { if (hit(in, 14, 108, 292, 38)) act = 0;
  for (int i = 0; i < 6; i++) if (hit(in, 6 + (i % 3) * 104, 150 + (i / 3) * 32, 100, 29)) act = 1 + i; }
  if (in->down & K_SELECT) f->quit = true;
  if (act < 0) return;
  menuBtn = act;
  if (act == 0 && game_locked(lastGame)) { sfx(SFX_BACK); if (toastN < 12) snprintf(toastQ[toastN++], 48, "FINISH IT IN FLAPPY STORY FIRST"); return; }
  if (act == 0) open_modes();
  else if (act == 1) { unlockSel = 0; go(ST_UNLOCKS); sfx(SFX_SELECT); }
  else if (act == 2) { prizeSel = 0; prizeScroll = 0; go(ST_PRIZES); sfx(SFX_SELECT); }
  else if (act == 3) { go(ST_DAILY); sfx(SFX_SELECT); }
  else if (act == 4) { awardSel = 0; awardScroll = 0; go(ST_AWARDS); sfx(SFX_SELECT); }
  else if (act == 5) { statTab = lastGame + 1; go(ST_STATS); sfx(SFX_SELECT); }
  else { setPage = 0; setRow = 0; go(ST_SETTINGS); sfx(SFX_SELECT); }
}
static void menu_top(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK();
  backdrop(T * 12, 0);
  carX += (lastGame - carX) * minf(1, .016f * 12);
  for (int pass = 0; pass < 2; pass++) for (int g = 0; g < GAME_COUNT; g++) {
    float off = g - carX, x = VW / 2 + off * 290; if (fabsf(x - VW / 2) > 760) continue;
    float w8 = maxf(0, 1 - fabsf(off)); if ((w8 > .5f) != (pass == 1)) continue;
    float ks = ONE ? .8f : 1, w = lerpf(180, 300, w8) * ks, h = lerpf(220, 340, w8) * ks, y = (ONE ? 234 : 290) - (h - 220 * ks) * .1f;
    pen_depth(lerpf(Z_BACK, Z_PLAYER, w8), 0); fill_rrect(x - w / 2, y - h / 2, w, h, lerpf(30, 44, w8), mix(ink, pink, w8));
    Col cardC = mix(ink, pink, w8), fg = w8 > .5f ? on(cardC) : rd(bg, cardC);
    pen_depth(lerpf(Z_BACK, Z_PLAYER, w8) + .03f, 0); game_icon(g, x, y - h * .1f, lerpf(90, 170, w8), fg);
    text_c(SHORT[g], x, y + h * .36f, lerpf(3, 5, w8), fg, NULL);
    if (game_locked(g)) { pen_depth(lerpf(Z_BACK, Z_PLAYER, w8) + .06f, 0); float ls = lerpf(40, 70, w8); fill_rrect(x - ls / 2, y - h * .1f - ls * .1f, ls, ls * .8f, ls * .15f, fg); stroke_rrect(x - ls * .32f, y - h * .1f - ls * .6f, ls * .64f, ls * .8f, ls * .3f, ls * .12f, fg); }
  }
  float n = fmodf(T * 1.5f, 1) < .5f ? 0 : 6; pen_depth(Z_MID, 0);
  float ay = ONE ? 234 : 290, dy = ONE ? 378 : 520;
  if (lastGame > 0) shape(&MESH_TRI, 50 - n, ay, 50, (float)M_PI, ink, false, 0);
  if (lastGame < GAME_COUNT - 1) shape(&MESH_TRI, VW - 50 + n, ay, 50, 0, ink, false, 0);
  for (int i = 0; i < GAME_COUNT; i++) fill_rrect(VW / 2 - GAME_COUNT * 14 + i * 28 + 4, dy, 20, 20, 6, i == lastGame ? pink : tint(.35f));
  { char tb[24]; snprintf(tb, sizeof tb, "%d TICKETS", STAT[STT_TICKETS]); top_bar("PHILLY ARCADE", NULL); pen_depth(Z_POP + .02f, 0); text_at(tb, VW - 100 - text_width(tb) * 3, 24, 3, cBG()); } pen_depth(Z_POP + .02f, 0); smiley(VW - 50, 35, 48, rgb(C_YEL), rgb(C_INK), rgb(C_PINK));
}
static void menu_bottom(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(); char b[40]; int g = lastGame;
  bot_head("", NULL); text_c(GAMES[g]->title, BOT_W / 2, 15, 2, bg, NULL);
  if (g > 0) shape(&MESH_TRI, 16, 15, 14, (float)M_PI, bg, false, 0); if (g < GAME_COUNT - 1) shape(&MESH_TRI, BOT_W - 16, 15, 14, 0, bg, false, 0);
  if (game_locked(g)) { static const char *P[5] = {"THE SHOOTER", "THE RHYTHM GAME", "THE RPG", "THE DATING SIM", "THE TEXT ADVENTURE"};
    text_at("LOCKED. FINISH", 14, 40, 2, ink); snprintf(b, sizeof b, "%s IN FLAPPY STORY.", P[g - G_SHOOT]); text_at(b, 14, 58, minf(2, 292.f / text_width(b)), ink); }
  else { text_at(DESC[g][0], 14, 40, 2, ink); text_at(DESC[g][1], 14, 58, 2, ink); }
  int left = unlocks_left(g); if (left) snprintf(b, sizeof b, "%d UNLOCK%s LEFT", left, left > 1 ? "S" : ""); else snprintf(b, sizeof b, "BEST %d", best_any(g));
  fill_rrect(14, 80, 142, 24, 12, ink); text_c(b, 85, 92, 1, bg, NULL);
  snprintf(b, sizeof b, "PLAYED %d", PLAYED[g]); fill_rrect(164, 80, 142, 24, 12, ink); text_c(b, 235, 92, 1, bg, NULL);
  bool ps = menuBtn == 0; fill_rrect(14, 108, 292, 38, 14, ps ? pink : bg); if (!ps) stroke_rrect(15, 109, 290, 36, 14, 3, ink);
  { Col pc = ps ? on(pink) : ink; shape(&MESH_TRI, 112, 127, 22, 0, pc, false, 0); text_at("PLAY", 136, 118, 3, pc); }
  for (int i = 0; i < 6; i++) { float x = 6 + (i % 3) * 104, y = 150 + (i / 3) * 32; bool s = menuBtn == 1 + i;
    if (s) fill_rrect(x, y, 100, 29, 9, pink); else stroke_rrect(x + 1, y + 1, 98, 27, 9, 2, ink);
    text_c(MENU_BTN[i], x + 50, y + 14.5f, minf(1.4f, 88.f / text_width(MENU_BTN[i])), s ? on(pink) : ink, NULL); }
  footer("SELECT", NULL); text_at("L/R: GAME   X: RANDOM   Y: CUSTOMIZE", 10, 225, 1, bg);
}

/* ---------------- tickets: every run pays out, the prize counter spends them ---------------- */
static int runTickets = 0; static bool runDaily = false;
static int tickets_for(int g, int score) {
  static const int DIV[GAME_COUNT] = {4, 4, 15, 3, 2, 400, 800, 80, 1, 15, 15, 120, 200, 200};
  if (score <= 0) return 1; int t = 1 + score / DIV[g]; return t > 60 ? 60 : t;
}
/* ---------------- daily challenge: one game, one mode, one target, the same for everyone on that day ---------------- */
typedef struct { int game, mode, target; } Daily;
static Daily daily_today(void) {
  uint32_t h = (uint32_t)plat_day() * 2654435761u + 977; Daily c; c.game = (h >> 7) % 9;
  h = h * 1103515245u + 12345; int nm = c.game == G_FLAPPY ? 3 : mode_count(c.game); c.mode = (h >> 9) % nm;
  static const int T[9][3] = {{15, 15, 10}, {20, 25, 15}, {40, 80, 150}, {15, 15, 12}, {8, 8, 20}, {2000, 3000, 1500}, {1500, 2000, 3000}, {500, 400, 500}, {7, 6, 6}};
  h = h * 1103515245u + 12345; float k = .8f + ((h >> 10) % 100) / 100.f * .6f; c.target = (int)(T[c.game][c.mode] * k); if (c.target < 2) c.target = 2;
  return c;
}
static bool daily_done(void) { return STAT[STT_DAILY_DAY] == plat_day(); }
static int daily_reward(int streak) { return 50 + 10 * (streak > 10 ? 10 : streak); }
static void daily_check(int g, int m, int score) {
  Daily c = daily_today(); if (daily_done() || g != c.game || m != c.mode || score < c.target) return;
  int d = plat_day(); STAT[STT_DAILY_STREAK] = STAT[STT_DAILY_DAY] == d - 1 ? STAT[STT_DAILY_STREAK] + 1 : 1; STAT[STT_DAILY_DAY] = d;
  if (STAT[STT_DAILY_STREAK] > STAT[STT_DAILY_BEST]) STAT[STT_DAILY_BEST] = STAT[STT_DAILY_STREAK];
  STAT[STT_TICKETS] += daily_reward(STAT[STT_DAILY_STREAK]); runDaily = true; settings_save();
}
static void daily_update(const Input *in) {
  Daily c = daily_today();
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); return; }
  if ((in->down & K_A) || footer_hit(in) == 2 || hit(in, 14, 150, 292, 54)) { lastGame = gameId = c.game; modeSel = c.mode; lastMode[c.game] = c.mode; mode_set(c.game, c.mode); GAMES[c.game]->start(); sfx(SFX_SELECT); go_wipe(ST_GAME); }
}
static void daily_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); Daily c = daily_today(); char b[64]; bool done = daily_done();
  backdrop(T * 12, 0); top_bar("DAILY CHALLENGE", NULL);
  pen_depth(Z_MID, 0); fill_rrect(70, 110, 860, 380, 44, ink);
  pen_depth(Z_MID + .06f, 0); fill_rrect(110, 150, 220, 220, 36, pk); game_icon(c.game, 220, 260, 150, on(pk));
  text_at(GAMES[c.game]->title, 370, 160, minf(5, 520.f / text_width(GAMES[c.game]->title)), bg);
  snprintf(b, sizeof b, "MODE: %s", MODES[c.game][c.mode].name); text_at(b, 370, 220, 3, rd(pk, ink));
  snprintf(b, sizeof b, "SCORE %d", c.target); text_at(b, 370, 270, 6, bg);
  int streak = STAT[STT_DAILY_DAY] >= plat_day() - 1 ? STAT[STT_DAILY_STREAK] : 0;
  snprintf(b, sizeof b, done ? "DONE FOR TODAY. COME BACK TOMORROW." : "REWARD: %d TICKETS", daily_reward(streak + 1)); text_at(b, 370, 340, minf(3, 520.f / text_width(b)), bg);
  snprintf(b, sizeof b, "STREAK: %d DAY%s   BEST: %d", streak, streak == 1 ? "" : "S", STAT[STT_DAILY_BEST]); text_c(b, VW / 2, 430, 3, bg, NULL);
  for (int i = 0; i < 7; i++) { pen_depth(Z_MID + .06f, 0); shape(&MESH_STAR, VW / 2 - 180 + i * 60, 540, 44, 0, i < (streak > 7 ? 7 : streak) ? pk : tint(.3f), false, 0); }
}
static void daily_bottom(void) {
  Col ink = cINK(), pk = cPINK(); Daily c = daily_today(); char b[48]; bool done = daily_done();
  bot_head("DAILY", NULL);
  snprintf(b, sizeof b, "%s, %s MODE", SHORT[c.game], MODES[c.game][c.mode].name); text_c(b, BOT_W / 2, 60, minf(2, 300.f / text_width(b)), ink, NULL);
  snprintf(b, sizeof b, "SCORE %d OR MORE IN ONE RUN", c.target); text_c(b, BOT_W / 2, 90, minf(2, 300.f / text_width(b)), ink, NULL);
  snprintf(b, sizeof b, "YOU HAVE %d TICKETS", STAT[STT_TICKETS]); text_c(b, BOT_W / 2, 122, 1, ink, NULL);
  fill_rrect(14, 150, 292, 54, 18, done ? tint(.25f) : pk); text_c(done ? "DONE. PLAY ANYWAY" : "GO", BOT_W / 2, 177, done ? 2 : 4, done ? ink : on(pk), NULL);
  footer("GO", "BACK");
}

/* ---------------- the prize counter ---------------- */
static int prize_list(int *out) { int n = 0; for (int i = 0; i < UNLOCK_COUNT; i++) if (!unlock_has(i)) out[n++] = i; return n; }
static const char *KINDN[UK_KINDS] = {"COLOR", "BACKGROUND", "SHAPE", "BURSTS", "WIPE"};
static void prizes_update(const Input *in) {
  int L[64], n = prize_list(L); if (buyT > 0) buyT -= .016f;
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); return; }
  if (!n) return;
  if (prizeSel >= n) prizeSel = n - 1;
  int p = prizeSel;
  if (in->down & K_DOWN) prizeSel = (prizeSel + 1) % n; if (in->down & K_UP) prizeSel = (prizeSel + n - 1) % n;
  for (int v = 0; v < 5; v++) if (prizeScroll + v < n && hit(in, 6, 36 + v * 35, 308, 33)) { if (prizeSel == prizeScroll + v) buyT = buyT > 0 ? buyT : 0; prizeSel = prizeScroll + v; }
  if (p != prizeSel) { sfx(SFX_MOVE); buyT = 0; }
  if (prizeSel < prizeScroll) prizeScroll = prizeSel; if (prizeSel >= prizeScroll + 5) prizeScroll = prizeSel - 4;
  if ((in->down & K_A) || footer_hit(in) == 2) {
    int i = L[prizeSel];
    if (STAT[STT_TICKETS] < unlock_price(i)) { sfx(SFX_BACK); if (toastN < 12) snprintf(toastQ[toastN++], 48, "NOT ENOUGH TICKETS"); }
    else if (buyT <= 0) { buyT = 2.5f; sfx(SFX_CLICK); }
    else if (unlock_buy(i)) { buyT = 0; sfx(SFX_CLEAR); char b[48]; snprintf(b, sizeof b, "GOT IT: %s %s", unlock_name(i), KINDN[UNLOCKS[i].kind]); if (toastN < 12) snprintf(toastQ[toastN++], 48, "%s", b); }
  }
}
static void prizes_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[64]; int L[64], n = prize_list(L);
  backdrop(T * 12, 0); snprintf(b, sizeof b, "%d", STAT[STT_TICKETS]); top_bar("PRIZE COUNTER", b);
  if (!n) { pen_depth(Z_MID, 0); text_c("YOU OWN EVERYTHING.", VW / 2, 280, 6, ink, NULL); text_c("THE PRIZE COUNTER SALUTES YOU.", VW / 2, 360, 3, ink, NULL); return; }
  int i = L[prizeSel < n ? prizeSel : 0]; const Unlock *u = &UNLOCKS[i];
  pen_depth(Z_MID, 0); fill_rrect(150, 110, 700, 330, 44, ink);
  pen_depth(Z_MID + .06f, 0);
  if (u->kind == UK_COLOR) { const Theme *t = &THEMES[u->value]; fill_rrect(194, 154, 232, 232, 34, bg); pen_depth(Z_MID + .08f, 0); fill_rrect(200, 160, 220, 220, 30, rgb(t->bg)); shape(&MESH_STAR, 310, 270, 120, T * .5f, rgb(t->ink), false, 0); fill_circle(390, 190, 18, rgb(t->pink)); }
  else if (u->kind == UK_SHAPE) { fill_rrect(200, 160, 220, 220, 30, bg); player_shape(u->value, 310, 270, 130, T * .8f, ink); }
  else { fill_rrect(200, 160, 220, 220, 30, pk); shape(u->kind == UK_BG ? &MESH_X : u->kind == UK_TRAIL ? &MESH_STAR : &MESH_TRI, 310, 270, 110, T, on(pk), false, 0); }
  text_at(unlock_name(i), 460, 170, minf(5, 360.f / text_width(unlock_name(i))), bg);
  text_at(KINDN[u->kind], 460, 225, 3, rd(pk, ink));
  snprintf(b, sizeof b, "%d TICKETS", unlock_price(i)); text_at(b, 460, 290, 5, STAT[STT_TICKETS] >= unlock_price(i) ? bg : tint(.5f));
  if (u->game == -4) text_at("ONLY SOLD HERE", 460, 355, 3, rd(pk, ink));
  if (buyT > 0) pill("PRESS A AGAIN TO BUY", 500, 4, pk, ink);
}
static void prizes_bottom(void) {
  Col ink = cINK(), pk = cPINK(); char b[32]; int L[64], n = prize_list(L);
  snprintf(b, sizeof b, "%d TICKETS", STAT[STT_TICKETS]); bot_head("PRIZES", b);
  for (int v = 0; v < 5 && prizeScroll + v < n; v++) { int k = prizeScroll + v, i = L[k]; float y = 36 + v * 35; bool sel = k == prizeSel; bool can = STAT[STT_TICKETS] >= unlock_price(i);
    if (sel) fill_rrect(6, y, 308, 33, 9, pk); Col tc = sel ? on(pk) : ink;
    text_at(unlock_name(i), 14, y + 5, 2, tc); text_at(KINDN[UNLOCKS[i].kind], 14, y + 22, 1, tc);
    snprintf(b, sizeof b, "%d", unlock_price(i)); text_at(b, 300 - text_width(b) * 2, y + 10, 2, can ? tc : tint(.5f)); }
  if (!n) text_c("NOTHING LEFT TO BUY", BOT_W / 2, 120, 2, ink, NULL);
  footer(n ? "BUY" : "", "BACK");
}

/* ---------------- modes ---------------- */
/* one-screen mode picker: a card over the live preview */
#define MC_X 250
#define MC_W 500
static float mrow_y(int i, int nm) { return 160 + i * (nm > 3 ? 70 : 82); }
static float mrow_h(int nm) { return nm > 3 ? 60 : 70; }
static void modes_update(const Input *in) {
  int pm = modeSel;
  int nm = mode_count(lastGame); float rs = nm > 3 ? 42 : 50, rh = nm > 3 ? 38 : 44;
  if (in->down & K_DOWN) modeSel = (modeSel + 1) % nm;
  if (in->down & K_UP) modeSel = (modeSel + nm - 1) % nm;
  bool play = in->down & (K_A | K_START);
  if (ONE) { for (int i = 0; i < nm; i++) if (hit(in, MC_X + 20, mrow_y(i, nm), MC_W - 40, mrow_h(nm))) { if (modeSel == i) play = true; modeSel = i; }
    if (hit(in, MC_X + 190, 482, MC_W - 210, 64)) play = true; }
  else { for (int i = 0; i < nm; i++) if (hit(in, 10, 38 + i * rs, 300, rh)) { if (modeSel == i) play = true; modeSel = i; }
  if (footer_hit(in) == 2) play = true; }
  if (modeSel != pm) { sfx(SFX_MOVE); mode_set(lastGame, modeSel); GAMES[lastGame]->start(); }
  if ((in->down & K_B) || (ONE ? hit(in, MC_X + 20, 482, 150, 64) : footer_hit(in) == 1)) { mode_set(lastGame, lastMode[lastGame]); go(ST_MENU); menuBtn = 0; sfx(SFX_BACK); return; }
  if (play) { sfx(SFX_SELECT); go_wipe(ST_GAME); }
}
static void modes_top(void) { GAMES[lastGame]->draw_top(); top_bar(GAMES[lastGame]->title, NULL);
  if (ONE) return;
  Col ink = cINK(), bg = cBG(); pen_depth(Z_WIPE - .04f, 0); fill_rect(-200, VH - 110, VW + 400, 400, ink); text_c("PICK A MODE", VW / 2, VH - 55, 5, bg, NULL); }
static void modes_bottom(void) {
  char b[24], h[16]; snprintf(h, sizeof h, "BEST %d", BESTM[lastGame][modeSel]);
  bot_head(SHORT[lastGame], h);
  int nm = mode_count(lastGame); float rs = nm > 3 ? 42 : 50, rh = nm > 3 ? 38 : 44;
  for (int i = 0; i < nm; i++) { int v = BESTM[lastGame][i]; bool story = lastGame == G_FLAPPY && i == 3;
    if (story) snprintf(b, sizeof b, "%s", story_status()); else if (v) snprintf(b, sizeof b, "%d", v); else snprintf(b, sizeof b, "--");
    row(38 + i * rs, rh, MODES[lastGame][i].name, b, i == modeSel); }
  const char *d = MODES[lastGame][modeSel].desc;
  text_c(d, BOT_W / 2, nm > 3 ? 208 : 200, minf(1, 300.f / text_width(d)), cINK(), NULL);
  footer("PLAY", "BACK");
}

/* ---------------- pause ---------------- */
static const float PZ_Y[3] = {206, 310, 390}, PZ_H[3] = {90, 66, 66};
static void pause_update(const Input *in) {
  int act = -1;
  if (in->down & K_DOWN) { pauseSel = (pauseSel + 1) % 3; sfx(SFX_MOVE); }
  if (in->down & K_UP) { pauseSel = (pauseSel + 2) % 3; sfx(SFX_MOVE); }
  if (in->down & K_A) act = pauseSel;
  if ((in->down & (K_B | K_START)) || (!ONE && footer_hit(in) == 1)) act = 0;
  if (ONE) { for (int i = 0; i < 3; i++) if (hit(in, 350, PZ_Y[i], 300, PZ_H[i])) act = i; }
  else { if (hit(in, 10, 40, 300, 70)) act = 0; if (hit(in, 10, 120, 300, 42)) act = 1; if (hit(in, 10, 168, 300, 42)) act = 2; }
  if (STORY_NOQUIT && act > 0) act = 0;
  if (act == 0) { go(ST_GAME); sfx(SFX_CLICK); }
  else if (act == 1) { begin_game(); go(ST_GAME); sfx(SFX_SELECT); }
  else if (act == 2) { go_wipe(ST_MENU); sfx(SFX_BACK); }
}
static void pause_bottom(void) {
  Col ink = cINK(), pk = cPINK(); char b[16]; snprintf(b, sizeof b, "%d", GAMES[gameId]->score());
  bot_head(SHORT[gameId], b);
  bool s0 = pauseSel == 0; fill_rrect(10, 40, 300, 70, 18, s0 ? pk : cBG()); if (!s0) stroke_rrect(11, 41, 298, 68, 18, 3, ink);
  { Col rc = s0 ? on(pk) : ink; shape(&MESH_TRI, 60, 75, 30, 0, rc, false, 0); text_at("RESUME", 92, 64, 3, rc); }
  row(120, 42, STORY_NOQUIT ? "RESUME" : "RESTART", NULL, pauseSel == 1); row(168, 42, STORY_NOQUIT ? "RESUME" : "QUIT TO MENU", NULL, pauseSel == 2);
  footer("SELECT", "RESUME");
}

/* ---------------- results ---------------- */
static void results_update(const Input *in) {
  if (stateT < .5f) return;
  bool again = ONE ? hit(in, 250, 500, 330, 72) : (footer_hit(in) == 2 || hit(in, 10, 146, 196, 60));
  bool menu = ONE ? hit(in, 600, 500, 150, 72) : (footer_hit(in) == 1 || hit(in, 215, 146, 95, 60));
  if ((in->down & (K_A | K_START)) || again) { begin_game(); go(ST_GAME); sfx(SFX_SELECT); }
  else if ((in->down & K_B) || menu) { go_wipe(ST_MENU); sfx(SFX_BACK); }
}
static void results_top(void) {
  Col ink = cINK(), pk = cPINK(); char b[48]; int sc = GAMES[gameId]->score();
  backdrop(T * 12, 0);
  for (int i = 0; i < 14; i++) { float a = i * .45f + T * .15f, r = 260 + (i % 3) * 50, yy = 300 + sinf(a) * r * .8f;
    if (fabsf(yy - 505) < 45 || fabsf(yy - 420) < 40 || yy < 80) continue;
    pen_depth(Z_BACK, 0); shape(i % 2 ? &MESH_STAR : &MESH_X, VW / 2 + cosf(a) * r * 1.4f, yy, 30 + (i % 3) * 10, a, i % 3 == 0 ? pk : i % 3 == 1 ? cBLUE() : ink, false, 0); }
  snprintf(b, sizeof b, "%s  %s", SHORT[gameId], MODES[gameId][MODE].name); top_bar(b, NULL);
  float k = minf(1, stateT / .25f); snprintf(b, sizeof b, "%d", sc);
  pen_depth(Z_PLAYER, 0); text_c(b, VW / 2, ONE ? 240 : 270, minf(ONE ? 18 : 22, 900.f / text_width(b)) * (.6f + .4f * k), ink, NULL);
  if (newBest) { if (fmodf(T, 1) < .8f) pill("NEW BEST!", 420, 6, pk, ink); }
  else { snprintf(b, sizeof b, "BEST %d", BESTM[gameId][MODE]); pen_depth(Z_MID, 0); text_c(b, VW / 2, 420, 5, ink, NULL); }
}
static void results_bottom(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[64];
  bot_head(newBest ? "NEW BEST" : "NICE RUN", NULL);
  if (runNewN) { text_at("UNLOCKED", 16, 38, 1, ink); fill_rrect(10, 50, 300, 46, 14, ink); shape(&MESH_STAR, 36, 73, 24, T, pk, false, 0);
    text_at(runNew[0], 56, 66, minf(2, 210.f / text_width(runNew[0])), bg); text_at("NEW", 268, 66, 2, rd(pk, ink));
    if (runNewN > 1) { snprintf(b, sizeof b, "+ %d MORE", runNewN - 1); text_at(b, 16, 104, 1, ink); } }
  else { text_c("NO NEW UNLOCKS THIS TIME", BOT_W / 2, 64, 1, tint(.6f), NULL); }
  { float ty = runNewN ? 104 : 82; snprintf(b, sizeof b, "+%d TICKET%s%s", runTickets, runTickets == 1 ? "" : "S", runDaily ? "  +  DAILY DONE!" : ""); float w = text_width(b) * 1.5f + 24;
    fill_rrect(BOT_W / 2 - w / 2, ty - 11, w, 22, 11, cPINK()); text_c(b, BOT_W / 2, ty, 1.5f, on(cPINK()), NULL); }
  int u = unlock_next(gameId);
  if (u >= 0) { int need = UNLOCKS[u].need, have = best_any(gameId); snprintf(b, sizeof b, "NEXT: %s  (SCORE %d)", unlock_name(u), need);
    text_at(b, 16, 116, 1, ink); fill_rrect(10, 128, 300, 12, 6, tint(.25f)); fill_rrect(10, 128, maxf(12, 300.f * minf(1, (float)have / need)), 12, 6, ink); }
  fill_rrect(10, 146, 196, 60, 18, pk); text_c("PLAY AGAIN", 108, 176, 2, on(pk), NULL); stroke_rrect(215, 147, 94, 58, 18, 2, ink); text_c("MENU", 262, 176, 2, ink, NULL);
  footer("AGAIN", "MENU");
}

/* ================= browser: one-screen overlays (drawn in game units over the top scene) ================= */
static bool one_state(void) {
#ifdef WEB_ONE
  switch (state) { case ST_TITLE: case ST_MENU: case ST_MODES: case ST_PAUSE: case ST_RESULTS: return true;
    case ST_GAME: return GAMES[gameId]->hud && GAMES[gameId]->hud(false); default: return false; }
#else
  return false;
#endif
}
/* a big button: pink when selected; outlined otherwise (in the background color when it sits on a dark card) */
static void btn1(float x, float y, float w, float h, const char *t, bool sel, float u, bool dark) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(), lc = dark ? bg : ink;
  if (sel) fill_rrect(x, y, w, h, h * .3f, pk);
  else { if (!dark) fill_rrect(x, y, w, h, h * .3f, bg); stroke_rrect(x + 1.5f, y + 1.5f, w - 3, h - 3, h * .3f, 3, lc); }
  text_c(t, x + w / 2, y + h / 2, minf(u, (w - 20) / (float)text_width(t)), sel ? on(pk) : lc, NULL);
}
static void menu_one(void) {
  Col ink = cINK(); char b[120]; int g = lastGame;
  if (game_locked(g)) { static const char *P[5] = {"THE SHOOTER", "THE RHYTHM GAME", "THE RPG", "THE DATING SIM", "THE TEXT ADVENTURE"};
    snprintf(b, sizeof b, "LOCKED. FINISH %s IN FLAPPY STORY.", P[g - G_SHOOT]); }
  else snprintf(b, sizeof b, "%s %s", DESC[g][0], DESC[g][1]);
  text_c(b, VW / 2, 422, minf(3, 940.f / text_width(b)), ink, NULL);
  int left = unlocks_left(g);
  if (left) snprintf(b, sizeof b, "BEST %d      PLAYED %d      %d UNLOCK%s LEFT", best_any(g), PLAYED[g], left, left > 1 ? "S" : "");
  else snprintf(b, sizeof b, "BEST %d      PLAYED %d      ALL UNLOCKED", best_any(g), PLAYED[g]);
  text_c(b, VW / 2, 459, 2, ink, NULL);
  for (int i = 0; i < 7; i++) btn1(mbx(i), MB_Y, mbw(i), MB_H, i ? MENU_BTN[i - 1] : "PLAY", menuBtn == i, i ? 2 : 4, false);
}
static void modes_one(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[32]; int nm = mode_count(lastGame);
  fill_rrect(MC_X - 6, 90, MC_W + 12, 486, 40, bg); fill_rrect(MC_X, 96, MC_W, 474, 36, ink);
  text_c("PICK A MODE", VW / 2, 128, 3, bg, NULL);
  for (int i = 0; i < nm; i++) { float y = mrow_y(i, nm), h = mrow_h(nm); bool sel = i == modeSel; int v = BESTM[lastGame][i];
    if (sel) fill_rrect(MC_X + 20, y, MC_W - 40, h, 20, pk); else stroke_rrect(MC_X + 21.5f, y + 1.5f, MC_W - 43, h - 3, 20, 3, bg);
    Col tc = sel ? on(pk) : bg;
    if (lastGame == G_FLAPPY && i == 3) snprintf(b, sizeof b, "%s", story_status()); else if (v) snprintf(b, sizeof b, "BEST %d", v); else snprintf(b, sizeof b, "--");
    text_at(MODES[lastGame][i].name, MC_X + 42, y + h / 2 - 10.5f, 3, tc);
    float vu = minf(2, 170.f / text_width(b)); text_at(b, MC_X + MC_W - 42 - text_width(b) * vu, y + h / 2 - 3.5f * vu, vu, tc); }
  const char *d = MODES[lastGame][modeSel].desc; text_c(d, VW / 2, 450, minf(2, 450.f / text_width(d)), bg, NULL);
  btn1(MC_X + 20, 482, 150, 64, "BACK", false, 3, true); btn1(MC_X + 190, 482, MC_W - 210, 64, "PLAY", true, 4, true);
}
static void pause_one(void) {
  Col ink = cINK(), bg = cBG();
  fill_rrect(324, 124, 352, 352, 40, bg); fill_rrect(330, 130, 340, 340, 36, ink);
  text_c("PAUSED", VW / 2, 168, 3, bg, NULL);
  const char *L[3] = {"RESUME", STORY_NOQUIT ? "RESUME" : "RESTART", STORY_NOQUIT ? "RESUME" : "QUIT TO MENU"};
  for (int i = 0; i < 3; i++) btn1(350, PZ_Y[i], 300, PZ_H[i], L[i], pauseSel == i, i ? 3 : 4, true);
}
static void results_one(void) {
  Col ink = cINK(), pk = cPINK(); char b[80];
  snprintf(b, sizeof b, "+%d TICKET%s%s", runTickets, runTickets == 1 ? "" : "S", runDaily ? "   DAILY DONE!" : "");
  float w = text_width(b) * 2.5f + 44; fill_rrect(VW / 2 - w / 2, 349, w, 38, 19, pk); text_c(b, VW / 2, 368, 2.5f, on(pk), NULL);
  int u = unlock_next(gameId);
  if (runNewN) { snprintf(b, sizeof b, "UNLOCKED: %s%s", runNew[0], runNewN > 1 ? "  + MORE" : ""); text_c(b, VW / 2, 466, minf(2.5f, 900.f / text_width(b)), ink, NULL); }
  else if (u >= 0) { int need = UNLOCKS[u].need, have = best_any(gameId); snprintf(b, sizeof b, "NEXT: %s  (SCORE %d)", unlock_name(u), need);
    text_c(b, VW / 2, 458, 2, ink, NULL); fill_rrect(300, 472, 400, 12, 6, tint(.25f)); fill_rrect(300, 472, maxf(12, 400.f * minf(1, (float)have / need)), 12, 6, ink); }
  btn1(250, 500, 330, 72, "PLAY AGAIN", true, 4, false); btn1(600, 500, 150, 72, "MENU", false, 3, false);
}

/* ---------------- settings ---------------- */
/* two pages: the main list, and TILT (opened from the main list). A row is a setting, or an action. */
enum { SA_TILT = -2, SA_CREDITS = -3, SA_ERASE = -4 };
#ifdef __EMSCRIPTEN__   /* the browser build has no tilt, so no tilt page */
static const int PAGE_MAIN[] = {S_MUSIC, S_SOUND, S_SWAP, S_SHAKE, S_REDUCE, SA_CREDITS, SA_ERASE};
#else
static const int PAGE_MAIN[] = {S_MUSIC, S_SOUND, SA_TILT, S_SWAP, S_SHAKE, S_REDUCE, SA_CREDITS, SA_ERASE};
#endif
static const int PAGE_TILT[] = {S_TILT, S_TILTSTR, S_TILTSM, S_TILTINVX, S_TILTINVY, S_CSTICK};
static int mainRow = 0; static float eraseT = 0; static int creditSel = 0;
static const int *page_rows(int *n) { if (setPage) { *n = 6; return PAGE_TILT; } *n = (int)(sizeof PAGE_MAIN / sizeof PAGE_MAIN[0]); return PAGE_MAIN; }
static const char *row_label(int r) { return r == SA_TILT ? "TILT" : r == SA_CREDITS ? "CREDITS" : r == SA_ERASE ? "ERASE ALL DATA" : SETDEF[r].label; }
static bool is_slider(int s) { return s >= 0 && (SETDEF[s].count == 11 || SETDEF[s].count == 10); }
static void change(int s, int dir) {
  int c = SETDEF[s].count; SET[s] = c == 2 ? !SET[s] : clampf(SET[s] + dir, 0, c - 1); settings_apply(); dirty = true;
  if (s == S_MUSIC) { music(false); music(SET[S_MUSIC] > 0); }
  sfx(SFX_MOVE);
}
static void settings_update(const Input *in) {
  int n; const int *rows = page_rows(&n); int pr = setRow;
  if (eraseT > 0) eraseT -= .016f;
  if (in->down & K_DOWN) setRow = (setRow + 1) % n;
  if (in->down & K_UP) setRow = (setRow + n - 1) % n;
  if (setRow != pr) { sfx(SFX_MOVE); eraseT = 0; }
  int s = rows[setRow]; bool act = in->down & K_A;
  if (s >= 0 && (in->down & K_RIGHT)) change(s, 1);
  if (s >= 0 && (in->down & K_LEFT)) change(s, -1);
  float rh = setPage ? 28 : 22;
  for (int r = 0; r < n; r++) if (hit(in, 8, 34 + r * rh, 304, rh - 1)) {
    if (is_slider(rows[r])) { setRow = r; SET[rows[r]] = (int)clampf((in->tx - 200) / 100.f * SETDEF[rows[r]].count, 0, SETDEF[rows[r]].count - 1); change(rows[r], 0); return; }
    if (setRow == r || rows[r] >= 0) act = true; setRow = r; s = rows[r]; }
  if (footer_hit(in) == 2) act = true;
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) {
    if (setPage) { setPage = 0; setRow = mainRow; sfx(SFX_BACK); return; }
    settings_save(); go(ST_MENU); sfx(SFX_BACK); return; }
  if (!act) return;
  if (s >= 0) { int c = SETDEF[s].count; if (c == 2) change(s, 1); else change(s, SET[s] == c - 1 ? -(c - 1) : 1); }
  else if (s == SA_TILT) { mainRow = setRow; setPage = 1; setRow = 0; sfx(SFX_SELECT); }
  else if (s == SA_CREDITS) { creditSel = 0; go(ST_CREDITS); sfx(SFX_SELECT); }
  else { if (eraseT <= 0) { eraseT = 3; sfx(SFX_CLICK); } else { erase_all(); eraseT = 0; sfx(SFX_CLEAR); } }
}
static void settings_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); int n; const int *rows = page_rows(&n); int s = rows[setRow];
  backdrop(T * 12, 0); top_bar(setPage ? "SETTINGS  /  TILT" : "SETTINGS", NULL);
  pen_depth(Z_MID, 0); fill_rrect(150, 130, 700, 340, 44, ink);
  pen_depth(Z_MID + .06f, 0);
  const char *label = row_label(s);
  text_c(label, VW / 2, 200, minf(7, 600.f / text_width(label)), bg, NULL);
  if (is_slider(s)) { int c = SETDEF[s].count, lit = c == 11 ? SET[s] : SET[s] + 1; for (int i = 0; i < 10; i++) fill_rrect(258 + i * 50, 270, 40, 80, 10, i < lit ? pk : tint(.6f)); }
  else if (s >= 0 && SETDEF[s].count == 2) { bool on = SET[s]; fill_rrect(420, 270, 160, 80, 40, on ? pk : tint(.6f)); fill_circle(on ? 540 : 460, 310, 30, bg); text_c(on ? "ON" : "OFF", VW / 2, 385, 4, bg, NULL); }
  else if (s >= 0) { const char *v = SETDEF[s].opts[SET[s]]; float w = text_width(v) * 6 + 80; fill_rrect(VW / 2 - w / 2, 270, w, 80, 40, pk); text_c(v, VW / 2, 310, 6, on(pk), NULL); }
  else if (s == SA_TILT) { text_c("HOLD ZR AND TILT TO LOOK AROUND", VW / 2, 300, 3, bg, NULL); shape(&MESH_TRI, VW / 2, 360, 50, T, pk, false, 0); }
  else if (s == SA_CREDITS) { text_c("THE GAMES THAT INSPIRED THESE", VW / 2, 300, 3, bg, NULL); shape(&MESH_STAR, VW / 2, 360, 50, T, pk, false, 0); }
  else { Col red = rgb(C_RED); if (eraseT > 0) text_c("PRESS A AGAIN TO ERASE", VW / 2, 300, 4, rgb(C_YEL), &red); else text_c("SCORES, UNLOCKS, AWARDS, STATS", VW / 2, 300, 3, bg, NULL); }
  const char *help = s >= 0 ? SETDEF[s].help : s == SA_TILT ? "A: OPEN" : s == SA_CREDITS ? "A: OPEN" : "THIS CAN'T BE UNDONE";
  text_c(help, VW / 2, 430, minf(3, 640.f / text_width(help)), bg, NULL);
}
static void settings_bottom(void) {
  Col ink = cINK(), pk = cPINK(); int n; const int *rows = page_rows(&n); float rh = setPage ? 28 : 22;
  bot_head(setPage ? "TILT" : "SETTINGS", NULL);
  for (int r = 0; r < n; r++) { float y = 34 + r * rh; bool sel = r == setRow; int s = rows[r];
    if (sel) fill_rrect(6, y, 308, rh - 1, 8, pk); text_at(row_label(s), 16, y + rh / 2 - 7, 2, s == SA_ERASE && !sel ? rd(rgb(C_RED), cBG()) : sel ? on(pk) : ink);
    if (is_slider(s)) { int c = SETDEF[s].count, lit = c == 11 ? SET[s] : SET[s] + 1; for (int k = 0; k < 10; k++) fill_rect(210 + k * 9, y + rh / 2 - 6, 6, 13, k < lit ? ink : tint(.3f)); }
    else if (s >= 0 && SETDEF[s].count == 2) { bool on = SET[s]; fill_rrect(258, y + rh / 2 - 8, 40, 17, 8, on ? ink : tint(.3f)); fill_circle(on ? 289 : 267, y + rh / 2, 6, on ? pk : cBG()); }
    else if (s >= 0) { const char *v = SETDEF[s].opts[SET[s]]; text_at(v, 300 - text_width(v) * 2, y + rh / 2 - 7, 2, ink); }
    else shape(&MESH_TRI, 296, y + rh / 2, 12, 0, ink, false, 0); }
  footer(rows[setRow] >= 0 ? "CHANGE" : "OPEN", "BACK");
}

/* ---------------- credits ---------------- */
typedef struct { const char *ours, *orig, *by, *year; } Credit;
static const Credit CREDITS[GAME_COUNT] = {
  {"FLAPPY PHILLY", "FLAPPY BIRD", "DONG NGUYEN (.GEARS)", "2013"},
  {"PHILLY STACK", "STACK", "KETCHAPP", "2016"},
  {"PHILLY SWEEPER", "MINESWEEPER", "ROBERT DONNER AND CURT JOHNSON (MICROSOFT)", "1990"},
  {"PHILLY SNAKE", "BLOCKADE / SNAKE", "GREMLIN INDUSTRIES / TANELI ARMANTO (NOKIA)", "1976 / 1997"},
  {"PHILLY PONG", "PONG", "ALLAN ALCORN (ATARI)", "1972"},
  {"PHILLY ASTEROIDS", "ASTEROIDS", "LYLE RAINS AND ED LOGG (ATARI)", "1979"},
  {"PHILLY BLOCKS", "TETRIS", "ALEXEY PAJITNOV", "1984"},
  {"PHILLY RUNNER", "THE CHROME DINO GAME", "SEBASTIEN GABRIEL, ALAN BETTES AND EDWARD JUNG (GOOGLE)", "2014"},
  {"PHILLY SIMON", "SIMON", "RALPH BAER AND HOWARD MORRISON (MILTON BRADLEY)", "1978"},
  {"PHILLY SHOOTER", "GRADIUS AND R-TYPE", "KONAMI AND IREM, AND EVERY SIDE-SCROLLING SHOOTER", "1985 / 1987"},
  {"PHILLY RHYTHM", "PARAPPA THE RAPPER", "MASAYA MATSUURA (NANAON-SHA)", "1996"},
  {"PHILLY QUEST", "DRAGON QUEST", "YUJI HORII (ENIX)", "1986"},
  {"PHILLY DATES", "TOKIMEKI MEMORIAL", "KONAMI, AND EVERY DATING SIM SINCE", "1994"},
  {"PHILLY ADVENTURE", "COLOSSAL CAVE ADVENTURE AND ZORK", "WILL CROWTHER, DON WOODS AND INFOCOM", "1976 / 1977"},
};
static void credits_update(const Input *in) {
  int p = creditSel;
  if (in->down & (K_DOWN | K_RIGHT)) creditSel = (creditSel + 1) % GAME_COUNT;
  if (in->down & (K_UP | K_LEFT)) creditSel = (creditSel + GAME_COUNT - 1) % GAME_COUNT;
  for (int i = 0; i < GAME_COUNT; i++) if (hit(in, 6 + (i % 3) * 104, 34 + (i / 3) * 28, 100, 26)) creditSel = i;
  if (p != creditSel) sfx(SFX_MOVE);
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_SETTINGS); sfx(SFX_BACK); }
}
static void credits_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); const Credit *c = &CREDITS[creditSel];
  backdrop(T * 12, 0); top_bar("CREDITS", NULL);
  pen_depth(Z_MID, 0); fill_rrect(60, 110, 200, 200, 36, pk); pen_depth(Z_MID + .03f, 0); game_icon(creditSel, 160, 210, 120, on(pk));
  pen_depth(Z_MID, 0); text_at(c->ours, 300, 120, minf(5, 640.f / text_width(c->ours)), ink);
  text_at("INSPIRED BY", 300, 180, 3, tint(.6f));
  text_at(c->orig, 300, 215, minf(6, 640.f / text_width(c->orig)), ink);
  text_at(c->year, 300, 275, 3, ink);
  text_c(c->by, VW / 2, 380, minf(4, 900.f / text_width(c->by)), ink, NULL);
  text_c("THANK YOU FOR THE GAMES THAT STARTED IT ALL.", VW / 2, 470, 3, ink, NULL);
  text_c("PHILLY ARCADE BY PHILLY FOSTER. BUILT WITH DEVKITPRO, LIBCTRU AND CITRO3D.", VW / 2, 540, 2.2f, tint(.6f), NULL);
  (void)bg;
}
static void credits_bottom(void) {
  Col ink = cINK(), pk = cPINK(); bot_head("CREDITS", NULL);
  for (int i = 0; i < GAME_COUNT; i++) { float x = 6 + (i % 3) * 104, y = 34 + (i / 3) * 28; bool s = i == creditSel;
    if (s) fill_rrect(x, y, 100, 26, 8, pk); else stroke_rrect(x + 1, y + 1, 98, 24, 8, 2, ink);
    Col tc = s ? on(pk) : ink; game_icon(i, x + 16, y + 13, 18, tc); text_at(SHORT[i], x + 30, y + 10, minf(1, 66.f / text_width(SHORT[i])), tc); }
  text_c(CREDITS[creditSel].orig, BOT_W / 2, 186, minf(2, 300.f / text_width(CREDITS[creditSel].orig)), ink, NULL);
  text_c(CREDITS[creditSel].year, BOT_W / 2, 203, 1, ink, NULL);
  footer("", "BACK");
}

/* ---------------- unlocks ---------------- */
static const char *UTAB[UK_KINDS] = {"COLORS", "BACKGROUNDS", "SHAPES", "BURSTS", "WIPES"};
static const char *UTAB_SHORT[UK_KINDS] = {"COLOR", "BG", "SHAPE", "BURST", "WIPE"};
#define UPER 6
static const int UK_SET[UK_KINDS] = {S_THEME, S_BG, S_SHAPE, S_TRAIL, S_WIPE};
static int unl_count(int kind) { int k = 0; for (int i = 0; i < UNLOCK_COUNT; i++) k += UNLOCKS[i].kind == kind; return k; }
static int unl_at(int kind, int col) { int k = 0; for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].kind == kind) { if (k == col) return i; k++; } return -1; }
static void lock_icon(float x, float y, float s, Col c) {
  stroke_rrect(x - s * .28f, y - s * .62f, s * .56f, s * .6f, s * .26f, s * .14f, c);
  fill_rrect(x - s * .42f, y - s * .2f, s * .84f, s * .62f, s * .12f, c);
}
static Sparks prevSp; static float prevT = 9;
static void unlocks_update(const Input *in) {
  int n = unl_count(unlockTab), prevTab = unlockTab, prevSel = unlockSel;
  if (in->down & (K_L | K_UP)) unlockTab = (unlockTab + UK_KINDS - 1) % UK_KINDS;
  if (in->down & (K_R | K_DOWN)) unlockTab = (unlockTab + 1) % UK_KINDS;
  for (int t = 0; t < UK_KINDS; t++) if (hit(in, 2 + t * 63, 31, 62, 22)) unlockTab = t;
  if (unlockTab != prevTab) { unlockSel = 0; n = unl_count(unlockTab); }
  if (in->down & K_LEFT) unlockSel = (unlockSel + n - 1) % n;
  if (in->down & K_RIGHT) unlockSel = (unlockSel + 1) % n;
  bool use = in->down & K_A;
  for (int c = 0; c < UPER; c++) { int k = unlockSel / UPER * UPER + c; if (k < n && hit(in, 9 + c * 51, 62, 46, 46)) { unlockSel = k; use = true; } }
  if (unlockTab != prevTab || unlockSel != prevSel) { sfx(SFX_MOVE); prevT = 9; }
  if ((in->down & K_B) || footer_hit(in) == 1) { settings_save(); go(ST_MENU); sfx(SFX_BACK); return; }
  if (footer_hit(in) == 2) use = true;
  if (use) {
    int i = unl_at(unlockTab, unlockSel); const Unlock *u = &UNLOCKS[i];
    if (is_unlocked(u->kind, u->value)) { SET[UK_SET[u->kind]] = u->value; settings_apply(); dirty = true; sfx(SFX_SELECT); }
    else sfx(SFX_BACK);
  }
}
static void preview_scene(float t) {
  Col ink = cINK();
  pen_depth(Z_BACK, 0);
  for (int k = 0; k < 6; k++) { pixel_cube(640, 40 + k * 40 + 3, 34, 7, ink, false); pixel_cube(680, 40 + k * 40 + 3, 34, 7, ink, false); }
  for (int k = 0; k < 3; k++) { pixel_cube(640, 480 + k * 40 + 3, 34, 7, ink, false); pixel_cube(680, 480 + k * 40 + 3, 34, 7, ink, false); }
  pen_depth(Z_MID, 0); shape(&MESH_TRI, 860, 370, 44, 0, cPINK(), false, 0); shape(&MESH_X, 860, 250, 40, 0, ink, false, 0);
  (void)t;
}
void player_shape(int sh, float x, float y, float s, float ang, Col c) {
  if (sh == 0) shape(&MESH_STAR, x, y, s, ang, c, false, 0);
  else if (sh == 4) { pen_save(); pen_translate(x, y); pen_rotate(ang); fill_rrect(-s * .3f, -s * .3f, s * .6f, s * .6f, s * .13f, c); pen_restore(); }
  else shape(sh == 1 ? &MESH_X : sh == 2 ? &MESH_TRI : &MESH_BOLT, x, y, s * (sh == 1 ? .8f : .9f), sh == 2 ? (ang == 0 ? 0 : -.25f + .2f * sinf(T * 3)) : ang, c, false, 0);
}
static void unlocks_top(void) {
  int i = unl_at(unlockTab, unlockSel); const Unlock *u = &UNLOCKS[i]; bool open = is_unlocked(u->kind, u->value);
  const Theme *keep = TH; int keepTrail = SET[S_TRAIL], keepWipe = SET[S_WIPE];
  if (u->kind == UK_COLOR) TH = &THEMES[u->value];
  if (u->kind == UK_TRAIL) SET[S_TRAIL] = u->value;
  if (u->kind == UK_WIPE) SET[S_WIPE] = u->value;
  pen_depth(Z_FAR - .3f, 0); fill_rect(-300, -300, VW + 600, VH + 600, cBG());
  backdrop_kind(u->kind == UK_BG ? u->value : SET[S_BG], T * 12, 0);
  Col ink = cINK(), bgc = cBG(); char b[64];
  preview_scene(T);
  float py = 330 + sinf(T * 3) * 16;
  pen_depth(Z_PLAYER, 0); player_shape(u->kind == UK_SHAPE ? u->value : SET[S_SHAPE], 420, py, u->kind == UK_SHAPE ? 110 : 70, T * 2, ink);
  if (u->kind == UK_TRAIL) {                 /* a burst every second */
    prevT += .016f; if (prevT > 1) { prevT = 0; sparks_clear(&prevSp); burst(&prevSp, 420, py, 22, 180, 380, .8f, 18); }
    sparks_step(&prevSp, .016f, 1); sparks_draw(&prevSp);
  }
  if (u->kind == UK_WIPE) {                  /* the wipe on a loop */
    prevT += .016f; if (prevT > 1.8f) prevT = 0;
    Wipe w = {prevT < 1.15f ? prevT : -1, true}; wipe_draw(&w, 40, 6, 7, 0, 0);
  }
  pen_depth(Z_POP, 0); text_c(unlock_name(i), 300, 120, minf(9, 520.f / text_width(unlock_name(i))), bgc, &ink);
  pen_depth(Z_MID, 0); text_c(UTAB[u->kind], 300, 200, 3, ink, NULL);
  if (!open) { pen_depth(Z_POP, 0); Col red = rgb(C_RED); lock_icon(300, 470, 70, ink); unlock_need(i, b, sizeof b); text_c(b, VW / 2, 560, minf(3.5f, (VW - 40) / (float)text_width(b)), rgb(C_YEL), &red); }
  TH = keep; SET[S_TRAIL] = keepTrail; SET[S_WIPE] = keepWipe;
}
static void unlock_tile(int i, float x, float y) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(), blue = cBLUE(); const Unlock *u = &UNLOCKS[i];
  Col tint = {lerpf(bg.r, ink.r, .35f), lerpf(bg.g, ink.g, .35f), lerpf(bg.b, ink.b, .35f)};
  if (!is_unlocked(u->kind, u->value)) { fill_rrect(x, y, 46, 46, 8, ink); lock_icon(x + 23, y + 26, 22, bg); return; }
  if (u->kind == UK_COLOR) {
    const Theme *t = &THEMES[u->value]; fill_rrect(x, y, 46, 46, 8, rgb(t->ink)); fill_rrect(x + 3, y + 3, 40, 40, 6, rgb(t->bg));
    shape(&MESH_STAR, x + 17, y + 21, 18, 0, rgb(t->ink), false, 0); fill_rrect(x + 29, y + 26, 10, 10, 3, rgb(t->pink)); return;
  }
  stroke_rrect(x + 1, y + 1, 44, 44, 8, 2, ink);
  float cx = x + 23, cy = y + 23;
  if (u->kind == UK_BG) switch (u->value) {
    case 0: for (int a = 0; a < 3; a++) for (int d = 0; d < 3; d++) fill_rrect(x + 6 + a * 12, y + 6 + d * 12, 10, 10, 3, tint); break;
    case 1: for (int a = 0; a < 5; a++) for (int d = 0; d < 5; d++) if ((a + d) % 2 == 0) fill_rect(x + 7 + a * 7, y + 7 + d * 7, 4, 4, tint); break;
    case 2: for (int a = 1; a < 4; a++) { fill_rect(x + a * 11.5f, y + 4, 1, 38, tint); fill_rect(x + 4, y + a * 11.5f, 38, 1, tint); } break;
    case 3: text_c("NONE", cx, cy, 1, tint, NULL); break;
    case 4: shape(&MESH_STAR, x + 14, y + 15, 10, .4f, tint, false, 0); shape(&MESH_STAR, x + 32, y + 22, 9, 1, tint, false, 0); shape(&MESH_STAR, x + 18, y + 34, 9, 2, tint, false, 0); break;
    default: shape(&MESH_X, x + 14, y + 14, 9, 0, tint, false, 0); shape(&MESH_X, x + 32, y + 20, 9, 0, tint, false, 0); shape(&MESH_X, x + 20, y + 33, 9, 0, tint, false, 0); break;
  } else if (u->kind == UK_SHAPE) player_shape(u->value, cx, cy, 30, 0, ink);
  else if (u->kind == UK_TRAIL) {
    const float P[4][3] = {{-9, -8, 14}, {9, -4, 11}, {-4, 10, 10}, {11, 11, 8}}; Col C[4] = {pink, blue, ink, pink};
    for (int k = 0; k < 4; k++) { Col c = u->value == 1 ? (k == 2 ? ink : pink) : C[k]; float px = cx + P[k][0], py = cy + P[k][1], s = P[k][2];
      switch (u->value) { case 2: shape(&MESH_X, px, py, s * .8f, 0, c, false, 0); break; case 3: fill_rrect(px - s * .35f, py - s * .35f, s * .7f, s * .7f, 2, c); break;
        case 4: shape(&MESH_TRI, px, py, s * .9f, k * 1.3f, c, false, 0); break; case 5: shape(&MESH_BOLT, px, py, s, 0, c, false, 0); break;
        default: shape(&MESH_STAR, px, py, s, k, c, false, 0); } }
  } else {
    for (int a = 0; a < 3; a++) for (int d = 0; d < 3; d++) { float px = x + 11 + a * 12, py = y + 11 + d * 12;
      switch (u->value) { case 1: shape(&MESH_TRI, px, py, 9, 0, ink, false, 0); break; case 2: if ((a + d) % 2 == 0) shape(&MESH_X, px, py, 9, 0, ink, false, 0); break;
        case 3: if (d == 0) fill_rect(x + 5, py - 4, 36, 8, ink); break; default: if (a + d < 3) fill_rrect(px - 5, py - 5, 10, 10, 3, ink); } }
  }
}
static void unlocks_bottom(void) {
  Col ink = cINK(), bg = cBG(); char b[64];
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  fill_rect(0, 0, BOT_W, 28, ink); text_at("CUSTOMIZE", 10, 7, 2, bg);
  snprintf(b, sizeof b, "%d OF %d", unlock_total(), UNLOCK_COUNT); text_at(b, 310 - text_width(b) * 2, 7, 2, bg);
  for (int t = 0; t < UK_KINDS; t++) { bool s = t == unlockTab; float x = 2 + t * 63;
    if (s) fill_rrect(x, 31, 62, 22, 5, ink); else stroke_rrect(x + 1, 32, 60, 20, 5, 1, ink);
    text_c(UTAB_SHORT[t], x + 31, 42, 1, s ? bg : ink, NULL); }
  int n = unl_count(unlockTab), page = unlockSel / UPER;
  for (int c = page * UPER; c < n && c < (page + 1) * UPER; c++) {
    int i = unl_at(unlockTab, c); const Unlock *u = &UNLOCKS[i]; float x = 9 + (c % UPER) * 51, y = 62;
    unlock_tile(i, x, y);
    if (unlockSel == c) stroke_rrect(x - 3, y - 3, 52, 52, 10, 3, cPINK());
    if (SET[UK_SET[u->kind]] == u->value) { fill_rrect(x + 26, y - 6, 22, 12, 4, ink); text_c("ON", x + 37, y, 1, bg, NULL); }
  }
  int i = unl_at(unlockTab, unlockSel); const Unlock *u = &UNLOCKS[i]; bool open = is_unlocked(u->kind, u->value);
  text_at(unlock_name(i), 10, 124, 3, ink);
  const char *need = open ? (SET[UK_SET[u->kind]] == u->value ? "IN USE" : "A OR TAP TO USE") : unlock_need(i, b, sizeof b);
  text_at(need, 10, 156, 1, ink);
  text_at(SETDEF[UK_SET[u->kind]].help, 10, 172, 1, ink);
  text_at("L/R: TYPE   LEFT/RIGHT: CHOOSE", 10, 196, 1, tint(.6f));
  footer(open ? "USE" : "", "BACK");
}

/* ---------------- title screen ---------------- */
/* the wordmark builds itself from rounded pixels, the smiley pops in, then PRESS START */
static float hsh(int a, int b) { float v = sinf(a * 127.1f + b * 311.7f) * 43758.5453f; return v - floorf(v); }
static void blocks(const char *s, float cx, float cy, float u, Col c, float reveal) {
  float x = cx - text_width(s) * u / 2, y0 = cy - 3.5f * u; int idx = 0;
  for (const char *p = s; *p; p++, idx++) {
    uint8_t r[7]; int w = glyph_bits(*p, r);
    for (int row = 0; row < 7; row++) for (int col = 0; col < w; col++) if (r[row] & (1 << (w - 1 - col))) {
      float o = (x + col * u - (cx - 500)) / 1000 * .7f + hsh(idx * 8 + col, row) * .3f;
      if (o > reveal) continue;
      fill_rrect(x + col * u + u * .07f, y0 + row * u + u * .07f, u * .86f, u * .86f, u * .2f, c);
    }
    x += (w + 1) * u;
  }
}
static void title_update(const Input *in) {
  if (stateT > .4f && ((in->down & (K_A | K_START | K_B | K_X | K_Y)) || in->touchDown)) { go(ST_MENU); menuBtn = 0; sfx(SFX_SELECT); }
}
static void title_top(void) {
  Col ink = cINK(), pink = cPINK(), bg = cBG(); float t = stateT;
  backdrop(T * 12, 0);
  float rev = clampf(t / 1.0f, 0, 1) * 1.5f;
  pen_depth(Z_PLAYER, 0); blocks("PHILLY", 470, 170, 18, ink, rev); blocks("ARCADE", 470, 330, 18, ink, rev - .5f);
  if (t > 1.0f) { float k = t < 1.15f ? 1.15f : t < 1.3f ? 1.15f - (t - 1.15f) : 1; pen_depth(Z_POP, 0); smiley(875, 150, 150 * k, rgb(C_YEL), rgb(C_INK), rgb(C_PINK)); }
  if (t > 1.3f) {
    pen_depth(Z_MID, 0); shape(&MESH_STAR, 110, 470, 64, .4f + T * .5f, pink, false, 0); shape(&MESH_TRI, 880, 330, 50, 0, cBLUE(), false, 0); shape(&MESH_X, 890, 470, 42, 0, ink, false, 0);
    if (fmodf(t - 1.3f, 1.1f) < .8f) { pen_depth(Z_POP, 0); text_c("PRESS START", 500, 505, 6, bg, &ink); }
    pen_depth(Z_MID, 0); text_c("2026 PHILLY FOSTER", 500, 570, 2.4f, ink, NULL);
  }
}
static void title_bottom(void) {
  Col ink = cINK(), pink = cPINK(), bg = cBG(); float t = stateT;
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  if (t < 1.3f) {
    for (int i = 0; i < 40; i++) if (hsh(i, 3) < t / 1.3f) fill_rrect(8 + (i % 10) * 31, 16 + (i / 10) * 55, 26, 26, 6, tint(.08f));
    return;
  }
  smiley(BOT_W / 2, 96, 96, rgb(C_YEL), rgb(C_INK), rgb(C_PINK));
  if (fmodf(t - 1.3f, 1.1f) < .8f) text_c("TOUCH TO START", BOT_W / 2, 172, 2, ink, NULL);
  for (int g = 0; g < GAME_COUNT; g++) game_icon(g, 32 + g * 32, 214, 18, g % 3 == 0 ? pink : ink);
  (void)bg;
}

/* ---------------- awards (achievements) ---------------- */
#define AW_VIS 5
static const Mesh *ach_icon(int i) { static const Mesh *const M[4] = {&MESH_STAR, &MESH_X, &MESH_TRI, &MESH_BOLT}; return M[i % 4]; }
static void awards_update(const Input *in) {
  int prev = awardSel;
  if (in->down & K_DOWN) awardSel = (awardSel + 1) % ACH_COUNT;
  if (in->down & K_UP) awardSel = (awardSel + ACH_COUNT - 1) % ACH_COUNT;
  for (int v = 0; v < AW_VIS; v++) if (awardScroll + v < ACH_COUNT && hit(in, 0, 32 + v * 36, BOT_W, 34)) awardSel = awardScroll + v;
  if (awardSel != prev) sfx(SFX_MOVE);
  if (awardSel < awardScroll) awardScroll = awardSel;
  if (awardSel >= awardScroll + AW_VIS) awardScroll = awardSel - AW_VIS + 1;
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); }
}
static void awards_top(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(); int i = awardSel; bool done = ach_done(i);
  backdrop(T * 12, 0);
  pen_depth(Z_MID, 0); fill_rrect(330, 60, 340, 340, 60, ink); fill_rrect(350, 80, 300, 300, 46, done ? bg : rgb(0x3a3a3a));
  pen_depth(Z_PLAYER, 0); shape(ach_icon(i), 500, 230, 170, i % 4 == 0 ? T * .6f : 0, done ? (i % 3 == 0 ? pink : ink) : bg, false, 0);
  if (done) { pen_depth(Z_POP, 0); fill_rrect(560, 50, 120, 60, 18, pink); pen_depth(Z_POP + .05f, 0); text_c("DONE", 620, 80, 5, on(pink), NULL); }
  pen_depth(Z_MID, 0); text_c(ACH[i].name, 500, 460, minf(8, 900.f / text_width(ACH[i].name)), ink, NULL);
  text_c(ACH[i].desc, 500, 515, minf(3.5f, 940.f / text_width(ACH[i].desc)), ink, NULL);
  const char *rw = ach_reward(i); char b[64];
  if (rw) { snprintf(b, sizeof b, "REWARD: %s", rw); float w = text_width(b) * 2.5f + 40; fill_rrect(500 - w / 2, 545, w, 36, 10, ink); pen_depth(Z_MID + .05f, 0); text_c(b, 500, 563, 2.5f, rd(pink, ink), NULL); }
}
static void awards_bottom(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(); char b[32];
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 28, ink); text_at("AWARDS", 10, 7, 2, bg);
  snprintf(b, sizeof b, "%d OF %d", ach_total(), ACH_COUNT); text_at(b, 310 - text_width(b) * 2, 7, 2, bg);
  for (int v = 0; v < AW_VIS; v++) {
    int i = awardScroll + v; if (i >= ACH_COUNT) break;
    float y = 32 + v * 36; bool sel = i == awardSel, done = ach_done(i); Col tc = sel ? bg : ink;
    if (sel) fill_rrect(4, y, 312, 34, 6, ink);
    fill_rrect(10, y + 3, 28, 28, 7, done ? pink : (sel ? bg : ink));
    shape(ach_icon(i), 24, y + 17, 16, 0, done ? bg : (sel ? ink : bg), false, 0);
    text_at(ACH[i].name, 46, y + 5, 2, tc); text_at(ACH[i].desc, 46, y + 23, 1, tc);
    if (done) shape(&MESH_TRI, 298, y + 17, 12, 0, sel ? pink : ink, false, 0);
    else { int have = ach_value(i), need = ACH[i].need; if (have > need) have = need; float w = 56;
      stroke_rrect(252, y + 15, w, 9, 3, 1, tc); fill_rrect(254, y + 17, (w - 4) * have / need, 5, 2, tc);
      snprintf(b, sizeof b, "%d/%d", have, need); text_at(b, 252, y + 5, 1, tc); }
  }
  if (ACH_COUNT > AW_VIS) { float h = 178.f * AW_VIS / ACH_COUNT, y = 32 + 178.f * awardScroll / ACH_COUNT; fill_rrect(BOT_W - 3, y, 2, h, 1, ink); }
  footer("", "BACK");
}

/* ---------------- stats ---------------- */
static void stats_update(const Input *in) {
  int p = statTab;
  if (in->down & (K_L | K_LEFT)) statTab = (statTab + GAME_COUNT) % (GAME_COUNT + 1);
  if (in->down & (K_R | K_RIGHT)) statTab = (statTab + 1) % (GAME_COUNT + 1);
  if (hit(in, 0, 0, 60, 30)) statTab = (statTab + GAME_COUNT) % (GAME_COUNT + 1);
  if (hit(in, BOT_W - 60, 0, 60, 30)) statTab = (statTab + 1) % (GAME_COUNT + 1);
  if (p != statTab) sfx(SFX_MOVE);
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); }
}
static void stats_top(void) {
  Col ink = cINK(), pink = cPINK(); char b[48];
  backdrop(T * 12, 0);
  int g = statTab == 0 ? lastGame : statTab - 1, h[20], n = hist_get(g, h), mx = 1, best = -1;
  for (int i = 0; i < n; i++) { if (h[i] > mx) mx = h[i]; if (best < 0 || h[i] > h[best]) best = i; }
  top_bar("LAST 20 RUNS", SHORT[g]);
  if (!n) { pen_depth(Z_MID, 0); text_c("NO RUNS YET", 500, 320, 6, ink, NULL); return; }
  pen_depth(Z_MID, 0);
  for (int i = 0; i < n; i++) { int cells = (int)ceilf(h[i] * 10.f / mx); if (h[i] > 0 && cells < 1) cells = 1;
    for (int k = 0; k < cells; k++) fill_rrect(84 + i * 42, 528 - k * 36, 34, 32, 7, i == best ? pink : ink); }
  pen_depth(Z_PLAYER, 0); snprintf(b, sizeof b, "BEST %d", best_any(g)); text_c(b, 500, 120, 4, rd(pink, cBG()), NULL);
}
static void stats_bottom(void) {
  Col ink = cINK(), bg = cBG(); char v[24];
  const char *name = statTab == 0 ? "EVERYTHING" : SHORT[statTab - 1];
  bot_head("", NULL); text_c(name, BOT_W / 2, 15, 2, bg, NULL); shape(&MESH_TRI, 16, 15, 14, (float)M_PI, bg, false, 0); shape(&MESH_TRI, BOT_W - 16, 15, 14, 0, bg, false, 0);
  const char *L[9]; int V[9], n = 0; int tot = 0; for (int g = 0; g < GAME_COUNT; g++) tot += PLAYED[g];
  #define ROW(l, val) do { L[n] = l; V[n] = val; n++; } while (0)
  if (statTab == 0) { ROW("TIME PLAYED", -1); ROW("GAMES PLAYED", tot); ROW("AWARDS", ach_total()); ROW("UNLOCKS", unlock_total()); ROW("POWER-UPS GRABBED", STAT[STT_POWER]); }
  else { int g = statTab - 1; ROW("GAMES PLAYED", PLAYED[g]);
    for (int m = 0; m < mode_count(g); m++) { if (g == G_FLAPPY && m == 3) break; static char lb[4][32]; snprintf(lb[m], 32, "BEST %s", MODES[g][m].name); ROW(lb[m], BESTM[g][m]); }
    switch (g) {
      case G_FLAPPY: ROW("FLAPS", STAT[STT_FLAPS]); ROW("COLUMNS PASSED", STAT[STT_COLS]); ROW("CLOSE CALLS", STAT[STT_CLOSE]); break;
      case G_STACK: ROW("DROPS", STAT[STT_DROPS]); ROW("PERFECT DROPS", STAT[STT_PERFECT]); ROW("HIGHEST LEVEL", STAT[STT_STACK_LEVEL]); break;
      case G_SWEEP: ROW("SQUARES OPENED", STAT[STT_OPENED]); ROW("STARS FOUND", STAT[STT_STARS]); ROW("BOARDS CLEARED", STAT[STT_BOARDS]); break;
      case G_SNAKE: ROW("STARS EATEN", STAT[STT_SNAKE_STARS]); ROW("LONGEST SNAKE", STAT[STT_SNAKE_LEN]); break;
      case G_PONG: ROW("POINTS WON", STAT[STT_PONG_POINTS]); ROW("LONGEST RALLY", STAT[STT_PONG_RALLY]); ROW("BEAT THE HARD CPU", STAT[STT_PONG_HARD]); break;
      case G_ASTRO: ROW("STARS BROKEN", STAT[STT_ROCKS]); ROW("HIGHEST WAVE", STAT[STT_AST_WAVE]); break;
      case G_BLOCKS: ROW("LINES CLEARED", STAT[STT_LINES]); ROW("HIGHEST LEVEL", STAT[STT_BLOCK_LEVEL]); break;
      case G_RUNNER: ROW("JUMPS", STAT[STT_JUMPS]); break;
      case G_SIMON: ROW("HIGHEST ROUND", STAT[STT_SIMON_ROUND]); ROW("TILES TAPPED", STAT[STT_SIMON_TAPS]); break;
      default: break;
    } }
  for (int i = 0; i < n; i++) { float y = 38 + i * 22; if (i % 2 == 0) fill_rrect(4, y - 2, 312, 21, 4, tint(.1f));
    if (V[i] < 0) { int s = STAT[STT_TIME]; if (s >= 3600) snprintf(v, sizeof v, "%dH %dM", s / 3600, s / 60 % 60); else snprintf(v, sizeof v, "%dM %dS", s / 60, s % 60); }
    else snprintf(v, sizeof v, "%d", V[i]);
    text_at(L[i], 10, y + 4, 1, ink); text_at(v, 308 - text_width(v) * 2, y, 2, ink); }
  footer("", "BACK"); text_at("L/R: GAME", 240, 225, 1, bg);
}

/* ---------------- camera ---------------- */
static void camera(const Input *in, float dt, Frame *f) {
  float ty = 0, tp = 0;
  /* tilt look: hold ZR (or always on) and tilt the system. Pressing ZR takes where you're holding it as the middle. */
  bool on = !SET[S_REDUCE] && in->hasAccel && (SET[S_TILT] == 2 || (SET[S_TILT] == 1 && (in->held & K_ZR)));
  if (on) {
    float roll = in->ax, pit = atan2f(in->ay, in->az);
    if (!tiltInit || (in->down & K_ZR)) { baseRoll = roll; basePitch = pit; tiltInit = true; }
    if (SET[S_TILT] == 2) { float follow = minf(1, dt * .5f); baseRoll += (roll - baseRoll) * follow; basePitch += (pit - basePitch) * follow; }
    float dp = pit - basePitch; if (dp > (float)M_PI) dp -= 2 * (float)M_PI; if (dp < -(float)M_PI) dp += 2 * (float)M_PI;
    float str = (SET[S_TILTSTR] + 1) / 5.f, max = SET[S_TILT] == 1 ? .14f : .05f;   /* holding ZR lets it swing further */
    ty = clampf((roll - baseRoll) * .35f * str, -max, max) * (SET[S_TILTINVX] ? -1 : 1); tp = clampf(dp * .25f * str, -max * .7f, max * .7f) * (SET[S_TILTINVY] ? -1 : 1);
  } else if (!(in->held & K_ZR)) tiltInit = SET[S_TILT] == 2 && tiltInit;
  float rate = lerpf(14, 1.5f, SET[S_TILTSM] / 9.f);
  tiltYaw += (ty - tiltYaw) * minf(1, dt * rate); tiltPitch += (tp - tiltPitch) * minf(1, dt * rate);
  bool cs = SET[S_CSTICK] && !SET[S_REDUCE]; float sy = cs ? in->cx * .05f : 0, spi = cs ? -in->cy * .035f : 0;
  stickYaw += (sy - stickYaw) * minf(1, dt * 6); stickPitch += (spi - stickPitch) * minf(1, dt * 6);
  f->yaw = tiltYaw + stickYaw; f->pitch = tiltPitch + stickPitch;
}

/* ---------------- frame ---------------- */
static void pause_button(void) { Col c = gameId == G_STACK || gameId == G_SWEEP ? cINK() : cBG(); stroke_rrect(286, 4, 30, 24, 5, 2, c); fill_rect(295, 10, 4, 12, c); fill_rect(303, 10, 4, 12, c); }
static void earned(const char *s) {
  if (state == ST_GAME || state == ST_PAUSE) { if (runNewN < 6) snprintf(runNew[runNewN++], 48, "%s", s); }
  else if (toastN < 12) snprintf(toastQ[toastN++], 48, "%s", s);
}
void app_init(void) {
  gfx_init(); sfx_init(); settings_load(); settings_apply();
  rng_state ^= (uint32_t)(BEST[0] * 2654435761u + PLAYED[1] * 40503u + 12345);
  music(SET[S_MUSIC] > 0);
}
void app_exit(void) { settings_save(); }
void app_frame(const Input *in0, float dt, Frame *f) {
  Input in = *in0; T += dt; stateT += dt; f->quit = false;
  ONE = f->layout == LAYOUT_ONE;   /* the platform mapped this frame's touch for the layout it showed last */
  if (SET[S_SWAP]) { uint32_t *k[3] = {&in.down, &in.held, &in.up}; for (int i = 0; i < 3; i++) { uint32_t a = *k[i] & K_A, b = *k[i] & K_B; *k[i] = (*k[i] & ~(K_A | K_B)) | (a ? K_B : 0) | (b ? K_A : 0); } }
  camera(&in, dt, f);
  f->shot = (in.down & K_ZL) != 0;
  if (SHOT_DONE) { shotMsg = SHOT_DONE; SHOT_DONE = 0; shotT = 1.6f; sfx(SFX_CLEAR); }
  { static float acc = 0; acc += dt; if (acc >= 1) { int w = (int)acc; STAT[STT_TIME] += w; acc -= w; } }
  { int a; while ((a = ach_check()) >= 0) { char b[48]; snprintf(b, sizeof b, "AWARD: %s", ACH[a].name); earned(b); } }
  { int u; static const char *KN[UK_KINDS] = {"COLOR", "BACKGROUND", "SHAPE", "BURSTS", "WIPE"};
    while ((u = unlock_check()) >= 0) { char b[48]; snprintf(b, sizeof b, "%s %s", unlock_name(u), KN[UNLOCKS[u].kind]); earned(b); } }
  if (toastT > 0) toastT -= dt;
  if (toastT <= 0 && toastN > 0 && state != ST_TITLE && state != ST_GAME) { snprintf(toast, sizeof toast, "%s", toastQ[0]); memmove(toastQ, toastQ + 1, sizeof toastQ[0] * --toastN); toastT = 2.6f; sfx(SFX_CLEAR); }
  f->shx = f->shy = 0;
  if (swTo >= 0) { if (wipe_step(&SW, dt)) { if (swTo == ST_MENU) to_menu(); else { if (swTo == ST_GAME) begin_game(); go(swTo); } } if (!wipe_active(&SW)) swTo = -1; memset(&in, 0, sizeof in); }
  switch (state) {
    case ST_MENU: menu_update(&in, f); break;
    case ST_MODES: modes_update(&in); break;
    case ST_UNLOCKS: unlocks_update(&in); break;
    case ST_TITLE: title_update(&in); break;
    case ST_AWARDS: awards_update(&in); break;
    case ST_STATS: stats_update(&in); break;
    case ST_CREDITS: credits_update(&in); break;
    case ST_SETTINGS: settings_update(&in); break;
    case ST_PAUSE: pause_update(&in); break;
    case ST_RESULTS: results_update(&in); break;
    case ST_PRIZES: prizes_update(&in); break;
    case ST_DAILY: daily_update(&in); break;
    case ST_GAME: {
      const GameDef *g = GAMES[gameId];
      if (STORY_EXIT) { if (STORY_EXIT == 2) lastGame = G_PONG; STORY_EXIT = 0; go_wipe(ST_MENU); }
      if (g->over()) {
        overT += dt; memset(&in, 0, sizeof in);
        if (overT > 1.2f) { int sc = g->score(); newBest = sc > prevBest && sc > 0;
          runTickets = tickets_for(gameId, sc); STAT[STT_TICKETS] += runTickets; runDaily = false; daily_check(gameId, MODE, sc); settings_save();
          go(ST_RESULTS); music(SET[S_MUSIC] > 0); }
      } else if ((in.down & K_START) || (ONE ? hit(&in, 10, 10, 80, 80) : hit(&in, 280, 0, 40, 32))) { in.touchDown = false; pauseSel = 0; go(ST_PAUSE); sfx(SFX_CLICK); break; }
      if ((in.down & K_SELECT) && !(gameId == G_FLAPPY && MODE == 3)) { go_wipe(ST_GAME); sfx(SFX_SELECT); }
      /* L and R flip through the colors you've unlocked, in every game */
      if (in.down & (K_L | K_R)) { int d = (in.down & K_R) ? 1 : -1, c = SETDEF[S_THEME].count, t = SET[S_THEME];
        for (int k = 0; k < c; k++) { t = (t + d + c) % c; if (is_unlocked(UK_COLOR, t)) break; }
        if (t != SET[S_THEME]) { SET[S_THEME] = t; settings_apply(); dirty = true; colorT = 1.2f; sfx(SFX_MOVE); } }
      in.down &= ~(K_L | K_R); in.held &= ~(K_L | K_R);
      g->update(&in, dt);
      if (SET[S_SHAKE] && !SET[S_REDUCE]) { float s = g->shake(); if (s > 0) { f->shx = (frand() - .5f) * s * .01f; f->shy = (frand() - .5f) * s * .01f; } }
      break;
    }
  }
  if ((state == ST_GAME || state == ST_PAUSE) && !SET[S_REDUCE]) { float y = 0, p = 0; if (GAMES[gameId]->camera) GAMES[gameId]->camera(T, &y, &p); f->yaw += y; f->pitch += p; }
  if (dirty && state != ST_SETTINGS) { settings_save(); dirty = false; }

  /* draw */
  ONE = one_state();
#ifdef WEB_ONE
  f->layout = ONE ? LAYOUT_ONE : LAYOUT_SPLIT;
#endif
  f->clearTop = f->clearBot = TH->bg;
  f->depth = SET[S_3D] * .5f;
  pen_begin(&f->top, true);
  switch (state) {
    case ST_MENU: menu_top(); break;
    case ST_MODES: modes_top(); break;
    case ST_SETTINGS: settings_top(); break;
    case ST_CREDITS: credits_top(); break;
    case ST_UNLOCKS: unlocks_top(); break;
    case ST_TITLE: title_top(); break;
    case ST_AWARDS: awards_top(); break;
    case ST_STATS: stats_top(); break;
    case ST_RESULTS: results_top(); break;
    case ST_PRIZES: prizes_top(); break;
    case ST_DAILY: daily_top(); break;
    case ST_GAME: GAMES[gameId]->draw_top();
      if (colorT > 0) { colorT -= .016f; const char *n = SETDEF[S_THEME].opts[SET[S_THEME]]; float w = text_width(n) * 4 + 50; Col ink = cINK(), bg = cBG();
        pen_depth(Z_WIPE + .05f, 0); fill_rrect(VW / 2 - w / 2, VH / 2 - 34, w, 68, 34, ink); text_c(n, VW / 2, VH / 2, 4, bg, NULL); }
      break;
    case ST_PAUSE: GAMES[gameId]->draw_top(); if (!ONE && fmodf(T, 1.2f) < .9f) pill("PAUSED", VH / 2, 8, cINK(), cBG()); break;
  }
  if (toastT > 0) { Col ink = cINK(), pk = cPINK(); pen_depth(Z_WIPE + .05f, 0); float y = toastT > 2.4f ? VH + 40 - (2.6f - toastT) * 500 : VH - 50;
    fill_rect(-200, y - 34, VW + 400, 68, ink); pen_depth(Z_WIPE + .1f, 0); text_c(toast, VW / 2, y, minf(5, (VW - 60) / (float)text_width(toast)), rd(pk, ink), NULL); }
  if (wipe_active(&SW)) wipe_draw(&SW, 40, 6, 7, 0, 0);
  if (shotT > 0) { shotT -= dt; char b[40]; if (shotMsg > 0) snprintf(b, sizeof b, "SCREENSHOT %d SAVED", shotMsg); else snprintf(b, sizeof b, "COULDN'T SAVE THE SCREENSHOT");
    Col ink = cINK(), bg = cBG(); pen_depth(Z_WIPE + .3f, 0); float w = text_width(b) * 3 + 40; fill_rrect(VW - w - 20, 20, w, 50, 25, ink); text_c(b, VW - 20 - w / 2, 45, 3, bg, NULL); }
  pen_begin(&f->bot, false);
  if (ONE) { switch (state) {
    case ST_MENU: menu_one(); break;
    case ST_MODES: modes_one(); break;
    case ST_PAUSE: pause_one(); break;
    case ST_RESULTS: results_one(); break;
    case ST_GAME: GAMES[gameId]->hud(true); break;
    default: break; } return; }
  switch (state) {
    case ST_MENU: menu_bottom(); break;
    case ST_MODES: modes_bottom(); break;
    case ST_SETTINGS: settings_bottom(); break;
    case ST_CREDITS: credits_bottom(); break;
    case ST_UNLOCKS: unlocks_bottom(); break;
    case ST_TITLE: title_bottom(); break;
    case ST_AWARDS: awards_bottom(); break;
    case ST_STATS: stats_bottom(); break;
    case ST_RESULTS: results_bottom(); break;
    case ST_PRIZES: prizes_bottom(); break;
    case ST_DAILY: daily_bottom(); break;
    case ST_GAME: GAMES[gameId]->draw_bottom(); pause_button(); break;
    case ST_PAUSE: pause_bottom(); break;
  }
}
