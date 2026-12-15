/* Philly Crosser: hop forward forever across grass, roads and rivers. Cars squash you, water sinks you,
   and the screen keeps creeping up, so you can't wait around. Ride the logs across rivers.
   Modes: CLASSIC (roads and rivers), ROADS ONLY, RUSH (traffic and the creep keep speeding up). */
#include "game.h"

#define NCOL 16
#define CW (VW / NCOL)
#define LH 60.f
#define RING 64
#define PR 20.f

enum { M_READY, M_PLAY, M_OVER };
enum { L_GRASS, L_ROAD, L_RIVER };
typedef struct { int type; float v, period, len, off; uint16_t trees; int pu; } Lane;   /* pu: power-up column + 1, or 0 */
static struct {
  int mode; float t, dead, shake; Lane ring[RING]; int made;
  int lane, best, score; float x, hopT, cam, puKind[RING]; int lastDir;
  float x2, slow; bool shield; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const char *CRASH_CAR[] = {"SQUASHED.", "LOOK BOTH WAYS.", "HIT AND RUN.", "ROADKILL.", "BEEP BEEP."};
static const char *CRASH_SWIM[] = {"CAN'T SWIM.", "SPLASH.", "SANK.", "GLUB GLUB."};

static Lane *L(int i) { return &st.ring[((i % RING) + RING) % RING]; }
static float colx(int c) { return (c + .5f) * CW; }
static int col_of(float x) { return (int)clampf(floorf(x / CW), 0, NCOL - 1); }
static float rush(void) { return MODE == 2 ? 1 + minf(1.5f, st.t / 70) : 1; }
static float lane_v(const Lane *l) { return l->v * rush() * (st.slow > 0 ? .5f : 1); }
static float lane_y(float i) { return VH - LH * (i - st.cam) - LH; }   /* top edge of lane i on screen */
static void make_lane(int i) {
  Lane *l = L(i), *prev = L(i - 1); memset(l, 0, sizeof *l);
  float hard = minf(1, i / 120.f);
  if (i < 3) l->type = L_GRASS;
  else { float r = frand(); l->type = r < .32f ? L_GRASS : (MODE != 1 && r < .58f) ? L_RIVER : L_ROAD; }
  float dir = frand() < .5f ? -1 : 1;
  if (l->type == L_ROAD) { l->len = frand() < .25f ? 170 : 95; l->period = l->len + lerpf(300, 190, hard) + frand() * 160; l->v = dir * (lerpf(110, 260, hard) + frand() * 80); }
  if (l->type == L_RIVER) { l->len = 170 + frand() * 120; l->period = l->len + lerpf(110, 190, hard) + frand() * 60; l->v = dir * (lerpf(60, 140, hard) + frand() * 40); }
  l->off = frand() * l->period;
  if (l->type == L_GRASS && i >= 3 && prev->type == L_ROAD) {   /* a few trees, never right after a river and never a full row */
    int n = 1 + irand(3); for (int k = 0; k < n; k++) l->trees |= 1 << irand(NCOL);
  }
  if (l->type == L_GRASS && i >= 4 && frand() < .14f) { int c; do c = irand(NCOL); while (l->trees >> c & 1); l->pu = c + 1; st.puKind[((i % RING) + RING) % RING] = irand(PK_COUNT); }
}
static void fill_ahead(void) { while (st.made < st.lane + 14) make_lane(st.made++); }
/* every car or log in a lane, as left edges, covering the screen */
static void objects(const Lane *l, float *xs, int *n) {
  float s = fmodf(l->off, l->period); if (s < 0) s += l->period;
  *n = 0; for (float x = s - l->period; x < VW + l->period && *n < 16; x += l->period) xs[(*n)++] = x;
}
static void start(void) {
  memset(&st, 0, sizeof st); st.shield = shield_start(); st.mode = M_READY; st.x = colx(NCOL / 2); st.cam = 0;
  fill_ahead(); sparks_clear(&SP); pops_clear(&PO);
}
static void die(const char *why) {
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; st.msg = why; sfx(SFX_CRASH);
  burst(&SP, st.x, lane_y(st.lane) + LH / 2, 26, 180, 420, .7f, 16);
  best_submit(G_CROSS, st.score); hist_push(G_CROSS, st.score); settings_save();
}
static void hop(int d) {   /* 0 right, 1 back, 2 left, 3 forward */
  if (st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_CROSS]++; }
  int lane = st.lane + (d == 3) - (d == 1); float x = st.x + (d == 0 ? CW : d == 2 ? -CW : 0);
  if (x < CW / 2 - 1 || x > VW - CW / 2 + 1) return;
  if (lane < (int)st.cam) return;
  Lane *l = L(lane);
  if (l->type != L_RIVER) x = colx(col_of(x));
  if (l->type == L_GRASS && (l->trees >> col_of(x) & 1)) { sfx(SFX_BLIP); return; }
  st.lane = lane; st.x = x; st.hopT = 1; st.lastDir = d; sfx(SFX_JUMP);
  if (lane > st.best) { st.best = lane; st.score += st.x2 > 0 ? 2 : 1; LIVE[G_CROSS] = st.score; best_submit(G_CROSS, st.score);
    if (st.best % 25 == 0) { char b[24]; snprintf(b, sizeof b, "%d HOPS!", st.best); pops_add(&PO, b, VW / 2, 80, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0); sfx(SFX_MILE); } }
  if (l->pu && col_of(st.x) == l->pu - 1) {
    int k = (int)st.puKind[((lane % RING) + RING) % RING]; Col c = pk_col(k), ink = cINK(); float y = lane_y(lane) - 20;
    switch (k) { case PK_PINK: st.x2 = 12 * pu_mul(); pops_add(&PO, "2X POINTS", st.x, y, ink, &c, 4, 0); break;
      case PK_BLUE: st.slow = 8 * pu_mul(); pops_add(&PO, "SLOW TRAFFIC", st.x, y, ink, &c, 4, 0); break;
      case PK_GREEN: st.shield = true; pops_add(&PO, "SHIELD UP", st.x, y, cBG(), &c, 4, 0); break;
      default: st.score += 5; pops_add(&PO, "+5", st.x, y, rgb(C_YEL), &c, 5, 0); break; }
    l->pu = 0; stat_add(STT_POWER, 1); sfx(SFX_GRAB);
  }
  fill_ahead();
}
#ifdef PC_AUTOPILOT   /* test player for the PC harness only: hop forward when the next lane is safe */
static bool safe_at(int lane, float x, float ahead) {
  Lane *l = L(lane); if (l->type == L_GRASS) return !(l->trees >> col_of(x) & 1);
  float xs[16]; int n; float save = l->off; l->off += lane_v(l) * ahead; objects(l, xs, &n); l->off = save; bool on = false;
  for (int k = 0; k < n; k++) { if (l->type == L_ROAD && x + PR + 30 > xs[k] && x - PR - 30 < xs[k] + l->len) return false; if (l->type == L_RIVER && x > xs[k] + 20 && x < xs[k] + l->len - 20) on = true; }
  return l->type == L_ROAD || on;
}
static Input bot(const Input *in) {
  Input o = *in; o.down = 0; static float wait;
  if ((wait -= 1 / 60.f) > 0 || st.hopT > 0) return o;
  float nx = L(st.lane + 1)->type == L_RIVER ? st.x : colx(col_of(st.x));
  if (safe_at(st.lane + 1, nx, .15f) && safe_at(st.lane + 1, nx, .35f)) { o.down = K_UP; wait = .12f; return o; }
  if (!safe_at(st.lane, st.x, .3f)) { if (st.x < VW / 2 && safe_at(st.lane, st.x + CW, .3f)) o.down = K_RIGHT; else if (safe_at(st.lane, st.x - CW, .3f)) o.down = K_LEFT; else if (safe_at(st.lane - 1, colx(col_of(st.x)), .3f)) o.down = K_DOWN; }
  else if (L(st.lane)->type == L_GRASS && (L(st.lane + 1)->type == L_GRASS && (L(st.lane + 1)->trees >> col_of(st.x) & 1))) o.down = st.x < VW / 2 ? K_RIGHT : K_LEFT;
  return o;
}
#endif
static void update(const Input *in, float dt) {
#ifdef PC_AUTOPILOT
  Input bi; if (getenv("PCBOT")) { bi = bot(in); in = &bi; }
#endif
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  if (st.hopT > 0) st.hopT = maxf(0, st.hopT - dt * 7);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (in->down & K_RIGHT) hop(0); if (in->down & K_DOWN) hop(1); if (in->down & K_LEFT) hop(2); if (in->down & (K_UP | K_A)) hop(3);
  /* touch: tap = forward, swipe = that way */
  static int sx, sy; static bool sw;
  if (in->touchDown) { sx = in->tx; sy = in->ty; sw = true; }
  if (sw && in->touchUp) { int dx = in->tx - sx, dy = in->ty - sy;
    if (abs(dx) < 14 && abs(dy) < 14) hop(3); else if (abs(dx) > abs(dy)) hop(dx > 0 ? 0 : 2); else hop(dy > 0 ? 1 : 3); sw = false; }
  if (st.mode != M_PLAY) return;
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt;
  for (int i = (int)st.cam - 1; i < st.made; i++) { Lane *l = L(i); if (l->type != L_GRASS) l->off += lane_v(l) * dt; }
  /* the screen creeps up, and keeps up with you */
  float creep = (MODE == 2 ? .55f : .32f) * rush() + st.best * .002f;
  st.cam += creep * dt; if (st.lane - st.cam > 4) st.cam += (st.lane - 4 - st.cam) * minf(1, dt * 3);
  if (st.lane < st.cam - .35f) { die("TOO SLOW."); return; }
  Lane *l = L(st.lane); float xs[16]; int n; objects(l, xs, &n);
  if (l->type == L_ROAD) for (int k = 0; k < n; k++) if (st.x + PR > xs[k] + 6 && st.x - PR < xs[k] + l->len - 6) {
    if (st.shield) { st.shield = false; sfx(SFX_FLAG); pops_add(&PO, "SHIELD SAVED YOU", VW / 2, 80, cBG(), &(Col){0, .65f, .31f}, 4, 0); hop(3); return; }
    die(pick_line(CRASH_CAR, 5, st.msg)); return; }
  if (l->type == L_RIVER && st.hopT <= 0) {
    bool on = false; for (int k = 0; k < n; k++) on |= st.x > xs[k] && st.x < xs[k] + l->len;
    if (!on) { die(pick_line(CRASH_SWIM, 4, st.msg)); return; }
    st.x += lane_v(l) * dt; if (st.x < 4 || st.x > VW - 4) { die("SWEPT AWAY."); return; }
  }
}
static void draw_top(void) {
  Col ink = cINK(), pk = cPINK(), bl = cBLUE(), bg = cBG(); bool lost = st.mode == M_OVER;
  pen_depth(Z_FAR, 0); fill_rect(-300, -300, VW + 600, VH + 600, bg);
  for (int i = (int)st.cam - 1; i < (int)st.cam + 12 && i < st.made; i++) {
    if (i < 0) continue; Lane *l = L(i); float y = lane_y(i);
    pen_depth(Z_BACK, 0);
    if (l->type == L_ROAD) { fill_rect(-50, y, VW + 100, LH, tint(.16f)); for (int k = 0; k < 9; k++) fill_rect(k * 125 + 30, y + LH - 3, 60, 4, tint(.35f)); }
    if (l->type == L_RIVER) fill_rect(-50, y, VW + 100, LH, bl);
    if (l->type == L_GRASS) for (int c = 0; c < NCOL; c++) { fill_rrect(colx(c) - 3, y + LH / 2 - 3, 6, 6, 2, tint(.18f));
      if (l->trees >> c & 1) { pen_depth(Z_MID, 0); pixel_cube(colx(c) - 24, y + 6, 48, 10, tint(.6f), rippled(lost, st.dead, st.x, lane_y(st.lane), colx(c), y)); pen_depth(Z_BACK, 0); } }
    if (l->pu) { pen_depth(Z_MID, 0); draw_pickup((int)st.puKind[((i % RING) + RING) % RING], colx(l->pu - 1), y + LH / 2, 30, pk_col((int)st.puKind[((i % RING) + RING) % RING]), true); }
    if (l->type != L_GRASS) { float xs[16]; int n; objects(l, xs, &n);
      for (int k = 0; k < n; k++) { pen_depth(Z_MID, 0); bool o = rippled(lost, st.dead, st.x, lane_y(st.lane), xs[k] + l->len / 2, y + LH / 2);
        if (l->type == L_ROAD) { if (o) stroke_rrect(xs[k], y + 8, l->len, LH - 16, 12, 3, ink); else { fill_rrect(xs[k], y + 8, l->len, LH - 16, 12, ink);
          float fx = l->v > 0 ? xs[k] + l->len - 16 : xs[k] + 6; pen_depth(Z_MID + .02f, 0); fill_rrect(fx, y + 14, 10, 10, 3, rgb(C_YEL)); fill_rrect(fx, y + LH - 24, 10, 10, 3, rgb(C_YEL));
          fill_rrect(xs[k] + l->len * .3f, y + 16, l->len * .4f, LH - 32, 6, pk); } }
        else { fill_rrect(xs[k], y + 10, l->len, LH - 20, 14, rgb(0xFFFFFF)); pen_depth(Z_MID + .01f, 0); stroke_rrect(xs[k] + 2, y + 12, l->len - 4, LH - 24, 12, 3, ink); } } }
  }
  if (!lost || fmodf(st.dead * 8, 2) < 1) {
    float y = lane_y(st.lane) + LH / 2 - sinf(st.hopT * (float)M_PI) * 16, s = 46 + st.hopT * 8;
    pen_depth(Z_PLAYER, 0); player_shape(SET[S_SHAPE], st.x, y, s, 0, st.shield ? rgb(C_GREEN) : pk);
  }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS UP OR A TO HOP", VW / 2, 120, 5, bg, &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48] = ""; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else snprintf(b, sizeof b, "%d HOPS", st.best);
  if (st.mode == M_PLAY) { int n = 0; if (st.x2 > 0) n += snprintf(h + n, sizeof h - n, "2X  "); if (st.slow > 0) n += snprintf(h + n, sizeof h - n, "SLOW TRAFFIC  "); if (st.shield) snprintf(h + n, sizeof h - n, "SHIELD"); }
  if (!*h) snprintf(h, sizeof h, "D-PAD: HOP   TAP: FORWARD   SWIPE: TURN");
  score_card("PHILLY CROSSER", st.score, BEST[G_CROSS], status, h);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_CROSS = {"PHILLY CROSSER", G_CROSS, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
