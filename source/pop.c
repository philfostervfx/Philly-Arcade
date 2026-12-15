/* Philly Pop: aim and shoot bubbles into the pile. Three or more of a kind pop, and anything left hanging falls for
   double points. Each color also has its own shape inside, so you can tell them apart in any theme.
   Modes: CLASSIC (a new row drops in after every 6 shots that don't pop), ENDLESS (a new row every 5 shots, always),
   TIMED (a new row every 9 seconds). Don't let the pile reach the line. */
#include "game.h"

#define BCOL 12
#define BROW 14
#define BR 22.f
#define RH (BR * 1.732f)
#define X0 (VW / 2 - (BCOL * BR * 2 + BR) / 2)
#define Y0 16.f
#define LOSE_Y 500.f
#define SX (VW / 2)
#define SY 556.f
#define SHOT_V 1150.f
#define NC 4

enum { M_READY, M_PLAY, M_OVER };
static struct {
  int mode; float t, dead, shake; int8_t g[BROW][BCOL]; int shift;   /* g: color + 1, 0 = empty. shift: which rows are pushed right */
  float aim; int cur, next; bool flying; float fx, fy, vx, vy; int shots, misses, score, popped; float rowT, fall[64][4]; int nfall;
  float x2; const char *msg;
} st;
static Sparks SP; static Pops PO;

static int breather(void) { return my_perk(1) ? 2 : 0; }   /* BREATHER perk */
static int every(void) { return 5 + breather(); }
static Col bcol(int c) { static const uint32_t C[NC] = {C_PINK, C_BLUE, C_YEL, 0xFFFFFF}; return rgb(C[c]); }
static const Mesh *bmesh(int c) { return c == 0 ? &MESH_STAR : c == 1 ? &MESH_X : c == 2 ? &MESH_TRI : &MESH_BOLT; }
static bool odd(int r) { return ((r + st.shift) & 1) != 0; }
static float cx(int r, int c) { return X0 + BR + c * BR * 2 + (odd(r) ? BR : 0); }
static float cy(int r) { return Y0 + BR + r * RH; }
static int ncols(int r) { return odd(r) ? BCOL - 1 : BCOL; }
static int colors_left(int *mask) { int m = 0; for (int r = 0; r < BROW; r++) for (int c = 0; c < BCOL; c++) if (st.g[r][c]) m |= 1 << (st.g[r][c] - 1); *mask = m; return m; }
static int pick_color(void) { int m; colors_left(&m); if (!m) return irand(NC); int c; do c = irand(NC); while (!(m >> c & 1)); return c; }
static void fill_row(int r) { for (int c = 0; c < BCOL; c++) st.g[r][c] = c < ncols(r) ? 1 + irand(NC) : 0; }
static void start(void) {
  memset(&st, 0, sizeof st); st.mode = M_READY; st.aim = -(float)M_PI / 2;
  for (int r = 0; r < 5; r++) fill_row(r);
  st.cur = pick_color(); st.next = pick_color(); sparks_clear(&SP); pops_clear(&PO);
}
static void end_run(const char *why) {
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; st.msg = why; sfx(SFX_CRASH);
  best_submit(G_POP, st.score); hist_push(G_POP, st.score); settings_save();
}
static void add(int n) { st.score += n * (st.x2 > 0 ? 2 : 1); LIVE[G_POP] = st.score; best_submit(G_POP, st.score); }
/* neighbours on the hex grid */
static int nbrs(int r, int c, int *nr, int *nc) {
  int n = 0, o = odd(r) ? 1 : 0;
  int D[6][2] = {{0, -1}, {0, 1}, {-1, o - 1}, {-1, o}, {1, o - 1}, {1, o}};
  for (int k = 0; k < 6; k++) { int rr = r + D[k][0], cc = c + D[k][1]; if (rr >= 0 && rr < BROW && cc >= 0 && cc < ncols(rr)) { nr[n] = rr; nc[n++] = cc; } }
  return n;
}
static bool over_line(void) { for (int r = 0; r < BROW; r++) for (int c = 0; c < BCOL; c++) if (st.g[r][c] && cy(r) + BR > LOSE_Y) return true; return false; }
static void push_row(void) {
  for (int c = 0; c < BCOL; c++) if (st.g[BROW - 1][c]) { end_run("BURIED."); return; }
  memmove(st.g[1], st.g[0], sizeof(st.g[0]) * (BROW - 1)); st.shift ^= 1; fill_row(0); sfx(SFX_DROP); st.shake = 5;
  if (over_line()) end_run("THE PILE WINS.");
}
static void resolve(int r, int c) {
  static uint8_t seen[BROW][BCOL]; static int qr[BROW * BCOL], qc[BROW * BCOL]; int nr[6], nc[6];
  int col = st.g[r][c], h = 0, t = 0; memset(seen, 0, sizeof seen); seen[r][c] = 1; qr[t] = r; qc[t++] = c;
  while (h < t) { int a = qr[h], b = qc[h++], n = nbrs(a, b, nr, nc);
    for (int k = 0; k < n; k++) if (!seen[nr[k]][nc[k]] && st.g[nr[k]][nc[k]] == col) { seen[nr[k]][nc[k]] = 1; qr[t] = nr[k]; qc[t++] = nc[k]; } }
  if (t < 3) { st.misses++; sfx(SFX_BLIP);
    if ((MODE == 0 && st.misses >= 6 + breather()) || (MODE == 1 && st.shots % every() == 0)) { st.misses = 0; push_row(); }
    return; }
  for (int i = 0; i < t; i++) { st.g[qr[i]][qc[i]] = 0; burst(&SP, cx(qr[i], qc[i]), cy(qr[i]), 4, 100, 220, .35f, 12); }
  add(t); st.popped += t; sfx_n(SFX_EAT, t % 9);
  /* anything no longer hanging from the top falls */
  memset(seen, 0, sizeof seen); h = t = 0;
  for (int cc = 0; cc < BCOL; cc++) if (st.g[0][cc]) { seen[0][cc] = 1; qr[t] = 0; qc[t++] = cc; }
  while (h < t) { int a = qr[h], b = qc[h++], n = nbrs(a, b, nr, nc);
    for (int k = 0; k < n; k++) if (!seen[nr[k]][nc[k]] && st.g[nr[k]][nc[k]]) { seen[nr[k]][nc[k]] = 1; qr[t] = nr[k]; qc[t++] = nc[k]; } }
  int dropped = 0;
  for (int rr = 0; rr < BROW; rr++) for (int cc = 0; cc < BCOL; cc++) if (st.g[rr][cc] && !seen[rr][cc]) {
    if (st.nfall < 64) { st.fall[st.nfall][0] = cx(rr, cc); st.fall[st.nfall][1] = cy(rr); st.fall[st.nfall][2] = 0; st.fall[st.nfall][3] = st.g[rr][cc] - 1; st.nfall++; }
    st.g[rr][cc] = 0; dropped++; }
  if (dropped) { add(dropped * 2); char b[24]; snprintf(b, sizeof b, "+%d DROP!", dropped * 2); pops_add(&PO, b, VW / 2, 300, rgb(C_YEL), &(Col){0, 0, 0}, 5, 0); sfx(SFX_MILE); }
  if (t + dropped >= (my_perk(2) ? 6 : 8)) { st.x2 = my_perk(2) ? 15 : 10; pops_add(&PO, "BIG POP: 2X POINTS", VW / 2, 240, cINK(), &(Col){1, 0, .6f}, 5, .2f); }
  int m; if (!colors_left(&m)) { add(50); pops_add(&PO, "BOARD CLEAR! +50", VW / 2, 200, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0); sfx(SFX_CLEAR); for (int r2 = 0; r2 < 4; r2++) fill_row(r2); }
  if (MODE == 1 && st.shots % every() == 0) push_row();
}
static void land(void) {
  /* the nearest empty cell to where the bubble stopped */
  int br = -1, bc = -1; float bd = 1e9f;
  for (int r = 0; r < BROW; r++) for (int c = 0; c < ncols(r); c++) if (!st.g[r][c]) { float d = hypotf(cx(r, c) - st.fx, cy(r) - st.fy); if (d < bd) { bd = d; br = r; bc = c; } }
  st.flying = false; if (br < 0) { end_run("BURIED."); return; }
  st.g[br][bc] = st.cur + 1; st.cur = st.next; st.next = pick_color();
  resolve(br, bc);
  if (st.mode == M_PLAY && over_line()) end_run("THE PILE WINS.");
}
#ifdef PC_AUTOPILOT   /* test player for the PC harness only: aim straight at an exposed bubble of the same color */
static Input bot(const Input *in) {
  Input o = *in; o.down = 0; static float wait; if ((wait -= 1 / 60.f) > 0 || st.flying) return o;
  float best = -1, ba = -(float)M_PI / 2;
  for (int r = 0; r < BROW; r++) for (int c = 0; c < ncols(r); c++) if (st.g[r][c] == st.cur + 1) {
    int nr[6], nc[6], n = nbrs(r, c, nr, nc); bool open = false; for (int k = 0; k < n; k++) if (nr[k] > r && !st.g[nr[k]][nc[k]]) open = true;
    if (r == BROW - 1 || open) { float sc = cy(r) + frand() * 20; if (sc > best) { best = sc; ba = atan2f(cy(r) + RH - SY, cx(r, c) - SX); } } }
  st.aim = clampf(ba, -(float)M_PI + .2f, -.2f); o.down = K_A; wait = .25f; return o;
}
#endif
static void update(const Input *in, float dt) {
#ifdef PC_AUTOPILOT
  Input bi; if (getenv("PCBOT")) { bi = bot(in); in = &bi; }
#endif
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  for (int i = 0; i < st.nfall; i++) { st.fall[i][2] += 1400 * dt; st.fall[i][1] += st.fall[i][2] * dt; }
  while (st.nfall && st.fall[st.nfall - 1][1] > VH + 40) st.nfall--;
  if (st.mode == M_OVER) { st.dead += dt; return; }
  /* aim: d-pad turns; on the touch screen the bubble aims where you touch and fires when you let go */
  float turn = ((in->held & K_RIGHT) ? 1.f : 0.f) - ((in->held & K_LEFT) ? 1.f : 0.f);
  st.aim += turn * ((in->held & (K_L | K_R)) ? .6f : 1.6f) * dt;
  if (in->touching) { float x = in->tx / (float)BOT_W * VW - SX, y = in->ty / (float)BOT_H * VH * .7f - SY; st.aim = atan2f(y, x); }
  st.aim = clampf(st.aim, -(float)M_PI + .2f, -.2f);
  bool fire = (in->down & (K_A | K_UP | K_B)) || in->touchUp;
  if (in->down & (K_X | K_Y)) { int t = st.cur; st.cur = st.next; st.next = t; sfx(SFX_CLICK); }
  if (st.mode == M_READY) { if (fire) { st.mode = M_PLAY; PLAYED[G_POP]++; } else return; }
  if (st.x2 > 0) st.x2 -= dt;
  if (MODE == 2 && (st.rowT += dt) > 9 + breather() * 1.5f) { st.rowT = 0; push_row(); if (st.mode != M_PLAY) return; }
  if (!st.flying && fire) { st.flying = true; st.fx = SX; st.fy = SY; st.vx = cosf(st.aim) * SHOT_V; st.vy = sinf(st.aim) * SHOT_V; st.shots++; sfx(SFX_SHOOT); }
  if (st.flying) {
    int n = (int)ceilf(SHOT_V * dt / 8);
    for (int k = 0; k < n && st.flying; k++) {
      st.fx += st.vx * dt / n; st.fy += st.vy * dt / n;
      if (st.fx < X0 + BR) { st.fx = X0 + BR; st.vx = fabsf(st.vx); sfx(SFX_BOUNCE); }
      if (st.fx > X0 + BCOL * BR * 2 + BR - BR) { st.fx = X0 + BCOL * BR * 2; st.vx = -fabsf(st.vx); sfx(SFX_BOUNCE); }
      if (st.fy < Y0 + BR) { land(); break; }
      for (int r = 0; r < BROW && st.flying; r++) for (int c = 0; c < ncols(r); c++) if (st.g[r][c] && hypotf(cx(r, c) - st.fx, cy(r) - st.fy) < BR * 1.75f) { land(); break; }
    }
  }
}
static void bubble(float x, float y, int c, float s, bool out) {
  Col ink = cINK();
  if (out) { fill_circle(x, y, s, ink); fill_circle(x, y, s - 3, cBG()); return; }
  fill_circle(x, y, s, ink); fill_circle(x, y, s - 3, bcol(c));
  pen_depth(pen_z() + .01f, 0); shape(bmesh(c), x, y, s * .9f, c == 2 ? 0 : st.t * .3f, rgb(0x000000), false, 0);
}
static void draw_top(void) {
  Col ink = cINK(), pk = cPINK(); bool lost = st.mode == M_OVER;
  backdrop(0, 0);
  pen_depth(Z_BACK, 0); float w = BCOL * BR * 2 + BR;
  fill_rect(X0 - 10, 0, 6, VH, tint(.35f)); fill_rect(X0 + w + 4, 0, 6, VH, tint(.35f));
  for (int x = 0; x < 14; x++) fill_rect(X0 + x * w / 14, LOSE_Y, w / 28, 4, pk);
  for (int r = 0; r < BROW; r++) for (int c = 0; c < BCOL; c++) if (st.g[r][c]) { pen_depth(Z_MID, 0);
    bubble(cx(r, c), cy(r), st.g[r][c] - 1, BR, rippled(lost, st.dead, SX, SY, cx(r, c), cy(r))); }
  for (int i = 0; i < st.nfall; i++) { pen_depth(Z_PLAYER, 0); bubble(st.fall[i][0], st.fall[i][1], (int)st.fall[i][3], BR, false); }
  /* aim guide: dots along the first bounce */
  if (st.mode != M_OVER) { float x = SX, y = SY, vx = cosf(st.aim), vy = sinf(st.aim);
    for (int k = 1; k < 26; k++) { x += vx * 22; y += vy * 22; if (x < X0 + BR) { x = 2 * (X0 + BR) - x; vx = -vx; } if (x > X0 + w - BR) { x = 2 * (X0 + w - BR) - x; vx = -vx; }
      if (y < Y0) break; pen_depth(Z_MID, 0); fill_circle(x, y, 3.5f, tint(.5f)); } }
  pen_depth(Z_PLAYER, 0); fill_rrect(SX - 40, SY + 20, 80, 24, 10, ink);
  if (st.flying) bubble(st.fx, st.fy, st.cur, BR, false); else if (!lost) bubble(SX, SY, st.cur, BR, false);
  pen_depth(Z_PLAYER, 0); text_c("NEXT", SX + 120, SY - 26, 2, ink, NULL); bubble(SX + 120, SY + 4, st.next, BR * .7f, false);
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("AIM, THEN PRESS A", VW / 2, 430, 5, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48] = ""; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else if (MODE == 2) snprintf(b, sizeof b, "NEW ROW IN %d", (int)ceilf(9 + breather() * 1.5f - st.rowT));
  else if (MODE == 0) snprintf(b, sizeof b, "NEW ROW IN %d SHOTS", 6 + breather() - st.misses);
  else snprintf(b, sizeof b, "NEW ROW IN %d SHOTS", every() - st.shots % every());
  if (st.x2 > 0) snprintf(h, sizeof h, "2X POINTS"); else snprintf(h, sizeof h, "D-PAD: AIM  A: SHOOT  X: SWAP");
  score_card("PHILLY POP", st.score, BEST[G_POP], status, h);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_POP = {"PHILLY POP", G_POP, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
