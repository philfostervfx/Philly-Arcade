/* Philly Stack — a block of pixels slides between two keyframes; drop it on the stack. Whatever hangs over gets cut off.
   Ported from phillyfoster.com/drop.html. */
#include "game.h"

#define CELL 40.f
#define PAD 6.f
#define TRACK 12
#define START_W 6
#define CPS 8.f
#define CPS_UP 1.025f
#define CPS_MAX 20.f
#define EASE_AFTER 15
#define EASE_CHANCE .4f
#define STEP_AFTER 12
#define STEP_CHANCE .25f
#define GROW_EVERY 3
#define MILESTONE 10
#define CRASH_BURST 28
#define MAXROWS 512

enum { BK_NONE = -1, BK_PINK, BK_BLUE, BK_GHOST, BK_RED, BK_GREEN, BK_COUNT };
typedef struct { int after; float chance; uint32_t col; int pts; const char *note; int slow; float fast; int grow; const char *tag; } Bonus;
static const Bonus BONUS[BK_COUNT] = {
  [BK_PINK]  = {3, .16f, C_PINK, 3, "+3 BONUS", 0, 0, 0, "BONUS"},
  [BK_BLUE]  = {8, .12f, C_BLUE, 1, "SLOW-MO", 3, 0, 0, "SLOW-MO"},
  [BK_GHOST] = {20, .1f, C_INK, 5, "+5 GHOST", 0, 0, 0, "GHOST"},
  [BK_RED]   = {6, .12f, C_RED, 4, "+4 HOT", 0, 1.6f, 0, "HOT"},
  [BK_GREEN] = {5, .1f, C_GREEN, 1, "+1 PIXEL", 0, 0, 1, "GROW"},
};
static Col bcol(int k) { return k < 0 || k == BK_GHOST ? cINK() : rgb(BONUS[k].col); }

enum { M_READY, M_PLAY, M_OVER, M_REWIND };
typedef struct { int x, w, kind; } Row;
typedef struct { int w, kind; float p; bool ease, step; } Blk;
typedef struct { float x, y, vx, vy, ang, spin; } Debris;
static struct {
  int mode; float t; Row rows[MAXROWS]; int nrows; Blk blk; bool hasBlk; int combo; float cam;
  Debris deb[64]; int ndeb; char note[64]; float noteT; int mile, score; float slow; float flash, dead, shake, cx, cy;
} st;
static Sparks SP; static Pops PO; static Wipe WIPE = {-1, false};
static const char *CRASH[] = {"MISSED THE KEY.", "OVERSHOOT.", "BAD KEYFRAME.", "TOO MUCH EASE.", "WRONG FRAME.", "OFF THE GRID.", "CTRL+Z?", "GG.", "SO CLOSE.", "NICE TRY.", "RE-RENDER?", "OUT OF FRAME."};
static const char *crashMsg = "MISSED THE KEY.";
static const char *MILES[] = {"", "FIRST PASS", "ROUGH CUT", "FINE CUT", "COLOR GRADE", "FINAL RENDER", "DELIVERED", "DIRECTOR'S CUT", "REMASTERED", "ALMOST 100", "LEGEND"};
static const char *TIPS[] = {"TIP: LINE IT UP EXACTLY FOR +1 POINT", "TIP: 3 PERFECTS IN A ROW = +1 PIXEL BACK", "TIP: ANYTHING HANGING OVER GETS CUT OFF",
  "TIP: PINK ROWS ARE WORTH +3", "TIP: CYAN ROWS SLOW THE NEXT 3 DOWN", "TIP: GHOST ROWS BLINK IN AND OUT. +5", "TIP: RED ROWS ARE FAST BUT WORTH +4",
  "TIP: GREEN ROWS GIVE YOU A PIXEL BACK", "TIP: SOME BLOCKS HOP TWO PIXELS AT A TIME", "TIP: SOME BLOCKS SPEED UP IN THE MIDDLE"};
static const char *tip = "", *lastTip = "";

static int level(void) { return st.nrows - 1; }
static float TX(void) { return (VW - TRACK * CELL) / 2; }
static float rowY(int i) { return VH - CELL * 2.6f - (i + 1) * CELL; }
static void spawn(void) {
  int w = st.rows[st.nrows - 1].w, lv = level(), prev = st.rows[st.nrows - 1].kind, kind = BK_NONE;
  static const int order[5] = {BK_GHOST, BK_RED, BK_BLUE, BK_GREEN, BK_PINK};
  if (SET[K_BONUS] && prev < 0) for (int i = 0; i < 5; i++) { int k = order[i]; if (k == BK_GHOST && !SET[K_GHOSTS]) continue;
    if (lv >= BONUS[k].after && frand() < BONUS[k].chance) { kind = k; break; } }
  bool ease = SET[K_TRICKS] && lv >= EASE_AFTER && frand() < EASE_CHANCE;
  st.blk.w = w; st.blk.kind = kind; st.blk.p = lv % 2 ? 1.f : 0.f; st.blk.ease = ease;
  st.blk.step = SET[K_TRICKS] && !ease && lv >= STEP_AFTER && frand() < STEP_CHANCE; st.hasBlk = true;
}
static void reset(void) {
  memset(&st, 0, sizeof st); st.mode = M_READY; st.rows[0].w = START_W + my_perk(1); st.rows[0].x = (TRACK - st.rows[0].w) / 2; st.rows[0].kind = BK_NONE; st.nrows = 1;
  sparks_clear(&SP); pops_clear(&PO); spawn();
}
static void start(void) { reset(); WIPE.t = -1; tip = ""; }
static int blkCol(void) {
  const Blk *b = &st.blk; float u = b->p < 1 ? b->p : 2 - b->p, e = b->ease ? .5f - .5f * cosf((float)M_PI * u) : u;
  int span = TRACK - b->w;
  if (!b->step) return (int)lroundf(e * span);
  int off = st.rows[st.nrows - 1].x % 2;
  int v = (int)lroundf((e * span - off) / 2) * 2 + off;
  int hi = span - ((span - off) % 2); return v < off ? off : v > hi ? hi : v;
}
static void shed(int col, int n, int row) {
  for (int c = 0; c < n && st.ndeb < 64; c++) { Debris *d = &st.deb[st.ndeb++];
    d->x = TX() + (col + c) * CELL + CELL / 2; d->y = rowY(row) + CELL / 2; d->vx = (frand() - .5f) * 160; d->vy = -80 - frand() * 120; d->ang = 0; d->spin = (frand() - .5f) * 10; }
}
static void note(const char *s, float t) { snprintf(st.note, sizeof st.note, "%s", s); st.noteT = t; }
static void pick_tip(const Blk *b) {
  int k = -1;
  if (b) { if (b->kind == BK_GHOST) k = 5; else if (b->kind == BK_RED) k = 6; else if (b->step) k = 8; else if (b->ease && lastTip != TIPS[9]) k = 9; }
  if (k < 0 || TIPS[k] == lastTip) { int guard = 0; do k = irand(10); while ((TIPS[k] == lastTip || (k == 5 && level() < 15) || (k >= 8 && level() < 10) || (k == 6 && level() < 4)) && guard++ < 50); }
  tip = lastTip = TIPS[k];
}
static void drop(void) {
  if (st.mode == M_REWIND || wipe_active(&WIPE)) return;
  if (st.mode == M_OVER) { if (st.dead > .45f) { st.mode = M_REWIND; sparks_clear(&SP); pops_clear(&PO); st.ndeb = 0;
      st.cam = maxf(0, (st.nrows - 7) * CELL); wipe_start(&WIPE); sfx(SFX_REWIND); } return; }
  if (st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_STACK]++; }
  if (st.mode != M_PLAY) return;
  Row top = st.rows[st.nrows - 1]; Blk b = st.blk; int bx = blkCol(), row = st.nrows;
  int lo = top.x > bx ? top.x : bx, hi = (top.x + top.w) < (bx + b.w) ? top.x + top.w : bx + b.w;
  Col ink = cINK(), yel = rgb(C_YEL), blue = rgb(C_BLUE); char buf[48];
  if (hi <= lo) {
    shed(bx, b.w, row); pick_tip(&b); st.hasBlk = false;
    st.mode = M_OVER; st.dead = 0; crashMsg = pick_line(CRASH, 12, crashMsg); sfx(SFX_CRASH); st.shake = SHAKE_MAX;
    st.cx = TX() + (bx + b.w / 2.f) * CELL; st.cy = rowY(row) + st.cam + CELL / 2;
    burst(&SP, st.cx, st.cy, CRASH_BURST, 180, 420, .7f, 16);
    best_submit(G_STACK, st.score); hist_push(G_STACK, st.score); settings_save(); return;
  }
  if (bx < lo) shed(bx, lo - bx, row);
  if (bx + b.w > hi) shed(hi, bx + b.w - hi, row);
  Row r = {lo, hi - lo, b.kind}; const Bonus *bon = b.kind >= 0 ? &BONUS[b.kind] : NULL; bool perfect = bx == top.x;
  int pts = 1 + (perfect ? 1 : 0);
  if (bon) { pts += bon->pts - (bon->slow || bon->grow ? 1 : 0); if (bon->slow) st.slow = (float)bon->slow;
    if (bon->grow && r.w < START_W + my_perk(1)) { r.w++; if (r.x + r.w > TRACK) r.x--; sfx(SFX_GROW); } }
  st.score += pts;
  if (perfect) {
    st.combo++; sfx_n(SFX_PERFECT, st.combo > 12 ? 12 : st.combo); stat_add(STT_PERFECT, 1); stat_max(STT_COMBO, st.combo);
    burst(&SP, TX() + (r.x + r.w / 2.f) * CELL, rowY(row) + st.cam + CELL / 2, 10, 120, 220, .4f, 16);
    if (SET[K_GROW] && st.combo % GROW_EVERY == 0 && r.w < START_W + my_perk(1)) { r.w++; if (r.x + r.w > TRACK) r.x--; sfx(SFX_GROW); note("+1 PIXEL", 1.1f); }
    else { if (st.combo > 1) snprintf(buf, sizeof buf, "PERFECT X%d", st.combo); else snprintf(buf, sizeof buf, "PERFECT!"); note(buf, 1.1f); }
  } else { st.combo = 0; sfx(SFX_DROP); if (bx != lo || bx + b.w != hi) sfx(SFX_SLICE); }
  if (bon) { note(bon->note, 1.3f); sfx(SFX_BONUS); burst(&SP, TX() + (r.x + r.w / 2.f) * CELL, rowY(row) + st.cam + CELL / 2, 14, 140, 240, .5f, 16); }
  else if (st.slow > 0) st.slow--;
  if (st.nrows < MAXROWS) st.rows[st.nrows++] = r;
  stat_add(STT_DROPS, 1); stat_max(STT_STACK_LEVEL, level());
  st.shake = 3;
  float px = TX() + (r.x + r.w / 2.f) * CELL, py = rowY(row) + st.cam - CELL * 4.5f;
  if (bon) { Col bc = bcol(b.kind); snprintf(buf, sizeof buf, "%s +%d", bon->tag, pts); Col tc = b.kind == BK_GHOST ? yel : ink; pops_add(&PO, buf, px, py, tc, &bc, 5, 0); }
  else if (perfect) { if (st.combo > 1) snprintf(buf, sizeof buf, "PERFECT X%d +%d", st.combo, pts); else snprintf(buf, sizeof buf, "PERFECT! +%d", pts); pops_add(&PO, buf, px, py, yel, &ink, 5, 0); }
  else { snprintf(buf, sizeof buf, "+%d", pts); pops_add(&PO, buf, px, py, ink, NULL, 4, 0); }
  if (perfect && r.w > top.w) pops_add(&PO, "+1 PIXEL", px, py - 48, ink, &blue, 4, .12f);
  if (perfect) st.flash = .25f;
  if (level() % MILESTONE == 0 && level() > st.mile) { st.mile = level(); snprintf(buf, sizeof buf, "%d! %s", level(), level() <= 100 ? MILES[level() / 10] : "KEEP STACKING");
    note(buf, 1.8f); sfx(SFX_MILE); burst(&SP, VW / 2, VH * .35f, 16, 140, 260, .6f, 16); }
  best_submit(G_STACK, st.score);
  spawn();
}
static void step(float dt) {
  if (wipe_step(&WIPE, dt)) { reset(); sfx(SFX_CUT); }
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  if (st.noteT > 0) st.noteT -= dt;
  sparks_step(&SP, dt, 1);
  int k = 0; for (int i = 0; i < st.ndeb; i++) { Debris *d = &st.deb[i]; d->x += d->vx * dt; d->y += d->vy * dt; d->vy += 1800 * dt; d->ang += d->spin * dt;
    if (d->y + st.cam < VH - CELL * .6f) st.deb[k++] = *d; } st.ndeb = k;
  pops_step(&PO, dt, 0);
  if (st.flash > 0) st.flash -= dt;
  float camTo = maxf(0, (st.nrows - 7) * CELL); st.cam += (camTo - st.cam) * minf(1, dt * 6);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (st.mode == M_REWIND) return;
  Blk *b = &st.blk;
  float cps = minf(CPS_MAX, CPS * (my_perk(2) ? .8f : 1) * powf(CPS_UP, (float)level())) * (st.slow > 0 ? .5f : 1) * (b->kind >= 0 && BONUS[b->kind].fast > 0 ? BONUS[b->kind].fast : 1);
  cps *= SET[K_SPEED] == 0 ? .75f : SET[K_SPEED] == 2 ? 1.3f : 1.f;
  float travel = maxf(1, (float)(TRACK - b->w));
  b->p = fmodf(b->p + dt * cps / travel, 2);
}
static void update(const Input *in, float dt) {
  if (((in->down & (K_A | K_B | K_X | K_DOWN)) || in->touchDown)) drop();
  step(dt);
  LIVE[G_STACK] = st.score;
}

/* ---------------- drawing ---------------- */
static bool lost(void) { return st.mode == M_OVER || st.mode == M_REWIND; }
static void draw_row(const Row *r, float y, bool moving) {
  float s = CELL - PAD, e = clampf((VH - (y + CELL)) / (CELL * 2), 0, 1);
  if (e <= 0) return;
  Col col = bcol(r->kind);
  pen_depth(moving ? Z_PLAYER : Z_BACK, CUBE);
  for (int c = 0; c < r->w; c++) {
    float x = TX() + (r->x + c) * CELL + PAD / 2;
    bool out = rippled(lost(), st.dead, st.cx, st.cy, x + s / 2, y + s / 2);
    if (e < 1) { float order = r->w > 1 ? 1 - fabsf(c - (r->w - 1) / 2.f) / ((r->w - 1) / 2.f) : 1, o = order * .6f;
      if (e <= o) continue; if (e < o + .3f) out = true; }
    pixel_cube(x, y + PAD / 2, s, 6, col, out);
  }
}
static void draw_top(void) {
  backdrop(0, st.cam * .35f);
  float cam = st.cam; Col ink = cINK();
  /* the track: two keyframe marks at the ends of the slide, like After Effects */
  float ky = rowY(st.nrows) + cam + CELL / 2;
  if (st.hasBlk && (st.mode == M_PLAY || st.mode == M_READY)) {
    pen_depth(Z_BACK, .12f);
    for (int s = 0; s < 2; s++) {
      float kx = TX() + (s ? TRACK * CELL + 26 : -26), q = 11;
      if (st.blk.ease) shape(&MESH_HOURGLASS, kx, ky, q * 2.3f, 0, ink, false, 0);   /* eased keyframe */
      else shape(&MESH_DIAMOND, kx, ky, q * 2.6f, 0, ink, false, 0);                  /* linear keyframe */
    }
  }
  for (int i = 0; i < st.nrows; i++) { float y = rowY(i) + cam; if (y > -CELL && y < VH) draw_row(&st.rows[i], y, false); }
  if (st.hasBlk && (st.mode == M_PLAY || st.mode == M_READY)) {
    bool ghostOff = st.blk.kind == BK_GHOST && st.mode == M_PLAY && fmodf(st.t * 3.2f, 1) > .5f;
    Row r = {blkCol(), st.blk.w, st.blk.kind};
    if (!ghostOff) draw_row(&r, rowY(st.nrows) + cam, true);
  }
  pen_depth(Z_MID, CUBE);
  for (int i = 0; i < st.ndeb; i++) { const Debris *d = &st.deb[i]; float s = CELL - PAD;
    pen_save(); pen_translate(d->x, d->y + cam); pen_rotate(d->ang); pixel_cube(-s / 2, -s / 2, s, 6, ink, true); pen_restore(); }
  if (st.flash > 0 && st.nrows > 1) {
    const Row *r = &st.rows[st.nrows - 1]; float y = rowY(st.nrows - 1) + cam; pen_depth(Z_BACK + .03f, 0);
    for (int c = 0; c < r->w; c++) fill_rrect(TX() + (r->x + c) * CELL + PAD / 2 + 4, y + PAD / 2 + 4, CELL - PAD - 8, CELL - PAD - 8, 4, cPAPER());
  }
  sparks_draw(&SP);
  pops_draw(&PO);
  wipe_draw(&WIPE, CELL, PAD, 6, TX(), rowY(0) + st.cam);
}
static void draw_bottom(void) {
  hud_frame("PHILLY STACK");
  hud_score(st.score, BEST[G_STACK]);
  char buf[40]; const char *msg = "", *sub = "";
  if (st.mode == M_READY) msg = "TAP TO DROP";
  else if (st.mode == M_OVER) { msg = crashMsg; sub = "TAP TO REWIND"; }
  else if (st.mode == M_REWIND || wipe_active(&WIPE)) msg = "RESETTING";
  else if (st.noteT > 0) msg = st.note;
  else { snprintf(buf, sizeof buf, "LEVEL %d", level()); msg = buf; }
  hud_message(msg, sub);
  Col ink = cINK();
  if (st.mode == M_PLAY || st.mode == M_READY) {
    /* combo meter: one pink pixel per perfect drop in a row */
    text_at("COMBO", 18, 178, 2, ink);
    int n = st.combo % GROW_EVERY;
    for (int i = 0; i < GROW_EVERY; i++) { float cx = 18 + i * 30, cy = 196;
      if (i < n) fill_rrect(cx, cy, 24, 24, 6, cPINK()); else fill_rrect(cx + 7, cy + 7, 10, 10, 3, ink); }
    /* what the next move does */
    const char *mv = st.blk.step ? "HOP" : st.blk.ease ? "EASED" : "LINEAR";
    text_at("MOTION", 200, 178, 2, ink); text_at(mv, 200, 200, 2, ink);
    if (st.blk.kind >= 0) { Col bc = bcol(st.blk.kind); fill_rrect(276, 196, 24, 24, 6, bc); }
    if (st.slow > 0) { snprintf(buf, sizeof buf, "SLOW X%d", (int)st.slow); text_at(buf, 110, 200, 2, ink); }
  } else if (*tip) { float u = minf(1, 300.f / text_width(tip)); text_c(tip, BOT_W / 2, 190, u * 1.0f, ink, NULL); }
  if (st.mode == M_READY) hud_hint("A, B, X, DOWN OR TAP: DROP     START: PAUSE");
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static void camera(float t, float *yaw, float *pitch) {
  if (SET[K_ORBIT] == 1) *yaw += sinf(t * .4f) * .012f;
  else if (SET[K_ORBIT] == 2) *yaw += sinf(t * .3f) * .025f;
}
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_STACK = {"PHILLY STACK", G_STACK, start, update, draw_top, draw_bottom, shake, camera, running, score_, over_};
