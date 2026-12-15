/* Philly Arcade: the title, the game shelf, modes, pause, results, settings, customize, awards, stats, credits,
   and the frame loop around the nine games. */
#include "app.h"
#include "game.h"

const GameDef *const GAMES[GAME_COUNT] = {&GAME_FLAPPY, &GAME_STACK, &GAME_SWEEP, &GAME_SNAKE, &GAME_PONG, &GAME_ASTRO, &GAME_BLOCKS, &GAME_RUNNER, &GAME_SIMON, &GAME_BRICK, &GAME_MAZE, &GAME_CROSS, &GAME_CYCLE, &GAME_PINBALL, &GAME_POP, &GAME_SHOOT, &GAME_RHYTHMG, &GAME_QUEST, &GAME_DATES, &GAME_ADVENT};
static const char *DESC[GAME_COUNT][2] = {
  {"FLAP THROUGH THE GAPS.", "GRAB POWER-UPS ON THE WAY."}, {"DROP THE BLOCK ON THE STACK.", "WHATEVER HANGS OVER IS GONE."},
  {"OPEN EVERY SQUARE", "WITHOUT HITTING AN X."}, {"EAT STARS, GROW LONGER.", "DON'T BITE YOURSELF."},
  {"YOU VS THE CPU.", "A STAR FOR A BALL."}, {"YOUR SHIP IS THE PLAY BUTTON.", "BREAK THE STARS."},
  {"FALLING BLOCKS. CLEAR LINES.", "DON'T LET THEM REACH THE TOP."}, {"RUN, JUMP THE X'S,", "DUCK THE TRIANGLES."},
  {"WATCH THE PATTERN,", "THEN PLAY IT BACK."},
  {"BREAK THE WALL.", "DON'T DROP THE STAR."}, {"EAT EVERY DOT.", "THE X'S ARE COMING."},
  {"HOP ACROSS THE ROADS.", "RIDE LOGS. KEEP MOVING."}, {"LEAVE A WALL BEHIND YOU.", "LAST RIDER STANDING WINS."},
  {"FLIPPERS, BUMPERS, TARGETS.", "HIT ALL THREE TARGETS."}, {"MATCH THREE TO POP.", "DROP WHAT'S LEFT HANGING."},
  {"EVERY FLAP SHOOTS.", "BLAST YOUR OWN GAPS."}, {"FLAP ON THE BEAT.", "THREE SONGS. BUILD A COMBO."},
  {"A DUNGEON OF COLUMNS.", "FLY, FIGHT, LEVEL UP."}, {"THREE COLUMNS TO DATE.", "EVERY FLIGHT IS A DATE."},
  {"A TEXT ADVENTURE.", "FIND THE GOLDEN FLAP."},
};
static const char *SHORT[GAME_COUNT] = {"FLAPPY", "STACK", "SWEEPER", "SNAKE", "PONG", "ASTEROIDS", "BLOCKS", "RUNNER", "SIMON", "BREAKER", "MAZE", "CROSSER", "CYCLES", "PINBALL", "POP", "SHOOTER", "RHYTHM", "QUEST", "DATES", "ADVENTURE"};

enum { ST_MENU, ST_GAME, ST_PAUSE, ST_SETTINGS, ST_CREDITS, ST_UNLOCKS, ST_TITLE, ST_AWARDS, ST_STATS, ST_MODES, ST_RESULTS, ST_PRIZES, ST_DAILY, ST_SKILLS, ST_HISCORE, ST_CLAW };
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
static int runXP = 0, runPower0 = 0;
static void begin_game(void) {
  settings_apply(); music_track(0); STORY_EXIT = 0; STORY_NOQUIT = false;
  gameId = lastGame; mode_set(gameId, modeSel); lastMode[gameId] = modeSel;
  prevBest = BESTM[gameId][MODE]; runNewN = 0; newBest = false; overT = 0; runPower0 = STAT[STT_POWER]; CUR_GAME = gameId;
  GAMES[gameId]->start(); music(false); settings_save();
}
static void to_menu(void) { settings_apply(); music(false); music_track(0); STORY_NOQUIT = false; STORY_EXIT = 0; settings_save(); go(ST_MENU); menuBtn = 0; music(SET[S_MUSIC] > 0); }

/* ---------------- attract mode: the picked cabinet plays itself ----------------
   The game runs with made-up input while DEMO is set, so nothing it does is saved, scored, counted or heard.
   PLAYED and LIVE are put back after every step, since games change those directly. */
static int demoG = -1; static float demoT = 0, demoOverT = 0;
static Input demo_input(int g, float t) {
  Input in; memset(&in, 0, sizeof in);
  uint32_t h = (uint32_t)(t * 2.2f) * 2654435761u + g * 97u; static const uint32_t D[4] = {K_RIGHT, K_DOWN, K_LEFT, K_UP};
  in.held = D[(h >> 9) % 4];
  if (g == G_PINBALL) in.held = ((h >> 5) & 1 ? K_L : 0) | ((h >> 6) & 1 ? K_R : 0) | ((h >> 7) % 5 == 0 ? K_B : 0);
  static float lastA = 0, lastD = 0; static uint32_t lastHeld;
  if (t - lastA > .32f + ((h >> 3) % 5) * .06f || t < lastA) { in.down |= K_A; lastA = t; }
  if (in.held != lastHeld || t - lastD > .6f || t < lastD) { in.down |= in.held & (K_RIGHT | K_DOWN | K_LEFT | K_UP); lastD = t; lastHeld = in.held; }
  in.held |= in.down & K_A;
  return in;
}
static void attract_step(float dt) {
  int g = lastGame;
  if (game_locked(g)) { demoG = -1; return; }
  if (g != demoG) { demoG = g; demoT = 0; demoOverT = 0; DEMO = true; mode_set(g, 0); GAMES[g]->start(); DEMO = false; }
  static int played[GAME_COUNT], live[GAME_COUNT];
  memcpy(played, PLAYED, sizeof played); memcpy(live, LIVE, sizeof live);
  DEMO = true; demoT += dt;
  Input in = demo_input(g, demoT); GAMES[g]->update(&in, dt);
  if (GAMES[g]->over()) { if ((demoOverT += dt) > 1.6f) { demoOverT = 0; GAMES[g]->start(); } }
  DEMO = false;
  memcpy(PLAYED, played, sizeof played); memcpy(LIVE, live, sizeof live);
}
/* the high score table, drawn in a box (game units) */
static void hs_table(int g, int m, float x, float y, float w, float u, Col fg, int hl) {
  char b[32];
  for (int i = 0; i < HS_N; i++) { const HiScore *h = &HS[g][m][i]; Col c = i == hl && fmodf(T * 4, 2) < 1.3f ? cPINK() : fg;
    snprintf(b, sizeof b, "%d.", i + 1); text_at(b, x, y + i * u * 11, u, c);
    text_at(h->score ? h->ini : "---", x + u * 18, y + i * u * 11, u, c);
    snprintf(b, sizeof b, h->score ? "%d" : "-", h->score); text_at(b, x + w - text_width(b) * u, y + i * u * 11, u, c); }
}
/* one arcade cabinet: marquee, screen, control panel, coin door. (x, base) = bottom centre; k = size.
   The front cabinet's body is a ring around its screen, so the live picture drawn before it shows through. */
#define CAB_W 330.f
#define CAB_H 560.f
#define SCR_W 270.f
#define SCR_H 162.f
static void cab_screen_rect(float x, float base, float k, float *sx, float *sy, float *sw, float *sh) { *sw = SCR_W * k; *sh = SCR_H * k; *sx = x - *sw / 2; *sy = base - CAB_H * k + 100 * k; }
static void cabinet(int g, float x, float base, float k, float z, bool front) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(), bl = cBLUE(), body = front ? ink : mix(ink, bg, .25f);
  float w = CAB_W * k, h = CAB_H * k, top = base - h, sx, sy, sw, sh; cab_screen_rect(x, base, k, &sx, &sy, &sw, &sh);
  pen_depth(z, 0);
  if (front) { fill_rrect(x - w / 2, top, w, sy - top + 2, 26 * k, body); fill_rect(x - w / 2, sy, sx - (x - w / 2), sh, body); fill_rect(sx + sw, sy, x + w / 2 - sx - sw, sh, body);
    fill_rrect(x - w / 2, sy + sh - 2, w, base + 60 - sy - sh, 26 * k, body); pen_depth(z + .01f, 0); stroke_rrect(sx - 4 * k, sy - 4 * k, sw + 8 * k, sh + 8 * k, 12 * k, 6 * k, mix(ink, bg, .3f)); }
  else fill_rrect(x - w / 2, top, w, h + 60, 26 * k, body);
  /* marquee: lit, with the game's name */
  float mh = 70 * k; Col mq = front ? (fmodf(T * 3, 6) < 5.6f ? pk : bl) : mix(pk, ink, .45f);
  pen_depth(z + .01f, 0); fill_rrect(x - w / 2 + 12 * k, top + 10 * k, w - 24 * k, mh, 14 * k, mq);
  text_c(SHORT[g], x, top + 10 * k + mh / 2, minf(5 * k, (w - 60 * k) / text_width(SHORT[g])), on(mq), NULL);
  if (front) for (int i = 0; i < 12; i++) { float lx = x - w / 2 + 22 * k + i * (w - 44 * k) / 11; fill_circle(lx, top + 16 * k, 3 * k, fmodf(T * 6 + i, 2) < 1 ? rgb(C_YEL) : rgb(0xFFFFFF)); }
  if (!front) { pen_depth(z + .02f, 0); fill_rrect(sx, sy, sw, sh, 10 * k, mix(bg, ink, .55f)); game_icon(g, x, sy + sh / 2, 90 * k, mix(bg, ink, .15f));
    if (game_locked(g)) text_c("LOCKED", x, sy + sh - 20 * k, 3.4f * k, bg, NULL); }
  /* control panel: a stick and two buttons */
  float py = sy + sh + 40 * k;
  pen_depth(z + .02f, 0); fill_rrect(x - w / 2 - 10 * k, py, w + 20 * k, 70 * k, 14 * k, mix(ink, bg, front ? .12f : .3f));
  pen_depth(z + .04f, 0); fill_circle(x - 70 * k, py + 36 * k, 14 * k, ink); fill_rrect(x - 74 * k, py + 2 * k, 8 * k, 34 * k, 4 * k, ink); fill_circle(x - 70 * k, py + 4 * k, 12 * k, pk);
  fill_circle(x + 40 * k, py + 34 * k, 15 * k, pk); fill_circle(x + 84 * k, py + 30 * k, 15 * k, bl);
  /* coin door */
  float cy = py + 110 * k; pen_depth(z + .02f, 0); fill_rrect(x - 60 * k, cy, 120 * k, 90 * k, 10 * k, mix(ink, bg, .2f));
  pen_depth(z + .04f, 0); fill_rect(x - 32 * k, cy + 20 * k, 10 * k, 28 * k, rgb(C_RED)); fill_rect(x + 22 * k, cy + 20 * k, 10 * k, 28 * k, rgb(C_RED));
  if (front && fmodf(T * 2, 2) < 1.3f) text_c("INSERT COIN", x, cy + 70 * k, 2.2f * k, rgb(C_YEL), NULL);
}
/* the picked game's live picture (or its high score table), squeezed into a screen rectangle */
static void cabinet_screen(int g, float sx, float sy, float sw, float sh) {
  Col ink = cINK(), bg = cBG(); float x = sx + sw / 2, k = sw / SCR_W;
  pen_depth(Z_MID, 0); fill_rect(sx, sy, sw, sh, bg);
  if (game_locked(g)) { text_c("LOCKED", x, sy + sh / 2, 4 * k, ink, NULL); return; }
  if (fmodf(demoT, 14) > 10) {   /* attract cycle: play, then the high scores */
    pen_depth(Z_MID + .02f, 0); fill_rect(sx, sy, sw, sh, ink); text_c("HIGH SCORES", x, sy + 22 * k, 2.4f * k, rgb(C_YEL), NULL);
    hs_table(g, 0, sx + 40 * k, sy + 44 * k, sw - 80 * k, 1.8f * k, bg, -1); return; }
  pen_save(); pen_translate(sx, sy); pen_scale(sw / VW, sh / VH); GAMES[g]->draw_top(); pen_restore();
}
#define FRONT_K .86f
#define ROOM_BASE 600.f
static void cabinet_room(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(), bl = cBLUE(), floorC = mix(bg, ink, .2f);
  carX += (lastGame - carX) * minf(1, .016f * 12);
  float fx = VW / 2 + (lastGame - carX) * 300, sx, sy, sw, sh; cab_screen_rect(fx, ROOM_BASE, FRONT_K, &sx, &sy, &sw, &sh);
  /* the live picture first; the room is then drawn around it, so nothing it spills shows */
  cabinet_screen(lastGame, sx, sy, sw, sh);
  pen_depth(Z_MID + .05f, 0);
  fill_rect(-300, -300, sx + 300, VH + 600, bg); fill_rect(sx + sw, -300, VW + 600, VH + 600, bg);
  fill_rect(sx, -300, sw, sy + 300, bg); fill_rect(sx, sy + sh, sw, VH + 300, bg);
  pen_depth(Z_MID + .06f, 0); fill_rect(-300, 470, VW + 600, 500, floorC);
  for (int i = 0; i < 9; i++) { float lx = VW / 2 + (i - 4) * 260 - fmodf(carX * 300, 260); fill_tri3(lx - 4, 470, lx + 4, 470, VW / 2 + (lx - VW / 2) * 1.8f, 700, mix(bg, ink, .3f)); }
  fill_rect(-300, 64, VW + 600, 8, pk); fill_rect(-300, 78, VW + 600, 4, bl);
  for (int pass = 0; pass < 2; pass++) for (int g = 0; g < GAME_COUNT; g++) {
    float off = g - carX, x = VW / 2 + off * 300; if (fabsf(x - VW / 2) > 800) continue;
    float w8 = maxf(0, 1 - fabsf(off)); bool front = g == lastGame; if (front != (pass == 1)) continue;
    if (front) cabinet(g, fx, ROOM_BASE, FRONT_K, Z_MID + .1f, true);
    else cabinet(g, x, ROOM_BASE - 10, lerpf(.6f, .78f, w8), Z_MID + .07f, false);
  }
  { char tb[24]; snprintf(tb, sizeof tb, "%d TICKETS", STAT[STT_TICKETS]); top_bar("PHILLY ARCADE", NULL); pen_depth(Z_POP + .02f, 0); text_at(tb, VW - 100 - text_width(tb) * 3, 24, 3, cBG()); }
  pen_depth(Z_POP + .02f, 0); smiley(VW - 50, 35, 48, rgb(C_YEL), rgb(C_INK), rgb(C_PINK));
}
/* in a game: the game inside a cabinet bezel, with a marquee, the coin counter and the high score */
static bool coined = true; static float coinT = 0;
static void bezel_begin(void) { if (!SET[S_CABINET]) return; pen_save(); pen_translate(50, 54); pen_scale(.9f, .9f); }
static void bezel_end(void) {
  if (!SET[S_CABINET]) return; pen_restore();
  Col ink = cINK(), pk = cPINK(), bl = cBLUE(); char b[32];
  pen_depth(Z_WIPE + .02f, 0);
  fill_rect(-300, -300, VW + 600, 354, ink); fill_rect(-300, 54, 350, VH, ink); fill_rect(950, 54, 350, VH, ink); fill_rect(-300, 594, VW + 600, 300, ink);
  pen_depth(Z_WIPE + .03f, 0); stroke_rrect(46, 50, 908, 548, 14, 5, mix(ink, cBG(), .3f));
  Col mq = fmodf(T * 3, 8) < 7.6f ? pk : bl; fill_rrect(250, 6, 500, 42, 12, mq); text_c(GAMES[gameId]->title, VW / 2, 27, minf(3.4f, 460.f / text_width(GAMES[gameId]->title)), on(mq), NULL);
  for (int i = 0; i < 10; i++) fill_circle(262 + i * 52.8f, 9, 2.5f, fmodf(T * 5 + i, 2) < 1 ? rgb(C_YEL) : rgb(0xFFFFFF));
  snprintf(b, sizeof b, "CREDITS %02d", STAT[STT_COINS] % 100); text_at(b, 14, 20, 2.2f, rgb(C_YEL));
  snprintf(b, sizeof b, "HI %d", HS[gameId][MODE][0].score > BESTM[gameId][MODE] ? HS[gameId][MODE][0].score : BESTM[gameId][MODE]); text_at(b, VW - 14 - text_width(b) * 2.2f, 20, 2.2f, rgb(C_YEL));
}
static void coin_draw(void) {
  if (coined && coinT <= 0) return;
  Col ink = cINK(); pen_depth(Z_WIPE + .06f, 0);
  if (!coined) { fill_rrect(VW / 2 - 260, VH / 2 - 90, 520, 180, 30, ink);
    if (fmodf(T * 2, 2) < 1.3f) text_c("INSERT COIN", VW / 2, VH / 2 - 30, 6, rgb(C_YEL), NULL);
    text_c("PRESS A", VW / 2, VH / 2 + 40, 3, rgb(0xFFFFFF), NULL); }
  else { char b[24]; snprintf(b, sizeof b, "CREDIT %02d", STAT[STT_COINS] % 100); fill_rrect(VW / 2 - 220, VH / 2 - 60, 440, 120, 30, ink);
    text_c(b, VW / 2, VH / 2 - 14, 5, rgb(C_YEL), NULL); text_c("PLAYER 1 START", VW / 2, VH / 2 + 32, 2.6f, rgb(0xFFFFFF), NULL); }
}
/* the high score entry: three letters, arcade style */
static char hsIni[4] = "AAA"; static int hsSlot = 0, hsRank = -1, hsScore = 0; static bool hsDone = false;
static void hiscore_update(const Input *in) {
  if (stateT < .4f) return;
  if (hsDone) { if ((in->down & (K_A | K_B | K_START)) || in->touchDown) { go(ST_RESULTS); sfx(SFX_SELECT); } return; }
  int d = 0; if (in->down & K_UP) d = 1; if (in->down & K_DOWN) d = -1;
  for (int i = 0; i < 3; i++) { if (hit(in, 24 + i * 82, 50, 70, 40)) { hsSlot = i; d = 1; } if (hit(in, 24 + i * 82, 140, 70, 40)) { hsSlot = i; d = -1; } }
  if (d) { char c = hsIni[hsSlot]; c = c == 'Z' && d > 0 ? 'A' : c == 'A' && d < 0 ? 'Z' : c + d; hsIni[hsSlot] = c; sfx(SFX_MOVE); }
  if ((in->down & K_LEFT) && hsSlot > 0) { hsSlot--; sfx(SFX_MOVE); } if ((in->down & K_RIGHT) && hsSlot < 2) { hsSlot++; sfx(SFX_MOVE); }
  if (in->down & K_B && hsSlot > 0) { hsSlot--; sfx(SFX_BACK); }
  bool ok = (in->down & (K_A | K_START)) || footer_hit(in) == 2 || hit(in, 266, 92, 48, 44);
  if (ok) { if (hsSlot < 2 && !(in->down & K_START)) { hsSlot++; sfx(SFX_SELECT); }
    else { hs_insert(gameId, MODE, hsIni, hsScore); hsDone = true; sfx(SFX_CLEAR); } }
}
static void hiscore_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[40];
  backdrop(T * 12, 0); top_bar(hsDone ? "HIGH SCORES" : "NEW HIGH SCORE!", MODES[gameId][MODE].name);
  pen_depth(Z_MID, 0); fill_rrect(200, 90, 600, 460, 36, ink);
  if (!hsDone) { snprintf(b, sizeof b, "%d", hsScore); text_c(b, VW / 2, 170, 9, rgb(C_YEL), NULL);
    snprintf(b, sizeof b, "YOU'RE #%d ON THE BOARD", hsRank + 1); text_c(b, VW / 2, 260, 3, bg, NULL);
    text_c("ENTER YOUR INITIALS", VW / 2, 310, 3, rd(pk, ink), NULL);
    for (int i = 0; i < 3; i++) { char c[2] = {hsIni[i], 0}; float x = VW / 2 - 130 + i * 130; pen_depth(Z_MID + .03f, 0);
      if (i == hsSlot) fill_rrect(x - 50, 350, 100, 130, 20, pk); text_c(c, x, 415, 10, i == hsSlot ? on(pk) : bg, NULL); } }
  else { pen_depth(Z_MID + .03f, 0); hs_table(gameId, MODE, 280, 130, 440, 5, bg, hsRank); }
}
static void hiscore_bottom(void) {
  Col ink = cINK(), pk = cPINK(); bot_head(hsDone ? "HALL OF FAME" : "INITIALS", NULL);
  if (hsDone) { text_c("YOU'RE ON THE BOARD.", BOT_W / 2, 100, 2, ink, NULL); footer("CONTINUE", NULL); return; }
  for (int i = 0; i < 3; i++) { float x = 24 + i * 82; char c[2] = {hsIni[i], 0}; bool s = i == hsSlot;
    fill_rrect(x, 50, 70, 40, 10, ink); shape(&MESH_TRI, x + 35, 70, 18, -(float)M_PI / 2, cBG(), false, 0);
    if (s) fill_rrect(x, 94, 70, 42, 10, pk); text_c(c, x + 35, 115, 4, s ? on(pk) : ink, NULL);
    fill_rrect(x, 140, 70, 40, 10, ink); shape(&MESH_TRI, x + 35, 160, 18, (float)M_PI / 2, cBG(), false, 0); }
  fill_rrect(266, 92, 48, 44, 10, pk); text_c("OK", 290, 114, 2.4f, on(pk), NULL);
  footer(hsSlot < 2 ? "NEXT" : "DONE", NULL); text_at("UP/DOWN: LETTER", 120, 225, 1, cBG());
}

/* ---------------- the game shelf ---------------- */
/* top screen: a row of game cards, the picked one forward in pink. bottom: about the game, PLAY, and four buttons */
static const char *MENU_BTN[7] = {"CUSTOMIZE", "SKILLS", "PRIZES", "DAILY", "AWARDS", "STATS", "SETTINGS"};
/* the shelf's seven buttons: four on top, three below */
static float mbx(int i) { return i < 4 ? 4 + i * 79 : 4 + (i - 4) * 105; }
static float mbw(int i) { return i < 4 ? 75 : 101; }
static float mby(int i) { return i < 4 ? 150 : 182; }
static int skTab = 0, skSel = 0, skGame = 0; static float skConfirm = 0;
static int prizeSel = 0, prizeScroll = 0; static float buyT = 0;
static int unlockSel = 0, unlockTab = 0, awardSel = 0, awardScroll = 0, statTab = 0;
static void open_modes(void) { modeSel = lastMode[lastGame]; mode_set(lastGame, modeSel); gameId = lastGame; GAMES[lastGame]->start(); go(ST_MODES); sfx(SFX_SELECT); }
static void menu_update(const Input *in, Frame *f) {
  int pg = lastGame, pb = menuBtn;
  if (in->down & (K_L | K_ZL)) lastGame = lastGame > 0 ? lastGame - 1 : lastGame;
  if (in->down & (K_R | K_ZR)) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame;
  if (menuBtn == 0) { if (in->down & K_LEFT) lastGame = lastGame > 0 ? lastGame - 1 : lastGame; if (in->down & K_RIGHT) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame; }
  else { int i = menuBtn - 1, lo = i < 4 ? 0 : 4, hi = i < 4 ? 3 : 6; if ((in->down & K_LEFT) && i > lo) menuBtn--; if ((in->down & K_RIGHT) && i < hi) menuBtn++; }
  if (in->down & K_DOWN) menuBtn = menuBtn == 0 ? 1 : menuBtn <= 4 ? 5 + (int)minf(2, menuBtn - 1) : menuBtn;
  if (in->down & K_UP) menuBtn = menuBtn >= 5 ? menuBtn - 4 : 0;
  if (in->down & K_X) { int g; do g = irand(GAME_COUNT); while (g == lastGame); lastGame = g; }
  { static int sx = -1; if (in->touchDown) sx = in->tx; if (!in->touching) sx = -1;
    if (sx >= 0 && in->touching && abs(in->tx - sx) > 50) { int d = in->tx < sx ? 1 : -1; lastGame = (int)clampf(lastGame + d, 0, GAME_COUNT - 1); sx = in->tx; } }
  if (hit(in, 0, 0, 44, 30)) lastGame = lastGame > 0 ? lastGame - 1 : lastGame;
  if (hit(in, BOT_W - 44, 0, 44, 30)) lastGame = lastGame < GAME_COUNT - 1 ? lastGame + 1 : lastGame;
  if (lastGame != pg || menuBtn != pb) sfx(SFX_MOVE);
  int act = -1;
  if (in->down & (K_A | K_START)) act = menuBtn;
  if (in->down & K_Y) act = 1;
  if (hit(in, 14, 108, 292, 38)) act = 0;
  for (int i = 0; i < 7; i++) if (hit(in, mbx(i), mby(i), mbw(i), 29)) act = 1 + i;
  if (in->down & K_SELECT) f->quit = true;
  if (act < 0) return;
  menuBtn = act;
  if (act == 0 && game_locked(lastGame)) { sfx(SFX_BACK); if (toastN < 12) snprintf(toastQ[toastN++], 48, "FINISH IT IN FLAPPY STORY FIRST"); return; }
  if (act == 0) open_modes();
  else if (act == 1) { unlockSel = 0; go(ST_UNLOCKS); sfx(SFX_SELECT); }
  else if (act == 2) { skTab = 0; skSel = 0; skGame = lastGame; skConfirm = 0; go(ST_SKILLS); sfx(SFX_SELECT); }
  else if (act == 3) { prizeSel = 0; prizeScroll = 0; go(ST_PRIZES); sfx(SFX_SELECT); }
  else if (act == 4) { go(ST_DAILY); sfx(SFX_SELECT); }
  else if (act == 5) { awardSel = 0; awardScroll = 0; go(ST_AWARDS); sfx(SFX_SELECT); }
  else if (act == 6) { statTab = lastGame + 1; go(ST_STATS); sfx(SFX_SELECT); }
  else { setPage = 0; setRow = 0; go(ST_SETTINGS); sfx(SFX_SELECT); }
}
static void menu_bottom(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(); char b[40]; int g = lastGame;
  bot_head("", NULL); text_c(GAMES[g]->title, BOT_W / 2, 15, 2, bg, NULL);
  if (g > 0) shape(&MESH_TRI, 16, 15, 14, (float)M_PI, bg, false, 0); if (g < GAME_COUNT - 1) shape(&MESH_TRI, BOT_W - 16, 15, 14, 0, bg, false, 0);
  if (game_locked(g)) { static const char *P[5] = {"THE SHOOTER", "THE RHYTHM GAME", "THE RPG", "THE DATING SIM", "THE TEXT ADVENTURE"};
    text_at("LOCKED. FINISH", 14, 40, 2, ink); snprintf(b, sizeof b, "%s IN FLAPPY STORY.", P[g - G_SHOOT]); text_at(b, 14, 58, minf(2, 292.f / text_width(b)), ink); }
  else { text_at(DESC[g][0], 14, 40, minf(2, 292.f / text_width(DESC[g][0])), ink); text_at(DESC[g][1], 14, 58, minf(2, 292.f / text_width(DESC[g][1])), ink); }
  int left = unlocks_left(g); if (left) snprintf(b, sizeof b, "%d UNLOCK%s LEFT", left, left > 1 ? "S" : ""); else snprintf(b, sizeof b, "BEST %d", best_any(g));
  fill_rrect(14, 80, 142, 24, 12, ink); text_c(b, 85, 92, 1, bg, NULL);
  snprintf(b, sizeof b, "PLAYED %d", PLAYED[g]); fill_rrect(164, 80, 142, 24, 12, ink); text_c(b, 235, 92, 1, bg, NULL);
  bool ps = menuBtn == 0; fill_rrect(14, 108, 292, 38, 14, ps ? pink : bg); if (!ps) stroke_rrect(15, 109, 290, 36, 14, 3, ink);
  { Col pc = ps ? on(pink) : ink; shape(&MESH_TRI, 112, 127, 22, 0, pc, false, 0); text_at("PLAY", 136, 118, 3, pc); }
  for (int i = 0; i < 7; i++) { float x = mbx(i), y = mby(i), w = mbw(i); bool s = menuBtn == 1 + i;
    if (s) fill_rrect(x, y, w, 29, 9, pink); else stroke_rrect(x + 1, y + 1, w - 2, 27, 9, 2, ink);
    text_c(MENU_BTN[i], x + w / 2, y + 14.5f, minf(1.4f, (w - 10) / text_width(MENU_BTN[i])), s ? on(pink) : ink, NULL);
    if (i == 1 && (player_points() > 0 || game_points(lastGame) > 0) && !s) fill_circle(x + w - 6, y + 5, 5, pink); }
  footer("SELECT", NULL); text_at("L/R: GAME   X: RANDOM   Y: CUSTOMIZE", 10, 225, 1, bg);
}

/* ---------------- tickets: every run pays out, the prize counter spends them ---------------- */
static int runTickets = 0; static bool runDaily = false;
static int tickets_for(int g, int score);
/* what a run pays: tickets (with FAN, LUCKY, JACKPOT and COLLECTOR) and XP for you and the game */
static void run_rewards(int sc) {
  int g = gameId, base = tickets_for(g, sc); float t = base;
  if (gperk(g, 0)) t *= 1.25f;
  if (ptree(PT_LUCKY)) t *= 1.15f;
  bool jack = ptree(PT_JACKPOT) && irand(10) == 0; if (jack) { t *= 3; STAT[STT_JACKPOTS]++; if (toastN < 12) snprintf(toastQ[toastN++], 48, "JACKPOT! TRIPLE TICKETS"); }
  if (ptree(PT_COLLECT)) t += maxf(0, STAT[STT_POWER] - runPower0);
  runTickets = (int)(t + .5f); STAT[STT_TICKETS] += runTickets;
  runXP = (int)((10 + base * 3) * (ptree(PT_STUDY) ? 1.25f : 1));
  int pl = player_level(), gl = game_level(g);
  STAT[STT_XP] += runXP; GXP[g] += runXP;
  if (player_level() > pl && toastN < 12) snprintf(toastQ[toastN++], 48, "YOU HIT LEVEL %d! NEW SKILL POINT", player_level());
  if (game_level(g) > gl && toastN < 12) snprintf(toastQ[toastN++], 48, "%s LEVEL %d! NEW SKILL POINT", SHORT[g], game_level(g));
}
static int tickets_for(int g, int score) {
  static const int DIV[GAME_COUNT] = {4, 4, 15, 3, 2, 400, 800, 80, 1, 4, 12, 3, 3, 60, 8, 15, 15, 120, 200, 200};
  if (score <= 0) return 1; int t = 1 + score / DIV[g]; return t > 60 ? 60 : t;
}
/* ---------------- daily challenge: one game, one mode, one target, the same for everyone on that day ---------------- */
typedef struct { int game, mode, target; } Daily;
static Daily daily_today(void) {
  int roll = STAT[STT_REROLL_DAY] == plat_day() ? STAT[STT_REROLLS] : 0;   /* REROLL perk */
  uint32_t h = (uint32_t)plat_day() * 2654435761u + 977 + roll * 7919u; Daily c; c.game = (h >> 7) % FIRST_GENRE;
  h = h * 1103515245u + 12345; int nm = c.game == G_FLAPPY ? 3 : mode_count(c.game); c.mode = (h >> 9) % nm;
  static const int T[FIRST_GENRE][3] = {{15, 15, 10}, {20, 25, 15}, {40, 80, 150}, {15, 15, 12}, {8, 8, 20}, {2000, 3000, 1500}, {1500, 2000, 3000}, {500, 400, 500}, {7, 6, 6},
    {50, 25, 60}, {200, 150, 200}, {40, 40, 40}, {30, 20, 30}, {1500, 800, 2500}, {60, 60, 60}};
  h = h * 1103515245u + 12345; float k = .8f + ((h >> 10) % 100) / 100.f * .6f; c.target = (int)(T[c.game][c.mode] * k); if (c.target < 2) c.target = 2;
  return c;
}
static bool daily_done(void) { return STAT[STT_DAILY_DAY] == plat_day(); }
static int daily_reward(int streak) { return (50 + 10 * (streak > 10 ? 10 : streak)) * (ptree(PT_DOUBLE) ? 2 : 1); }
/* the streak carries on from yesterday, or from the day before with STREAK SAVER */
static bool streak_alive(int last, int today) { return last == today - 1 || (ptree(PT_SAVER) && last == today - 2); }
static void daily_check(int g, int m, int score) {
  Daily c = daily_today(); if (daily_done() || g != c.game || m != c.mode || score < c.target) return;
  int d = plat_day(); STAT[STT_DAILY_STREAK] = streak_alive(STAT[STT_DAILY_DAY], d) ? STAT[STT_DAILY_STREAK] + 1 : 1; STAT[STT_DAILY_DAY] = d;
  if (STAT[STT_DAILY_STREAK] > STAT[STT_DAILY_BEST]) STAT[STT_DAILY_BEST] = STAT[STT_DAILY_STREAK];
  STAT[STT_TICKETS] += daily_reward(STAT[STT_DAILY_STREAK]); runDaily = true; settings_save();
}
static void daily_update(const Input *in) {
  Daily c = daily_today();
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); return; }
  if (in->down & K_X) {
    if (!ptree(PT_REROLL)) { sfx(SFX_BACK); if (toastN < 12) snprintf(toastQ[toastN++], 48, "LEARN REROLL IN THE SKILL TREE"); }
    else if (daily_done() || (STAT[STT_REROLL_DAY] == plat_day() && STAT[STT_REROLLS] > 0)) { sfx(SFX_BACK); if (toastN < 12) snprintf(toastQ[toastN++], 48, "ONE REROLL A DAY"); }
    else { STAT[STT_REROLL_DAY] = plat_day(); STAT[STT_REROLLS] = 1; settings_save(); sfx(SFX_GRAB); if (toastN < 12) snprintf(toastQ[toastN++], 48, "NEW CHALLENGE!"); }
    return; }
  if ((in->down & K_A) || footer_hit(in) == 2 || hit(in, 14, 150, 292, 54)) { lastGame = gameId = c.game; modeSel = c.mode; lastMode[c.game] = c.mode; mode_set(c.game, c.mode); GAMES[c.game]->start(); sfx(SFX_SELECT); coined = SET[S_CABINET] == 0; go_wipe(ST_GAME); }
}
static void daily_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); Daily c = daily_today(); char b[64]; bool done = daily_done();
  backdrop(T * 12, 0); top_bar("DAILY CHALLENGE", NULL);
  pen_depth(Z_MID, 0); fill_rrect(70, 110, 860, 380, 44, ink);
  pen_depth(Z_MID + .06f, 0); fill_rrect(110, 150, 220, 220, 36, pk); game_icon(c.game, 220, 260, 150, on(pk));
  text_at(GAMES[c.game]->title, 370, 160, minf(5, 520.f / text_width(GAMES[c.game]->title)), bg);
  snprintf(b, sizeof b, "MODE: %s", MODES[c.game][c.mode].name); text_at(b, 370, 220, 3, rd(pk, ink));
  snprintf(b, sizeof b, "SCORE %d", c.target); text_at(b, 370, 270, 6, bg);
  int streak = (STAT[STT_DAILY_DAY] == plat_day() || streak_alive(STAT[STT_DAILY_DAY], plat_day())) ? STAT[STT_DAILY_STREAK] : 0;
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

/* ---------------- skill trees ---------------- */
static const char *BRANCH[3] = {"TICKETS", "DAILY", "XP"};
static void sk_try(void) {
  bool can = skTab ? gperk_can(skGame, skSel) : ptree_can(skSel), owned = skTab ? gperk(skGame, skSel) : ptree(skSel);
  int tier = skTab ? skSel : skSel % 3, pts = skTab ? game_points(skGame) : player_points();
  const char *why = owned ? "ALREADY LEARNED" : (tier > 0 && !(skTab ? gperk(skGame, skSel - 1) : ptree(skSel - 1))) ? "LEARN THE ONE BEFORE IT FIRST" : pts < perk_cost(tier) ? "NOT ENOUGH SKILL POINTS" : NULL;
  if (!can) { sfx(SFX_BACK); if (why && toastN < 12) snprintf(toastQ[toastN++], 48, "%s", why); return; }
  if (skConfirm <= 0) { skConfirm = 2.5f; sfx(SFX_CLICK); return; }
  if (skTab ? gperk_buy(skGame, skSel) : ptree_buy(skSel)) { skConfirm = 0; sfx(SFX_CLEAR);
    if (toastN < 12) snprintf(toastQ[toastN++], 48, "LEARNED: %s", skTab ? GTREE[skGame][skSel].name : PTREE[skSel].name); }
}
static float sk_nx(int i) { return skTab ? 6 + i * 104 : 6 + (i / 3) * 104; }
static float sk_ny(int i) { return skTab ? 76 : 66 + (i % 3) * 40; }
static float sk_nh(void) { return skTab ? 80 : 34; }
static void skills_update(const Input *in, float dt) {
  int p = skSel, pt = skTab, pg = skGame; if (skConfirm > 0) skConfirm -= dt;
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); return; }
  if ((in->down & K_X) || hit(in, 6, 34, 150, 24) || hit(in, 164, 34, 150, 24)) { int want = in->touchDown ? in->tx >= 160 : !skTab; if (want != skTab) { skTab = want; skSel = 0; } }
  if (skTab) {
    if (in->down & K_LEFT) skSel = skSel > 0 ? skSel - 1 : 0; if (in->down & K_RIGHT) skSel = skSel < 2 ? skSel + 1 : 2;
    if (in->down & (K_L | K_UP)) skGame = (skGame + GAME_COUNT - 1) % GAME_COUNT; if (in->down & (K_R | K_DOWN)) skGame = (skGame + 1) % GAME_COUNT;
  } else {
    int b = skSel / 3, t = skSel % 3;
    if (in->down & K_LEFT) b = b > 0 ? b - 1 : 0; if (in->down & K_RIGHT) b = b < 2 ? b + 1 : 2;
    if (in->down & K_UP) t = t > 0 ? t - 1 : 0; if (in->down & K_DOWN) t = t < 2 ? t + 1 : 2;
    skSel = b * 3 + t;
  }
  int n = skTab ? 3 : PT_COUNT;
  for (int i = 0; i < n; i++) if (hit(in, sk_nx(i), sk_ny(i), 100, sk_nh())) { if (skSel == i) sk_try(); skSel = i; }
  if (p != skSel || pt != skTab || pg != skGame) { skConfirm = 0; sfx(SFX_MOVE); }
  if ((in->down & K_A) || footer_hit(in) == 2) sk_try();
}
static void skills_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[64];
  backdrop(T * 12, 0);
  int lv = skTab ? game_level(skGame) : player_level(), xp = skTab ? GXP[skGame] : STAT[STT_XP], base = skTab ? GXP_BASE : PXP_BASE;
  int pts = skTab ? game_points(skGame) : player_points();
  snprintf(b, sizeof b, "%d POINT%s", pts, pts == 1 ? "" : "S"); top_bar(skTab ? GAMES[skGame]->title : "YOUR SKILL TREE", b);
  /* the tree: nodes joined by lines, learned ones solid */
  int n = skTab ? 3 : PT_COUNT;
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) {   /* lines first, then the nodes over them */
    float x = skTab ? 140 + i * 150 : 110 + (i / 3) * 160, y = skTab ? 300 : 175 + (i % 3) * 130;
    bool own = skTab ? gperk(skGame, i) : ptree(i), can = skTab ? gperk_can(skGame, i) : ptree_can(i), sel = i == skSel;
    if (pass == 0) { if ((skTab ? i > 0 : i % 3 > 0)) { float px = skTab ? x - 150 : x, py = skTab ? y : y - 130; pen_depth(Z_BACK, 0);
      if (skTab) fill_rect(px, py - 5, 150, 10, own ? pk : tint(.3f)); else fill_rect(px - 5, py, 10, 130, own ? pk : tint(.3f)); } continue; }
    pen_depth(sel ? Z_PLAYER : Z_MID, 0); float r = sel ? 52 : 44;
    if (own) fill_circle(x, y, r, pk); else { fill_circle(x, y, r, can ? ink : tint(.25f)); fill_circle(x, y, r - 6, bg); }
    if (sel) { pen_depth(Z_PLAYER + .02f, 0); stroke_rrect(x - r - 10, y - r - 10, (r + 10) * 2, (r + 10) * 2, r + 10, 5, ink); }
    snprintf(b, sizeof b, "%d", perk_cost(skTab ? i : i % 3)); pen_depth(Z_PLAYER + .03f, 0); text_c(own ? "OK" : b, x, y, 4, own ? on(pk) : can ? ink : tint(.5f), NULL);
    if (!skTab && i % 3 == 0) { pen_depth(Z_MID, 0); text_c(BRANCH[i / 3], x, 104, 3, ink, NULL); }
  }
  /* what the selected one does */
  const Perk *pp = skTab ? &GTREE[skGame][skSel] : &PTREE[skSel]; float dx = skTab ? 500 : 560, dw = skTab ? 460 : 400, dy = skTab ? 420 : 150;
  if (skTab) dx = 40, dw = 920;
  pen_depth(Z_MID, 0); fill_rrect(dx, dy, dw, skTab ? 120 : 250, 30, ink);
  pen_depth(Z_MID + .03f, 0); text_at(pp->name, dx + 24, dy + 20, minf(5, (dw - 48) / text_width(pp->name)), bg);
  { /* the description, on two lines if it doesn't fit */
    float u = skTab ? 3 : 2.6f, mw = dw - 48; const char *d = pp->desc;
    if (text_width(d) * u <= mw) text_at(d, dx + 24, dy + 66, u, rd(pk, ink));
    else { char l1[64], l2[64]; int n = (int)strlen(d), cut = -1; for (int k = 0; k < n; k++) if (d[k] == ' ' && (cut < 0 || abs(k - n / 2) < abs(cut - n / 2))) cut = k;
      snprintf(l1, sizeof l1, "%.*s", cut, d); snprintf(l2, sizeof l2, "%s", d + cut + 1); float uu = minf(u, mw / maxf(text_width(l1), text_width(l2)));
      text_at(l1, dx + 24, dy + 66, uu, rd(pk, ink)); text_at(l2, dx + 24, dy + 66 + uu * 10, uu, rd(pk, ink)); } }
  bool own = skTab ? gperk(skGame, skSel) : ptree(skSel);
  if (!skTab) { snprintf(b, sizeof b, own ? "LEARNED" : "COSTS %d POINT%s", perk_cost(skSel % 3), skSel % 3 ? "S" : ""); text_at(b, dx + 24, dy + 190, 3, bg); }
  /* level and XP */
  int have = xp - level_need(lv, base), need = level_need(lv + 1, base) - level_need(lv, base);
  float ly = skTab ? 130 : 440, lx = skTab ? 40 : 560, lw = skTab ? 920 : 400;
  pen_depth(Z_MID, 0); snprintf(b, sizeof b, "LEVEL %d", lv); text_at(b, lx, ly, 4, ink);
  snprintf(b, sizeof b, "%d / %d XP", have, need); text_at(b, lx + lw - text_width(b) * 2.4f, ly + 6, 2.4f, ink);
  fill_rrect(lx, ly + 42, lw, 22, 11, tint(.25f)); fill_rrect(lx, ly + 42, maxf(22, lw * minf(1, (float)have / need)), 22, 11, pk);
  if (skConfirm > 0) pill("PRESS A AGAIN TO LEARN", 560, 4, pk, ink);
}
static void skills_bottom(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[40];
  int pts = skTab ? game_points(skGame) : player_points(); snprintf(b, sizeof b, "%d PTS", pts); bot_head("SKILLS", b);
  snprintf(b, sizeof b, "YOU  LV %d", player_level());
  if (!skTab) fill_rrect(6, 34, 150, 24, 12, pk); else stroke_rrect(7, 35, 148, 22, 12, 2, ink); text_c(b, 81, 46, 1.2f, skTab ? ink : on(pk), NULL);
  snprintf(b, sizeof b, "%s  LV %d", SHORT[skGame], game_level(skGame));
  if (skTab) fill_rrect(164, 34, 150, 24, 12, pk); else stroke_rrect(165, 35, 148, 22, 12, 2, ink); text_c(b, 239, 46, minf(1.2f, 140.f / text_width(b)), skTab ? on(pk) : ink, NULL);
  int n = skTab ? 3 : PT_COUNT;
  for (int i = 0; i < n; i++) { float x = sk_nx(i), y = sk_ny(i), h = sk_nh(); bool own = skTab ? gperk(skGame, i) : ptree(i), can = skTab ? gperk_can(skGame, i) : ptree_can(i), sel = i == skSel;
    const char *nm = skTab ? GTREE[skGame][i].name : PTREE[i].name;
    if (sel) fill_rrect(x, y, 100, h, 9, pk); else if (own) fill_rrect(x, y, 100, h, 9, ink); else stroke_rrect(x + 1, y + 1, 98, h - 2, 9, 2, can ? ink : tint(.35f));
    Col tc = sel ? on(pk) : own ? bg : can ? ink : tint(.5f);
    text_c(nm, x + 50, y + h / 2 - (skTab ? 8 : 4), minf(1.3f, 90.f / text_width(nm)), tc, NULL);
    snprintf(b, sizeof b, own ? "LEARNED" : "%d PT%s", perk_cost(skTab ? i : i % 3), (skTab ? i : i % 3) ? "S" : "");
    text_c(b, x + 50, y + h / 2 + (skTab ? 10 : 7), 1, tc, NULL); }
  if (skTab) text_c("L/R OR UP/DOWN: OTHER GAMES", BOT_W / 2, 176, 1, ink, NULL);
  footer("LEARN", "BACK"); text_at("X: SWITCH TREE", 120, 225, 1, bg);
}

/* ---------------- the claw machine ----------------
   30 tickets a go. Move the claw, drop it, and whatever it holds onto by the time it reaches the chute is yours:
   a roll of tickets, an XP pack, or (rarely) a mystery capsule with something you haven't unlocked yet. */
#define CLAW_COST 30
#define PIT_Y 520.f
#define CHUTE_X 880.f
enum { CK_TIX, CK_BIGTIX, CK_XP, CK_MYSTERY, CK_KINDS };
typedef struct { float x, y, vy; int kind; } ClawItem;
enum { CL_IDLE, CL_AIM, CL_DROP, CL_GRAB, CL_LIFT, CL_CARRY, CL_OPEN };
static struct { int phase; float x, y, t, aimT; int held; ClawItem it[9]; char last[48]; bool init; } CL;
static int prize_list(int *out);
static int claw_kind(void) { float r = frand(); return r < .07f ? CK_MYSTERY : r < .25f ? CK_BIGTIX : r < .5f ? CK_XP : CK_TIX; }
static void claw_open(void) {
  if (!CL.init) { CL.init = true; for (int i = 0; i < 9; i++) CL.it[i] = (ClawItem){120 + i * 76 + frand() * 20, PIT_Y, 0, claw_kind()}; snprintf(CL.last, sizeof CL.last, "GOOD LUCK"); }
  CL.phase = CL_IDLE; CL.x = 400; CL.y = 110; CL.held = -1; go(ST_CLAW); sfx(SFX_SELECT);
}
static void claw_win(int i) {
  ClawItem *c = &CL.it[i]; int L[64], n = prize_list(L);
  switch (c->kind) {
    case CK_TIX: { int t = 20 + irand(30); STAT[STT_TICKETS] += t; snprintf(CL.last, sizeof CL.last, "%d TICKETS", t); } break;
    case CK_BIGTIX: { int t = 80 + irand(70); STAT[STT_TICKETS] += t; snprintf(CL.last, sizeof CL.last, "BIG ROLL: %d TICKETS", t); } break;
    case CK_XP: STAT[STT_XP] += 120; snprintf(CL.last, sizeof CL.last, "XP PACK: +120 XP"); break;
    default: if (n) { int u = L[irand(n)]; unlock_give(u); static const char *K[UK_KINDS] = {"COLOR", "BACKGROUND", "SHAPE", "BURSTS", "WIPE"};
        snprintf(CL.last, sizeof CL.last, "MYSTERY: %s %s", unlock_name(u), K[UNLOCKS[u].kind]); }
      else { STAT[STT_TICKETS] += 200; snprintf(CL.last, sizeof CL.last, "MYSTERY: 200 TICKETS"); } break;
  }
  if (toastN < 12) snprintf(toastQ[toastN++], 48, "YOU WON: %s", CL.last);
  sfx(SFX_CLEAR); settings_save();
  *c = (ClawItem){140 + frand() * 640, -40, 0, claw_kind()};   /* a new prize drops into the pit */
}
static void claw_update(const Input *in, float dt) {
  CL.t += dt;
  for (int i = 0; i < 9; i++) { ClawItem *c = &CL.it[i]; if (i == CL.held) continue; if (c->y < PIT_Y) { c->vy += 1400 * dt; c->y = minf(PIT_Y, c->y + c->vy * dt); if (c->y >= PIT_Y) c->vy = 0; } }
  if (CL.phase == CL_IDLE) {
    if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_PRIZES); sfx(SFX_BACK); return; }
    if ((in->down & K_A) || footer_hit(in) == 2) {
      if (STAT[STT_TICKETS] < CLAW_COST) { sfx(SFX_BACK); if (toastN < 12) snprintf(toastQ[toastN++], 48, "A GO COSTS %d TICKETS", CLAW_COST); return; }
      STAT[STT_TICKETS] -= CLAW_COST; settings_save(); CL.phase = CL_AIM; CL.aimT = 10; sfx(SFX_GRAB); }
    return;
  }
  if (CL.phase == CL_AIM) {
    float mv = ((in->held & K_RIGHT) ? 1.f : 0.f) - ((in->held & K_LEFT) ? 1.f : 0.f); CL.x = clampf(CL.x + mv * 330 * dt, 110, 800);
    if (in->touching) CL.x = clampf(CL.x + (in->tx / (float)BOT_W * 690 + 110 - CL.x) * minf(1, dt * 8), 110, 800);
    CL.aimT -= dt;
    if ((in->down & (K_A | K_DOWN)) || footer_hit(in) == 2 || (in->touchUp && in->ty < 200) || CL.aimT <= 0) { CL.phase = CL_DROP; sfx(SFX_DROP); }
    return;
  }
  if (CL.phase == CL_DROP) { CL.y += 360 * dt; bool touch = CL.y >= PIT_Y - 30;
    for (int i = 0; i < 9; i++) if (fabsf(CL.it[i].x - CL.x) < 34 && CL.y >= CL.it[i].y - 34) touch = true;
    if (touch) { CL.phase = CL_GRAB; CL.t = 0; } return; }
  if (CL.phase == CL_GRAB) { if (CL.t > .4f) {
      int best = -1; float bd = 1e9f; for (int i = 0; i < 9; i++) { float d = fabsf(CL.it[i].x - CL.x); if (d < 46 && d < bd && CL.it[i].y > CL.y - 10) { bd = d; best = i; } }
      if (best >= 0 && frand() < 1 - bd / 46 * .55f) { CL.held = best; sfx(SFX_GRAB); } else sfx(SFX_BLIP);
      CL.phase = CL_LIFT; } return; }
  if (CL.phase == CL_LIFT) { CL.y -= 300 * dt; if (CL.held >= 0) { CL.it[CL.held].x = CL.x; CL.it[CL.held].y = CL.y + 40; }
    if (CL.y <= 110) { CL.y = 110; CL.phase = CL.held >= 0 ? CL_CARRY : CL_IDLE; if (CL.held < 0) snprintf(CL.last, sizeof CL.last, "SO CLOSE. TRY AGAIN"); } return; }
  if (CL.phase == CL_CARRY) { CL.x += 260 * dt; ClawItem *c = &CL.it[CL.held]; c->x = CL.x; c->y = CL.y + 40;
    if (frand() < dt * .45f) { int i = CL.held; CL.held = -1; CL.phase = CL_OPEN; CL.t = 0;
      if (c->x > 800) { claw_win(i); return; }   /* it slipped, but into the chute: still yours */
      c->vy = 0; snprintf(CL.last, sizeof CL.last, "IT SLIPPED!"); sfx(SFX_DROP); return; }
    if (CL.x >= CHUTE_X) { int i = CL.held; CL.held = -1; claw_win(i); CL.phase = CL_OPEN; CL.t = 0; } return; }
  if (CL.phase == CL_OPEN) { if (CL.t > .5f) { CL.x += (400 - CL.x) * minf(1, dt * 4); if (fabsf(CL.x - 400) < 4) CL.phase = CL_IDLE; } }
}
static void claw_item(const ClawItem *c, float x, float y) {
  Col ink = cINK();
  switch (c->kind) {
    case CK_TIX: fill_rrect(x - 26, y - 18, 52, 36, 6, cPINK()); text_c("TIX", x, y, 2, ink, NULL); break;
    case CK_BIGTIX: fill_circle(x, y, 30, cPINK()); fill_circle(x, y, 14, cBG()); break;
    case CK_XP: fill_rrect(x - 28, y - 22, 56, 44, 10, cBLUE()); text_c("XP", x, y, 2.6f, ink, NULL); break;
    default: fill_circle(x, y, 28, rgb(C_YEL)); fill_circle(x, y + 6, 28, cPINK()); fill_rect(x - 28, y - 2, 56, 6, ink); text_c("?", x, y - 12, 2.4f, ink, NULL); break;
  }
}
static void claw_top(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(), bl = cBLUE(); char b[32];
  backdrop(T * 12, 0); snprintf(b, sizeof b, "%d", STAT[STT_TICKETS]); top_bar("CLAW MACHINE", b);
  /* the cabinet and glass */
  pen_depth(Z_BACK, 0); fill_rrect(40, 70, 920, 540, 30, ink); fill_rect(70, 96, 860, 470, mix(bg, bl, .25f));
  for (int i = 0; i < 6; i++) fill_rect(100 + i * 150, 96, 10, 470, mix(bg, bl, .12f));
  /* the chute */
  fill_rect(830, 380, 100, 190, ink); fill_rect(820, 370, 10, 200, mix(ink, bg, .3f)); text_c("PRIZE", 880, 470, 2.6f, rgb(C_YEL), NULL);
  for (int i = 0; i < 9; i++) if (i != CL.held) { pen_depth(Z_MID, 0); claw_item(&CL.it[i], CL.it[i].x, CL.it[i].y); }
  /* the claw: rail, cable, head, prongs */
  pen_depth(Z_MID + .02f, 0); fill_rect(70, 96, 860, 12, mix(ink, bg, .4f)); fill_rect(CL.x - 3, 100, 6, CL.y - 100, ink);
  float open = (CL.phase == CL_DROP || CL.phase == CL_IDLE || CL.phase == CL_AIM || (CL.phase == CL_OPEN && CL.t < .3f)) ? 1 : CL.phase == CL_GRAB ? 1 - minf(1, CL.t / .3f) : 0;
  pen_depth(Z_PLAYER, 0); fill_rrect(CL.x - 26, CL.y - 10, 52, 22, 8, pk);
  for (int s = -1; s <= 1; s += 2) { float a = s * (.25f + open * .55f); fill_tri3(CL.x + s * 18, CL.y + 8, CL.x + s * 26, CL.y + 8, CL.x + s * 22 + sinf(a) * 44, CL.y + 8 + cosf(a) * 44, ink); }
  if (CL.held >= 0) { pen_depth(Z_PLAYER + .01f, 0); claw_item(&CL.it[CL.held], CL.it[CL.held].x, CL.it[CL.held].y); }
  if (CL.phase == CL_AIM) { snprintf(b, sizeof b, "%d", (int)ceilf(CL.aimT)); pen_depth(Z_POP, 0); text_c(b, 140, 150, 6, rgb(C_YEL), &ink); }
}
static void claw_bottom(void) {
  Col ink = cINK(), pk = cPINK(); char b[48]; snprintf(b, sizeof b, "%d TICKETS", STAT[STT_TICKETS]); bot_head("CLAW", b);
  text_c(CL.last, BOT_W / 2, 52, minf(2, 300.f / text_width(CL.last)), ink, NULL);
  const char *h = CL.phase == CL_IDLE ? "A: PLAY" : CL.phase == CL_AIM ? "LEFT/RIGHT OR DRAG, A TO DROP" : "...";
  text_c(h, BOT_W / 2, 84, minf(1.6f, 300.f / text_width(h)), ink, NULL);
  fill_rrect(14, 110, 292, 60, 18, CL.phase == CL_IDLE ? pk : tint(.25f)); snprintf(b, sizeof b, "PLAY  %d TICKETS", CLAW_COST); text_c(b, BOT_W / 2, 140, 2.4f, CL.phase == CL_IDLE ? on(pk) : ink, NULL);
  text_c("TICKETS, XP PACKS, AND RARE MYSTERY CAPSULES", BOT_W / 2, 190, 1, ink, NULL);
  footer(CL.phase == CL_IDLE ? "PLAY" : "DROP", CL.phase == CL_IDLE ? "BACK" : NULL);
}

/* ---------------- the prize counter ---------------- */
static int prize_list(int *out) { int n = 0; for (int i = 0; i < UNLOCK_COUNT; i++) if (!unlock_has(i)) out[n++] = i; return n; }
static const char *KINDN[UK_KINDS] = {"COLOR", "BACKGROUND", "SHAPE", "BURSTS", "WIPE"};
static void prizes_update(const Input *in) {
  int L[64], n = prize_list(L); if (buyT > 0) buyT -= .016f;
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) { go(ST_MENU); sfx(SFX_BACK); return; }
  if ((in->down & K_X) || hit(in, 160, 0, 160, 30)) { claw_open(); return; }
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
  footer(n ? "BUY" : "", "BACK"); text_at("X: CLAW", 110, 225, 1, cBG());
}

/* ---------------- modes ---------------- */
static void modes_update(const Input *in) {
  int pm = modeSel;
  int nm = mode_count(lastGame); float rs = nm > 3 ? 42 : 50, rh = nm > 3 ? 38 : 44;
  if (in->down & K_DOWN) modeSel = (modeSel + 1) % nm;
  if (in->down & K_UP) modeSel = (modeSel + nm - 1) % nm;
  bool play = in->down & (K_A | K_START);
  for (int i = 0; i < nm; i++) if (hit(in, 10, 38 + i * rs, 300, rh)) { if (modeSel == i) play = true; modeSel = i; }
  if (footer_hit(in) == 2) play = true;
  if (modeSel != pm) { sfx(SFX_MOVE); mode_set(lastGame, modeSel); GAMES[lastGame]->start(); }
  if ((in->down & K_B) || footer_hit(in) == 1) { mode_set(lastGame, lastMode[lastGame]); go(ST_MENU); menuBtn = 0; sfx(SFX_BACK); return; }
  if (play) { sfx(SFX_SELECT); coined = SET[S_CABINET] == 0; go_wipe(ST_GAME); }
}
static void modes_top(void) { GAMES[lastGame]->draw_top(); top_bar(GAMES[lastGame]->title, NULL);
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
static void pause_update(const Input *in) {
  int act = -1;
  if (in->down & K_DOWN) { pauseSel = (pauseSel + 1) % 3; sfx(SFX_MOVE); }
  if (in->down & K_UP) { pauseSel = (pauseSel + 2) % 3; sfx(SFX_MOVE); }
  if (in->down & K_A) act = pauseSel;
  if ((in->down & (K_B | K_START)) || footer_hit(in) == 1) act = 0;
  if (hit(in, 10, 40, 300, 70)) act = 0; if (hit(in, 10, 120, 300, 42)) act = 1; if (hit(in, 10, 168, 300, 42)) act = 2;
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
  if ((in->down & (K_A | K_START)) || footer_hit(in) == 2 || hit(in, 10, 146, 196, 60)) { begin_game(); go(ST_GAME); sfx(SFX_SELECT); }
  else if ((in->down & K_B) || footer_hit(in) == 1 || hit(in, 215, 146, 95, 60)) { go_wipe(ST_MENU); sfx(SFX_BACK); }
}
static void results_top(void) {
  Col ink = cINK(), pk = cPINK(); char b[48]; int sc = GAMES[gameId]->score();
  backdrop(T * 12, 0);
  for (int i = 0; i < 14; i++) { float a = i * .45f + T * .15f, r = 260 + (i % 3) * 50, yy = 300 + sinf(a) * r * .8f;
    if (fabsf(yy - 505) < 45 || fabsf(yy - 420) < 40 || yy < 80) continue;
    pen_depth(Z_BACK, 0); shape(i % 2 ? &MESH_STAR : &MESH_X, VW / 2 + cosf(a) * r * 1.4f, yy, 30 + (i % 3) * 10, a, i % 3 == 0 ? pk : i % 3 == 1 ? cBLUE() : ink, false, 0); }
  snprintf(b, sizeof b, "%s  %s", SHORT[gameId], MODES[gameId][MODE].name); top_bar(b, NULL);
  float k = minf(1, stateT / .25f); snprintf(b, sizeof b, "%d", sc);
  pen_depth(Z_PLAYER, 0); text_c(b, VW / 2, 270, minf(22, 900.f / text_width(b)) * (.6f + .4f * k), ink, NULL);
  if (newBest) { if (fmodf(T, 1) < .8f) pill("NEW BEST!", 420, 6, pk, ink); }
  else { snprintf(b, sizeof b, "BEST %d", BESTM[gameId][MODE]); pen_depth(Z_MID, 0); text_c(b, VW / 2, 420, 5, ink, NULL); }
  /* the ticket stream: tickets feed out of a slot, the counter ticking up */
  { float t = stateT, rate = maxf(8, runTickets / 2.f); int shown = (int)minf(runTickets, t * rate); static int lastShown = 0;
    if (shown != lastShown && shown > 0 && shown % 2 == 0) sfx(SFX_BLIP); lastShown = shown;
    float sx = 880; pen_depth(Z_MID, 0); fill_rrect(sx - 60, 84, 120, 30, 10, ink); fill_rect(sx - 40, 106, 80, 6, rgb(C_RED));
    int n = (int)minf(12, shown); float flow = fmodf(t * rate * 26, 26);
    for (int i = 0; i < n; i++) { float y = 114 + i * 26 + (shown < runTickets ? flow : 0); if (y > VH - 20) break; float sw = sinf(i * .9f + t * 2) * 6;
      pen_depth(Z_PLAYER, 0); fill_rrect(sx - 34 + sw, y, 68, 22, 4, pk); pen_depth(Z_PLAYER + .01f, 0); fill_circle(sx - 34 + sw, y + 11, 5, cBG()); fill_circle(sx + 34 + sw, y + 11, 5, cBG());
      text_c("ADMIT", sx + sw, y + 11, 1.4f, on(pk), NULL); }
    snprintf(b, sizeof b, "+%d", shown); pen_depth(Z_POP, 0); text_c(b, sx - 130, 99, 4, ink, NULL); }
}
static void results_bottom(void) {
  Col ink = cINK(), bg = cBG(), pk = cPINK(); char b[64];
  bot_head(newBest ? "NEW BEST" : "NICE RUN", NULL);
  if (runNewN) { text_at("UNLOCKED", 16, 38, 1, ink); fill_rrect(10, 50, 300, 46, 14, ink); shape(&MESH_STAR, 36, 73, 24, T, pk, false, 0);
    text_at(runNew[0], 56, 66, minf(2, 210.f / text_width(runNew[0])), bg); text_at("NEW", 268, 66, 2, rd(pk, ink));
    if (runNewN > 1) { snprintf(b, sizeof b, "+ %d MORE", runNewN - 1); text_at(b, 16, 104, 1, ink); } }
  else { text_c("NO NEW UNLOCKS THIS TIME", BOT_W / 2, 64, 1, tint(.6f), NULL); }
  { float ty = runNewN ? 104 : 82; snprintf(b, sizeof b, "+%d TICKET%s  +%d XP%s", runTickets, runTickets == 1 ? "" : "S", runXP, runDaily ? "  DAILY DONE!" : ""); float w = text_width(b) * 1.5f + 24;
    fill_rrect(BOT_W / 2 - w / 2, ty - 11, w, 22, 11, cPINK()); text_c(b, BOT_W / 2, ty, 1.5f, on(cPINK()), NULL); }
  int u = unlock_next(gameId);
  if (u >= 0) { int need = UNLOCKS[u].need, have = best_any(gameId); snprintf(b, sizeof b, "NEXT: %s  (SCORE %d)", unlock_name(u), need);
    text_at(b, 16, 116, 1, ink); fill_rrect(10, 128, 300, 12, 6, tint(.25f)); fill_rrect(10, 128, maxf(12, 300.f * minf(1, (float)have / need)), 12, 6, ink); }
  fill_rrect(10, 146, 196, 60, 18, pk); text_c("PLAY AGAIN", 108, 176, 2, on(pk), NULL); stroke_rrect(215, 147, 94, 58, 18, 2, ink); text_c("MENU", 262, 176, 2, ink, NULL);
  footer("AGAIN", "MENU");
}

/* ---------------- settings ---------------- */
/* two pages: the main list, and TILT (opened from the main list). A row is a setting, or an action. */
enum { SA_TILT = -2, SA_CREDITS = -3, SA_ERASE = -4 };
static const int PAGE_MAIN[] = {S_MUSIC, S_SOUND, SA_TILT, S_CABINET, S_SWAP, S_SHAKE, S_REDUCE, SA_CREDITS, SA_ERASE};
static const int PAGE_TILT[] = {S_TILT, S_TILTSTR, S_TILTSM, S_TILTINVX, S_TILTINVY, S_CSTICK};
static int mainRow = 0; static float eraseT = 0; static int creditSel = 0;
static const int *page_rows(int *n) { if (setPage) { *n = 6; return PAGE_TILT; } *n = 9; return PAGE_MAIN; }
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
  float rh = setPage ? 28 : 19.5f;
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
  Col ink = cINK(), pk = cPINK(); int n; const int *rows = page_rows(&n); float rh = setPage ? 28 : 19.5f;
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
  {"PHILLY BREAKER", "BREAKOUT", "NOLAN BUSHNELL, STEVE BRISTOW AND STEVE WOZNIAK (ATARI)", "1976"},
  {"PHILLY MAZE", "PAC-MAN", "TORU IWATANI (NAMCO)", "1980"},
  {"PHILLY CROSSER", "FROGGER AND CROSSY ROAD", "KONAMI AND HIPSTER WHALE", "1981 / 2014"},
  {"PHILLY CYCLES", "TRON (THE LIGHT CYCLES)", "BALLY MIDWAY, AFTER STEVEN LISBERGER'S FILM", "1982"},
  {"PHILLY PINBALL", "HUMPTY DUMPTY (THE FIRST FLIPPERS)", "HARRY MABS (GOTTLIEB)", "1947"},
  {"PHILLY POP", "PUZZLE BOBBLE", "TAITO", "1994"},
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
  for (int i = 0; i < GAME_COUNT; i++) if (hit(in, 4 + (i % 4) * 78, 34 + (i / 4) * 28, 76, 26)) creditSel = i;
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
  for (int i = 0; i < GAME_COUNT; i++) { float x = 4 + (i % 4) * 78, y = 34 + (i / 4) * 28; bool s = i == creditSel;
    if (s) fill_rrect(x, y, 76, 26, 8, pk); else stroke_rrect(x + 1, y + 1, 74, 24, 8, 2, ink);
    Col tc = s ? on(pk) : ink; game_icon(i, x + 12, y + 13, 14, tc); float u = minf(1, 52.f / text_width(SHORT[i])); text_at(SHORT[i], x + 22, y + 13 - 3.5f * u, u, tc); }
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
  else if (sh == 5) fill_circle(x, y, s * .38f, c);
  else if (sh == 6) shape(&MESH_DIAMOND, x, y, s * .9f, ang, c, false, 0);
  else if (sh == 7) { fill_circle(x, y, s * .4f, c); fill_circle(x, y, s * .22f, cBG()); }
  else if (sh == 8) { pen_save(); pen_translate(x, y); pen_rotate(ang); fill_rrect(-s * .4f, -s * .13f, s * .8f, s * .26f, s * .08f, c); fill_rrect(-s * .13f, -s * .4f, s * .26f, s * .8f, s * .08f, c); pen_restore(); }
  else if (sh == 9) shape(&MESH_HOURGLASS, x, y, s * .85f, ang, c, false, 0);
  else if (sh == 10) { pen_save(); pen_translate(x, y); pen_rotate(ang); float r = s * .2f; fill_circle(-r, -r * .4f, r * 1.05f, c); fill_circle(r, -r * .4f, r * 1.05f, c);
    fill_tri3(-r * 2, -r * .1f, r * 2, -r * .1f, 0, r * 2.1f, c); pen_restore(); }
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
    case ST_MENU: menu_update(&in, f); if (state == ST_MENU) attract_step(dt); else demoG = -1; break;
    case ST_HISCORE: hiscore_update(&in); break;
    case ST_CLAW: claw_update(&in, dt); break;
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
    case ST_SKILLS: skills_update(&in, dt); break;
    case ST_GAME: {
      const GameDef *g = GAMES[gameId];
      if (STORY_EXIT) { if (STORY_EXIT == 2) lastGame = G_PONG; STORY_EXIT = 0; go_wipe(ST_MENU); }
      if (!coined) { if ((in.down & (K_A | K_START)) || in.touchDown) { coined = true; coinT = .9f; STAT[STT_COINS]++; sfx(SFX_GRAB); } memset(&in, 0, sizeof in); }
      else if (coinT > 0) { coinT -= dt; memset(&in, 0, sizeof in); }
      if (g->over()) {
        overT += dt; memset(&in, 0, sizeof in);
        if (overT > 1.2f) { int sc = g->score(); newBest = sc > prevBest && sc > 0;
          run_rewards(sc); runDaily = false; daily_check(gameId, MODE, sc); settings_save();
          hsRank = DEMO ? -1 : hs_rank(gameId, MODE, sc); hsScore = sc; hsDone = false; hsSlot = 0; snprintf(hsIni, 4, "%s", HS_INI);
          go(hsRank >= 0 ? ST_HISCORE : ST_RESULTS); music(SET[S_MUSIC] > 0); }
      } else if ((in.down & K_START) || hit(&in, 280, 0, 40, 32)) { in.touchDown = false; pauseSel = 0; go(ST_PAUSE); sfx(SFX_CLICK); break; }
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
  f->clearTop = f->clearBot = TH->bg;
  f->depth = SET[S_3D] * .5f;
  pen_begin(&f->top, true);
  switch (state) {
    case ST_MENU: cabinet_room(); break;
    case ST_HISCORE: hiscore_top(); break;
    case ST_CLAW: claw_top(); break;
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
    case ST_SKILLS: skills_top(); break;
    case ST_GAME: bezel_begin(); GAMES[gameId]->draw_top(); bezel_end(); coin_draw();
      if (colorT > 0) { colorT -= .016f; const char *n = SETDEF[S_THEME].opts[SET[S_THEME]]; float w = text_width(n) * 4 + 50; Col ink = cINK(), bg = cBG();
        pen_depth(Z_WIPE + .05f, 0); fill_rrect(VW / 2 - w / 2, VH / 2 - 34, w, 68, 34, ink); text_c(n, VW / 2, VH / 2, 4, bg, NULL); }
      break;
    case ST_PAUSE: bezel_begin(); GAMES[gameId]->draw_top(); bezel_end(); if (fmodf(T, 1.2f) < .9f) pill("PAUSED", VH / 2, 8, cINK(), cBG()); break;
  }
  if (toastT > 0) { Col ink = cINK(), pk = cPINK(); pen_depth(Z_WIPE + .05f, 0); float y = toastT > 2.4f ? VH + 40 - (2.6f - toastT) * 500 : VH - 50;
    fill_rect(-200, y - 34, VW + 400, 68, ink); pen_depth(Z_WIPE + .1f, 0); text_c(toast, VW / 2, y, minf(5, (VW - 60) / (float)text_width(toast)), rd(pk, ink), NULL); }
  if (wipe_active(&SW)) wipe_draw(&SW, 40, 6, 7, 0, 0);
  if (shotT > 0) { shotT -= dt; char b[40]; if (shotMsg > 0) snprintf(b, sizeof b, "SCREENSHOT %d SAVED", shotMsg); else snprintf(b, sizeof b, "COULDN'T SAVE THE SCREENSHOT");
    Col ink = cINK(), bg = cBG(); pen_depth(Z_WIPE + .3f, 0); float w = text_width(b) * 3 + 40; fill_rrect(VW - w - 20, 20, w, 50, 25, ink); text_c(b, VW - 20 - w / 2, 45, 3, bg, NULL); }
  pen_begin(&f->bot, false);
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
    case ST_HISCORE: hiscore_bottom(); break;
    case ST_CLAW: claw_bottom(); break;
    case ST_SKILLS: skills_bottom(); break;
    case ST_GAME: GAMES[gameId]->draw_bottom(); pause_button(); break;
    case ST_PAUSE: pause_bottom(); break;
  }
}
