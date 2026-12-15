/* Philly Simon: watch the pattern on four tiles, then repeat it. Each tile has its own shape, color and tone.
   Modes: CLASSIC, REVERSE (repeat it backwards), SPEED (it plays faster every round). */
#include "game.h"

#define MAXSEQ 64
enum { M_READY, M_SHOW, M_INPUT, M_NEXT, M_OVER };
static struct { int mode; uint8_t seq[MAXSEQ]; int n, pos, lit; float t, timer, litT, dead, shake; int score; const char *msg; } st;
static Sparks SP; static Pops PO;
/* tiles: 0 top-left star, 1 top-right X, 2 bottom-left triangle, 3 bottom-right bolt; buttons X, A, Y, B */
static const char *BTN[4] = {"X", "A", "Y", "B"};
static const uint32_t BTN_KEY[4] = {K_X, K_A, K_Y, K_B};
static Col tcol(int i) { return i == 0 ? cPINK() : i == 1 ? cBLUE() : i == 2 ? cINK() : rgb(C_GREEN); }
static const Mesh *tmesh(int i) { return i == 0 ? &MESH_STAR : i == 1 ? &MESH_X : i == 2 ? &MESH_TRI : &MESH_BOLT; }
static float on_time(void) {
  float r = (float)st.n, k = my_perk(2) ? 1.3f : 1;
  if (MODE == 2) return maxf(.12f, .45f * powf(.88f, r)) * k;
  return maxf(.24f, .5f - r * .02f) * k;
}
static bool saved;
static void start(void) { saved = false; memset(&st, 0, sizeof st); st.mode = M_READY; st.lit = -1; sparks_clear(&SP); pops_clear(&PO); }
static void light(int i, float t) { st.lit = i; st.litT = t; sfx_n(SFX_TONE, i); }
static void next_round(void) {
  if (st.n < MAXSEQ) st.seq[st.n++] = (uint8_t)irand(4);
  st.mode = M_SHOW; st.pos = 0; st.timer = .55f; st.lit = -1;
}
static int expect(void) { return MODE == 1 ? st.seq[st.n - 1 - st.pos] : st.seq[st.pos]; }
static void press(int i) {
  if (st.mode != M_INPUT) return;
  stat_add(STT_SIMON_TAPS, 1);
  if (i != expect() && my_perk(1) && !saved) {   /* ONE MISTAKE perk: replay the pattern once */
    saved = true; light(i, .3f); sfx(SFX_FLAG); pops_add(&PO, "ONE MORE LOOK", VW / 2, 80, cBG(), &(Col){0, .65f, .31f}, 5, 0);
    st.mode = M_SHOW; st.pos = 0; st.timer = .8f; return; }
  if (i != expect()) {
    st.mode = M_OVER; st.dead = 0; st.lit = i; st.litT = .6f; st.shake = SHAKE_MAX; sfx(SFX_CRASH);
    static char m[40]; snprintf(m, sizeof m, "IT WAS THE %s.", expect() == 0 ? "STAR" : expect() == 1 ? "X" : expect() == 2 ? "TRIANGLE" : "BOLT"); st.msg = m;
    best_submit(G_SIMON, st.score); hist_push(G_SIMON, st.score); settings_save(); return;
  }
  light(i, .22f); st.pos++;
  float x = 330 + (i % 2) * 340, y = 160 + (i / 2) * 280; burst(&SP, x, y, 6, 100, 200, .3f, 12);
  if (st.pos >= st.n) {
    st.score = st.n; stat_max(STT_SIMON_ROUND, st.n); best_submit(G_SIMON, st.score);
    st.mode = M_NEXT; st.timer = .9f;
    if (st.n % 5 == 0) { char b[24]; snprintf(b, sizeof b, "ROUND %d!", st.n); Col k = cINK(); pops_add(&PO, b, VW / 2, VH / 2, rgb(C_YEL), &k, 7, .15f); sfx(SFX_MILE); }
  }
}
static int tile_at(int tx, int ty) { if (ty < 34 || ty > 212) return -1; int c = tx < BOT_W / 2 ? 0 : 1, r = ty < 123 ? 0 : 1; return r * 2 + c; }
static void update(const Input *in, float dt) {
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.litT > 0) { st.litT -= dt; if (st.litT <= 0 && st.mode != M_OVER) st.lit = -1; }
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (st.mode == M_READY) { if ((in->down & (K_A | K_B | K_X | K_Y)) || in->touchDown) { PLAYED[G_SIMON]++; next_round(); } return; }
  if (st.mode == M_SHOW) {
    st.timer -= dt;
    if (st.timer <= 0) {
      if (st.pos < st.n) { light(st.seq[st.pos], on_time()); st.pos++; st.timer = on_time() + .12f; }
      else { st.mode = M_INPUT; st.pos = 0; st.lit = -1; }
    }
    return;
  }
  if (st.mode == M_NEXT) { st.timer -= dt; if (st.timer <= 0) next_round(); return; }
  for (int i = 0; i < 4; i++) if (in->down & BTN_KEY[i]) press(i);
  if (in->touchDown) { int i = tile_at(in->tx, in->ty); if (i >= 0) press(i); }
  LIVE[G_SIMON] = st.score;
}
static void draw_top(void) {
  Col ink = cINK(), bg = cBG(); bool over = st.mode == M_OVER;
  backdrop(0, 0);
  for (int i = 0; i < 4; i++) {
    float x = 330 + (i % 2) * 340, y = 160 + (i / 2) * 280; bool lit = st.lit == i;
    Col c = over && lit ? rgb(C_RED) : lit ? tcol(i) : tint(.2f);
    pen_depth(lit ? Z_PLAYER : Z_BACK, 0); fill_rrect(x - 150, y - 120, 300, 240, 40, c);
    pen_depth((lit ? Z_PLAYER : Z_BACK) + .03f, 0); shape(tmesh(i), x, y, 120, 0, lit ? (i == 2 ? bg : ink) : tcol(i), false, 0);
  }
  const char *label = st.mode == M_READY ? "PRESS A" : st.mode == M_SHOW ? "WATCH" : st.mode == M_INPUT ? (MODE == 1 ? "BACKWARDS!" : "YOUR TURN") : st.mode == M_NEXT ? "NICE" : "OOPS";
  pen_depth(Z_POP, 0); text_c(label, VW / 2, VH / 2, 6, bg, &ink);
  sparks_draw(&SP); pops_draw(&PO);
}
static void draw_bottom(void) {
  Col ink = cINK(), bg = cBG(); char b[32];
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 30, ink); text_at("PHILLY SIMON", 10, 8, 2, bg);
  snprintf(b, sizeof b, "ROUND %d", st.n); text_at(b, 250 - text_width(b) * 2, 8, 2, bg);
  for (int i = 0; i < 4; i++) { float x = 8 + (i % 2) * 156, y = 36 + (i / 2) * 88; bool lit = st.lit == i;
    fill_rrect(x, y, 148, 82, 14, lit ? (st.mode == M_OVER ? rgb(C_RED) : bg) : tcol(i)); if (lit) stroke_rrect(x + 1, y + 1, 146, 80, 14, 3, tcol(i));
    shape(tmesh(i), x + 74, y + 41, 44, 0, lit ? tcol(i) : (i == 2 ? bg : ink), false, 0);
    fill_circle(x + 16, y + 16, 9, ink); text_c(BTN[i], x + 16, y + 16, 1, bg, NULL); }
  fill_rect(0, 216, BOT_W, 24, ink);
  const char *h = st.mode == M_OVER ? st.msg : st.mode == M_INPUT ? (MODE == 1 ? "TAP IT BACKWARDS" : "TAP THE SAME ORDER") : st.mode == M_READY ? "PRESS A OR TAP TO START" : "WATCH THE TOP SCREEN";
  text_c(h, BOT_W / 2, 228, minf(2, 300.f / text_width(h)), bg, NULL);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode != M_READY && st.mode != M_OVER; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_SIMON = {"PHILLY SIMON", G_SIMON, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
