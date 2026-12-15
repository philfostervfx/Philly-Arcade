/* Philly Sweeper — minesweeper on the brand grid. X's are the mines, stars are hidden power-ups that find an X for you.
   Ported from phillyfoster.com/sweep.html. The bottom screen is the touch board; the top screen is the same board in 3D. */
#include "game.h"

#define STAR_PTS 10
#define CLEAR_PTS 25
#define CRASH_BURST 28
#define MAXC 200

enum { M_READY, M_PLAY, M_OVER, M_REWIND, M_WON };
typedef struct { bool x, open, flag, star, autoF; int n; float pop; } Cell;
static struct {
  int mode; float t; int level, score, rows, cols, mines; Cell c[MAXC]; int cur; bool curShown;
  char note[64]; float noteT, dead, shake, wonT, cx, cy; int hit; bool flagMode, usedFlag;
} st;
static Sparks SP; static Pops PO; static Wipe WIPE = {-1, false};
static float cell = 60, ox = 0, oy = 0;          /* top screen layout (game units) */
static float bcell = 20, box = 0, boy = 0;       /* bottom screen layout (pixels) */
static const char *CRASH[] = {"BOOM.", "X MARKS THE SPOT.", "WRONG SQUARE.", "BAD GUESS.", "CTRL+Z?", "GG.", "SO CLOSE.", "NICE TRY.", "THAT'S A WRAP.", "RENDER FAILED.", "OOF."};
static const char *TIPS[] = {"TIP: YOUR FIRST TAP IS ALWAYS SAFE", "TIP: NUMBERS COUNT THE X'S TOUCHING IT", "TIP: BLUE X'S ARE SAFE TO PLAY AROUND",
  "TIP: STARS REVEAL A NEARBY X", "TIP: TAP A NUMBER TO CLEAR AROUND MARKED X'S", "TIP: CLEAR THE BOARD TO LEVEL UP", "TIP: PRESS Y TO MARK AN X YOURSELF"};
static const char *crashMsg = "BOOM.", *tip = "", *lastTip = "";

static void layout(void) {
  cell = minf((VW - 14) / st.cols, (VH - 30) / st.rows) * .94f; ox = (VW - cell * st.cols) / 2; oy = (VH - cell * st.rows) / 2;
  bcell = floorf(minf(314.f / st.cols, 202.f / st.rows)); box = floorf((BOT_W - bcell * st.cols) / 2); boy = 34 + floorf((204 - bcell * st.rows) / 2);
}
static void new_board(int level, int score) {
  static const int R[3] = {6, 8, 10}, C[3] = {10, 13, 16};
  static const float D0[3] = {.10f, .12f, .15f}, DU[3] = {.015f, .02f, .02f}, DM[3] = {.18f, .22f, .26f};
  int b = SET[W_BOARD], d = SET[W_XS]; int cur = st.cur; bool shown = st.curShown;
  memset(&st, 0, sizeof st); st.mode = M_READY; st.level = level; st.score = score; st.rows = R[b]; st.cols = C[b];
  int n = st.rows * st.cols; st.mines = (int)lroundf(n * minf(DM[d], D0[d] + DU[d] * (level - 1)));
  st.cur = cur >= 0 && cur < n ? cur : (st.rows / 2) * st.cols + st.cols / 2; st.curShown = shown; st.hit = -1;
  sparks_clear(&SP); pops_clear(&PO); layout();
}
static bool forgiven;   /* SECOND CHANCE perk: one X per run is forgiven */
static void reset(void) { new_board(1, 0); tip = ""; }
static void start(void) { st.cur = -1; reset(); WIPE.t = -1; forgiven = false; }
static int around(int i, int *out) {
  int r = i / st.cols, c = i % st.cols, n = 0;
  for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) { int rr = r + dr, cc = c + dc;
    if ((dr || dc) && rr >= 0 && cc >= 0 && rr < st.rows && cc < st.cols) out[n++] = rr * st.cols + cc; }
  return n;
}
static void center(int i, float *x, float *y) { *x = ox + (i % st.cols + .5f) * cell; *y = oy + (i / st.cols + .5f) * cell; }
static void plant(int first) {
  int nb[8], k = around(first, nb), n = st.rows * st.cols, spots[MAXC], ns = 0;
  for (int i = 0; i < n; i++) { bool safe = i == first; for (int j = 0; j < k; j++) if (nb[j] == i) safe = true; if (!safe) spots[ns++] = i; }
  for (int m = 0; m < st.mines && ns; m++) { int j = irand(ns); st.c[spots[j]].x = true; spots[j] = spots[--ns]; }
  for (int i = 0; i < n; i++) { int a[8], an = around(i, a); st.c[i].n = 0; for (int j = 0; j < an; j++) st.c[i].n += st.c[a[j]].x; }
  int empty[MAXC], ne = 0;
  for (int i = 0; i < n; i++) { bool safe = i == first; for (int j = 0; j < k; j++) if (nb[j] == i) safe = true;
    if (!st.c[i].x && st.c[i].n == 0 && !safe) empty[ne++] = i; }
  for (int s = 0; s < SET[W_STARS] && ne; s++) { int j = irand(ne); st.c[empty[j]].star = true; empty[j] = empty[--ne]; }
}
static void note(const char *s, float t) { snprintf(st.note, sizeof st.note, "%s", s); st.noteT = t; }
static void find_star(int j) {
  st.score += STAR_PTS * (my_perk(2) ? 2 : 1); sfx(SFX_STAR); stat_add(STT_STARS, 1);
  float sx, sy; center(j, &sx, &sy); burst(&SP, sx, sy, 14, 140, 240, .5f, 16);
  int target = -1; float bd = 1e9f;
  for (int k = 0; k < st.rows * st.cols; k++) if (st.c[k].x && !(st.c[k].flag && st.c[k].autoF)) { float x, y; center(k, &x, &y); float d = hypotf(x - sx, y - sy); if (d < bd) { bd = d; target = k; } }
  if (target >= 0) { Cell *t = &st.c[target]; t->flag = true; t->autoF = true; t->pop = 1; float tx, ty; center(target, &tx, &ty); burst(&SP, tx, ty, 8, 80, 160, .4f, 16); }
  char b[32]; snprintf(b, sizeof b, "STAR! +%d", STAR_PTS * (my_perk(2) ? 2 : 1)); Col blue = rgb(C_BLUE); pops_add(&PO, b, sx, sy - cell, cINK(), &blue, 5, 0);
  note(target >= 0 ? "STAR FOUND AN X!" : "STAR!", 1.2f);
}
static int open_(int i, bool chain) {
  int stack[MAXC * 8], sp = 0, count = 0, stars[MAXC], ns = 0; stack[sp++] = i;
  while (sp) {
    int j = stack[--sp]; Cell *c = &st.c[j];
    if (c->open || c->flag) continue;
    c->open = true; c->pop = 1; count++;
    if (c->star) stars[ns++] = j;
    if (c->n == 0 && !c->x) { int a[8], an = around(j, a); for (int k = 0; k < an && sp < MAXC * 8; k++) stack[sp++] = a[k]; }
  }
  st.score += count; stat_add(STT_OPENED, count);
  if (!chain) { if (count > 6) sfx(SFX_SWEEP); else sfx_n(SFX_OPEN, st.c[i].n); }
  for (int k = 0; k < ns; k++) find_star(stars[k]);
  return count;
}
static int flags(void) { int f = 0; for (int i = 0; i < st.rows * st.cols; i++) f += st.c[i].flag; return f; }
static void lose(int i) {
  if (my_perk(1) && !forgiven) { forgiven = true; st.c[i].open = false; st.c[i].flag = true; float x, y; center(i, &x, &y);
    pops_add(&PO, "SECOND CHANCE", x, y - 40, cBG(), &(Col){0, .65f, .31f}, 4, 0); sfx(SFX_FLAG); st.shake = 6; return; }
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; sfx(SFX_CRASH);
  crashMsg = pick_line(CRASH, 11, crashMsg); tip = lastTip = pick_line(TIPS, SET[W_FLAGS] ? 7 : 6, lastTip);
  st.hit = i; center(i, &st.cx, &st.cy); burst(&SP, st.cx, st.cy, CRASH_BURST, 180, 420, .7f, 18);
  best_submit(G_SWEEP, st.score); hist_push(G_SWEEP, st.score); settings_save();
}
static void check_win(void) {
  for (int i = 0; i < st.rows * st.cols; i++) if (!st.c[i].x && !st.c[i].open) return;
  stat_add(STT_BOARDS, 1); stat_max(STT_SWEEP_LEVEL, st.level); if (!st.usedFlag) stat_add(STT_NOFLAG, 1);
  st.mode = M_WON; st.wonT = 0; int bonus = CLEAR_PTS * st.level; st.score += bonus; sfx(SFX_CLEAR);
  for (int i = 0; i < st.rows * st.cols; i++) if (st.c[i].x && !st.c[i].flag) { st.c[i].flag = true; st.c[i].autoF = true; st.c[i].pop = 1; }
  char b[40]; snprintf(b, sizeof b, "CLEARED! +%d", bonus); Col ink = cINK(); pops_add(&PO, b, VW / 2, VH / 2, rgb(C_YEL), &ink, 7, 0);
  snprintf(b, sizeof b, "LEVEL %d NEXT", SET[W_LEVELUP] ? st.level + 1 : st.level); note(b, 2);
  for (int k = 0; k < 4; k++) burst(&SP, VW * (.2f + .2f * k), VH * .5f, 12, 160, 300, .8f, 18);
  best_submit(G_SWEEP, st.score);
}
static void reveal(int i) {
  Cell *c = &st.c[i];
  if (st.mode == M_READY) { plant(i); st.mode = M_PLAY; PLAYED[G_SWEEP]++; }
  if (st.mode != M_PLAY || c->flag) return;
  if (c->open) {
    if (!SET[W_CHORD]) return;
    int a[8], an = around(i, a), f = 0; for (int k = 0; k < an; k++) f += st.c[a[k]].flag;
    if (!c->n || f != c->n) return;
    int n = 0;
    for (int k = 0; k < an; k++) { Cell *d = &st.c[a[k]]; if (!d->open && !d->flag) { if (d->x) { d->open = true; lose(a[k]); return; } n += open_(a[k], true); } }
    if (n) { if (n > 1) sfx(SFX_SWEEP); else sfx_n(SFX_OPEN, c->n); float x, y; center(i, &x, &y); char b[16]; snprintf(b, sizeof b, "+%d", n); pops_add(&PO, b, x, y - cell * .8f, cINK(), NULL, 4, 0); }
    check_win(); return;
  }
  if (c->x) { c->open = true; lose(i); return; }
  int n = open_(i, false);
  if (n > 6) { float x, y; center(i, &x, &y); char b[16]; snprintf(b, sizeof b, "+%d", n); pops_add(&PO, b, x, y - cell * .8f, cINK(), NULL, 4, 0); }
  check_win();
}
static void toggle_flag(int i) {
  if (!SET[W_FLAGS] || st.mode != M_PLAY) return;
  Cell *c = &st.c[i]; if (c->open || c->autoF) return;
  c->flag = !c->flag; c->pop = 1; sfx(SFX_FLAG); st.usedFlag = true;
}
static void rewind_(void) { if (wipe_active(&WIPE)) return; st.mode = M_REWIND; sparks_clear(&SP); pops_clear(&PO); wipe_start(&WIPE); sfx(SFX_REWIND); }
static void tap(int i, bool flag) {
  if (st.mode == M_REWIND || st.mode == M_WON || wipe_active(&WIPE)) return;
  if (st.mode == M_OVER) { if (st.dead > .45f) rewind_(); return; }
  if (i < 0) return;
  if (flag && st.mode == M_PLAY) toggle_flag(i); else reveal(i);
}
static int cell_at_bottom(int x, int y) {
  int c = (int)floorf((x - box) / bcell), r = (int)floorf((y - boy) / bcell);
  return c >= 0 && r >= 0 && c < st.cols && r < st.rows ? r * st.cols + c : -1;
}
#define FLAGBTN_X 196
#define FLAGBTN_W 78
static void update(const Input *in, float dt) {
  int n = st.rows * st.cols;
  if (in->down & (K_LEFT | K_RIGHT | K_UP | K_DOWN)) {
    st.curShown = true; int c = st.cur % st.cols, r = st.cur / st.cols;
    if (in->down & K_LEFT) c = (c + st.cols - 1) % st.cols; if (in->down & K_RIGHT) c = (c + 1) % st.cols;
    if (in->down & K_UP) r = (r + st.rows - 1) % st.rows; if (in->down & K_DOWN) r = (r + 1) % st.rows;
    st.cur = r * st.cols + c; sfx(SFX_MOVE);
  }
  if (in->down & K_A) { st.curShown = true; tap(st.cur, false); }
  if (in->down & (K_X | K_Y)) { st.curShown = true; if (st.mode == M_OVER) tap(st.cur, false); else toggle_flag(st.cur); }
  if (in->down & K_B) { if (st.mode == M_OVER) tap(-1, false); }
  if (in->touchDown) {
    if (SET[W_FLAGS] && in->ty < 32 && in->tx >= FLAGBTN_X && in->tx < FLAGBTN_X + FLAGBTN_W) { st.flagMode = !st.flagMode; sfx(SFX_CLICK); }
    else { int i = cell_at_bottom(in->tx, in->ty); if (i >= 0) { st.cur = i; st.curShown = false; }
      if (st.mode == M_OVER) tap(-1, false); else tap(i, st.flagMode || (in->held & K_Y)); }
  }
  (void)n;
  /* step */
  if (wipe_step(&WIPE, dt)) { reset(); sfx(SFX_CUT); }
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  if (st.noteT > 0) st.noteT -= dt;
  for (int i = 0; i < st.rows * st.cols; i++) if (st.c[i].pop > 0) st.c[i].pop = maxf(0, st.c[i].pop - dt * 6);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.mode == M_OVER) st.dead += dt;
  LIVE[G_SWEEP] = st.score;
  if (st.mode == M_WON) { st.wonT += dt; if (st.wonT > 1.6f) { new_board(SET[W_LEVELUP] ? st.level + 1 : st.level, st.score); sfx(SFX_CUT); } }
}

/* ---------------- drawing ---------------- */
static const uint32_t NUM_PINK = 0x154;   /* bit n set = number n is pink (2, 4, 6, 8) */
static Col num_col(int n) { return (NUM_PINK >> n) & 1 ? cPINK() : cINK(); }
static bool lost(void) { return st.mode == M_OVER || st.mode == M_REWIND; }
/* one square; (x, y) centre, s = pixel size, is3d decides depth */
static void draw_cell(int i, float x, float y, float s, float pixel, bool top) {
  const Cell *c = &st.c[i]; float k = 1 + c->pop * .25f;
  bool out = top && rippled(lost(), st.dead, st.cx, st.cy, x, y);
  if (!top && lost()) out = st.dead * RIPPLE > hypotf(ox + (i % st.cols + .5f) * cell - st.cx, oy + (i / st.cols + .5f) * cell - st.cy);
  Col ink = cINK(), blue = rgb(C_BLUE);
  if (top) pen_depth(c->open ? Z_BACK : Z_MID, s * .01f);
  if (!c->open) {
    bool showX = lost() && c->x && !c->flag;
    if (!showX) { float w = s * k; if (out) stroke_rrect(x - w / 2, y - w / 2, w, w, w * .16f, 3 * pixel, ink); else fill_rrect(x - w / 2, y - w / 2, w, w, w * .16f, ink); }
    if (top) pen_depth(Z_MID + .25f, .06f);
    if (c->flag && c->autoF) shape(&MESH_X, x, y, s * .62f * k, 0, blue, false, 0);
    else if (c->flag) shape(&MESH_X, x, y, s * .62f * k, 0, blue, true, 4 * pixel);
    if (showX) shape(&MESH_X, x, y, s * .72f, 0, ink, out, 3 * pixel);
    if (c->flag && lost() && !c->x) shape(&MESH_X, x, y, s * .5f, 0, rgb(C_RED), false, 0);   /* a wrong mark */
    return;
  }
  if (top) pen_depth(Z_BACK, .1f);
  if (c->x) { shape(&MESH_X, x, y, s * .8f * k, 0, rgb(C_PINK), false, 0); return; }
  if (c->star) { shape(&MESH_STAR, x, y, s * .62f * k, st.t * 1.5f + i, ink, out, 3 * pixel); return; }
  if (c->n) { char b[4]; snprintf(b, sizeof b, "%d", c->n); text_c(b, x, y, s / 10 * k, num_col(c->n), NULL); }
  else { float d = maxf(3 * pixel, s * .07f); fill_rect(x - d / 2, y - d / 2, d, d, ink); }
}
static void draw_top(void) {
  backdrop(0, 0);
  float pad = maxf(4, cell * .14f), s = cell - pad;
  for (int i = 0; i < st.rows * st.cols; i++) { float x, y; center(i, &x, &y); draw_cell(i, x, y, s, 1, true); }
  if (st.curShown && st.mode != M_OVER && st.mode != M_REWIND) {
    float x, y; center(st.cur, &x, &y); pen_depth(Z_PLAYER, .08f); stroke_rrect(x - cell / 2 + 1, y - cell / 2 + 1, cell - 2, cell - 2, 6, 6, cPINK());
  }
  sparks_draw(&SP); pops_draw(&PO);
  if ((st.mode == M_OVER || st.mode == M_REWIND) && *tip) { Col bk = cINK(); pen_depth(Z_POP, .12f); text_c(tip, VW / 2, VH - 40, minf(4, (VW - 60) / (text_width(tip) + 4.f)), cBG(), &bk); }
  wipe_draw(&WIPE, cell, pad, (cell - pad) * .16f, ox, oy);
}
static void draw_bottom(void) {
  fill_rect(0, 0, BOT_W, BOT_H, cBG());
  Col ink = cINK(), bg = cBG(); char b[40];
  snprintf(b, sizeof b, "%d", st.score); text_at(b, 8, 8, 3, ink);
  const char *msg; char m2[40];
  if (st.mode == M_READY) msg = "TAP ANY SQUARE";
  else if (st.mode == M_OVER) msg = crashMsg;
  else if (st.mode == M_REWIND || wipe_active(&WIPE)) msg = "RESETTING";
  else if (st.noteT > 0) msg = st.note;
  else { snprintf(m2, sizeof m2, "%d X'S LEFT", st.mines - flags()); msg = m2; }
  float mw = text_width(msg), u = minf(1, 120.f / mw) ;
  text_c(msg, 128, 11, u, ink, NULL);
  if (st.mode == M_OVER) snprintf(b, sizeof b, "TAP OR A TO REWIND"); else snprintf(b, sizeof b, "LV %d  BEST %d", st.level, BEST[G_SWEEP]);
  text_c(b, 128, 23, minf(1, 120.f / text_width(b)), ink, NULL);
  if (SET[W_FLAGS] && st.mode != M_OVER) {
    if (st.flagMode) { fill_rrect(FLAGBTN_X, 4, FLAGBTN_W, 24, 5, ink); shape(&MESH_X, FLAGBTN_X + 14, 16, 14, 0, rgb(C_BLUE), false, 0); text_at("FLAG", FLAGBTN_X + 26, 9, 2, bg); }
    else { stroke_rrect(FLAGBTN_X, 4, FLAGBTN_W, 24, 5, 2, ink); shape(&MESH_X, FLAGBTN_X + 14, 16, 14, 0, ink, true, 2); text_at("FLAG", FLAGBTN_X + 26, 9, 2, ink); }
  }
  float pad = maxf(2, bcell * .14f), s = bcell - pad;
  for (int i = 0; i < st.rows * st.cols; i++) draw_cell(i, box + (i % st.cols + .5f) * bcell, boy + (i / st.cols + .5f) * bcell, s, .6f, false);
  if (st.curShown) { float x = box + (st.cur % st.cols) * bcell, y = boy + (st.cur / st.cols) * bcell; stroke_rrect(x, y, bcell, bcell, 3, 2, cPINK()); }
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || st.mode == M_READY; }
static void camera(float t, float *yaw, float *pitch) { (void)t; (void)yaw; (void)pitch; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_SWEEP = {"PHILLY SWEEPER", G_SWEEP, start, update, draw_top, draw_bottom, shake, camera, running, score_, over_};
