/* Philly Cycles: light cycles. You and the CPU riders leave a wall behind you; whoever hits a wall is out.
   Last rider standing wins the round, and every round the riders get faster and smarter.
   Modes: DUEL (one rider), FREE FOR ALL (three riders), BOOST (two riders, hold B to boost). */
#include "game.h"

#define GW 50
#define GH 28
#define CELL 20.f
#define OY ((VH - GH * CELL) / 2)
#define NR 4
#define BOOST_MAX 1.6f

enum { M_READY, M_PLAY, M_ROUND, M_OVER };
typedef struct { int x, y, dir, q[2], nq; bool alive; float step; } Rider;
static struct {
  int mode; float t, dead, shake, roundT; uint8_t g[GH][GW]; Rider r[NR]; int riders, round, score, outs;
  float boost; bool boosting; const char *msg; bool wonRound;
} st;
static Sparks SP; static Pops PO;
static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
static const char *CRASH[] = {"DEREZZED.", "WALLED IN.", "HEAD ON.", "BOXED OUT.", "GG.", "SO CLOSE."};

static float gx(int x) { return x * CELL + CELL / 2; }
static float gy(int y) { return OY + y * CELL + CELL / 2; }
static bool free_at(int x, int y) { return x >= 0 && y >= 0 && x < GW && y < GH && !st.g[y][x]; }
static int cpus(void) { return MODE == 0 ? 1 : MODE == 1 ? 3 : 2; }
static float rate(int i) { float b = 9 + st.round * .6f; if (b > 17) b = 17; if (i && my_perk(2)) b *= .9f; return i == 0 && st.boosting ? b * 1.8f : b; }
static Col rider_col(int i) { return i == 0 ? cPINK() : i == 1 ? cBLUE() : i == 2 ? rgb(C_YEL) : rgb(0xFFFFFF); }

static void new_round(void) {
  memset(st.g, 0, sizeof st.g); st.riders = 1 + cpus();
  static const int SX[NR] = {6, GW - 7, GW / 2, GW / 2}, SY[NR] = {GH / 2, GH / 2, 3, GH - 4}, SD[NR] = {0, 2, 1, 3};
  for (int i = 0; i < NR; i++) { st.r[i] = (Rider){SX[i], SY[i], SD[i], {0, 0}, 0, i < st.riders, i && my_perk(1) ? -6.f : 0}; if (i < st.riders) st.g[SY[i]][SX[i]] = i + 1; }
  st.boost = BOOST_MAX; st.mode = st.mode == M_READY ? M_READY : M_PLAY;
}
static void start(void) { memset(&st, 0, sizeof st); st.mode = M_READY; new_round(); sparks_clear(&SP); pops_clear(&PO); }
static void end_run(const char *why) {
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; st.msg = why ? why : pick_line(CRASH, 6, st.msg); sfx(SFX_CRASH);
  best_submit(G_CYCLE, st.score); hist_push(G_CYCLE, st.score); settings_save();
}
static void turn(int d) {
  if (st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_CYCLE]++; }   /* any direction starts the ride, even the one you face */
  Rider *p = &st.r[0]; int last = p->nq ? p->q[p->nq - 1] : p->dir;
  if (d == last || (d + 2) % 4 == last) return;
  if (p->nq < 2) p->q[p->nq++] = d;
}
/* how much room is reachable from (x, y), up to cap cells */
static int room(int x, int y, int cap) {
  if (!free_at(x, y)) return 0;
  static uint8_t seen[GH][GW]; static int qx[GW * GH], qy[GW * GH]; memset(seen, 0, sizeof seen);
  int h = 0, t = 0; qx[t] = x; qy[t++] = y; seen[y][x] = 1;
  while (h < t && t < cap) { int cx = qx[h], cy = qy[h++];
    for (int d = 0; d < 4; d++) { int nx = cx + DX[d], ny = cy + DY[d]; if (free_at(nx, ny) && !seen[ny][nx]) { seen[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } } }
  return t;
}
static void think(int i) {
#ifdef PC_AUTOPILOT
  if (getenv("PCDUMB")) return;   /* test: riders go straight into the wall */
#endif
  Rider *r = &st.r[i]; int smart = 40 + st.round * 25; if (smart > 300) smart = 300;
  int ahead = room(r->x + DX[r->dir], r->y + DY[r->dir], smart);
  bool look = !free_at(r->x + DX[r->dir], r->y + DY[r->dir]) || ahead < smart / 2 || frand() < .04f;
  if (!look) return;
  int best = r->dir, bs = ahead + (frand() < .5f ? 2 : 0);
  for (int k = 1; k <= 3; k += 2) { int d = (r->dir + k) % 4, s = room(r->x + DX[d], r->y + DY[d], smart);
    /* a little aggression: lean toward cutting you off */
    if (s > 0 && st.round > 1) { int tx = st.r[0].x + DX[st.r[0].dir] * 4, ty = st.r[0].y + DY[st.r[0].dir] * 4; if (abs(r->x + DX[d] - tx) + abs(r->y + DY[d] - ty) < abs(r->x - tx) + abs(r->y - ty)) s += 3; }
    if (s > bs) { bs = s; best = d; } }
  r->dir = best;
}
static void crash(int i) {
  Rider *r = &st.r[i]; r->alive = false; burst(&SP, gx(r->x), gy(r->y), 18, 150, 340, .6f, 14);
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (st.g[y][x] == i + 1) st.g[y][x] = 0;   /* its wall vanishes */
  if (i) { st.outs++; st.score += 5; LIVE[G_CYCLE] = st.score; best_submit(G_CYCLE, st.score); sfx(SFX_BOOM); pops_add(&PO, "+5", gx(r->x), gy(r->y) - 30, cINK(), &(Col){1, 1, 1}, 4, 0); }
}
static void move(int i) {
  Rider *r = &st.r[i];
  if (i == 0 && r->nq) { r->dir = r->q[0]; r->q[0] = r->q[1]; r->nq--; }
  if (i) think(i);
  int nx = r->x + DX[r->dir], ny = r->y + DY[r->dir];
  if (!free_at(nx, ny)) { if (i == 0) { r->alive = false; burst(&SP, gx(r->x), gy(r->y), 26, 180, 420, .7f, 16); } else crash(i); return; }
  r->x = nx; r->y = ny; st.g[ny][nx] = i + 1;
}
#ifdef PC_AUTOPILOT   /* test player for the PC harness only: ride toward the most room */
static Input bot(const Input *in) {
  Input o = *in; o.down = 0; Rider *r = &st.r[0]; if (st.mode == M_READY) { o.down = K_RIGHT; return o; }
  int best = r->dir, bs = room(r->x + DX[r->dir], r->y + DY[r->dir], 200);
  for (int k = 1; k <= 3; k += 2) { int d = (r->dir + k) % 4, s = room(r->x + DX[d], r->y + DY[d], 200); if (s > bs + 4) { bs = s; best = d; } }
  static const uint32_t K[4] = {K_RIGHT, K_DOWN, K_LEFT, K_UP}; if (best != r->dir && !r->nq) o.down = K[best]; return o;
}
#endif
static void update(const Input *in, float dt) {
#ifdef PC_AUTOPILOT
  Input bi; if (getenv("PCBOT")) { bi = bot(in); in = &bi; }
#endif
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (in->down & K_RIGHT) turn(0); if (in->down & K_DOWN) turn(1); if (in->down & K_LEFT) turn(2); if (in->down & K_UP) turn(3);
  static int sx, sy; static bool sw;
  if (in->touchDown) { sx = in->tx; sy = in->ty; sw = true; }
  if (sw && in->touching) { int dx = in->tx - sx, dy = in->ty - sy;
    if (abs(dx) > 18 || abs(dy) > 18) { if (abs(dx) > abs(dy)) turn(dx > 0 ? 0 : 2); else turn(dy > 0 ? 1 : 3); sx = in->tx; sy = in->ty; } }
  if (!in->touching) sw = false;
  if (st.mode == M_ROUND) { if ((st.roundT -= dt) <= 0) { st.round++; new_round(); } return; }
  if (st.mode != M_PLAY) return;
  st.boosting = MODE == 2 && (in->held & (K_B | K_Y)) && st.boost > 0;
  if (st.boosting) st.boost = maxf(0, st.boost - dt); else st.boost = minf(BOOST_MAX, st.boost + dt * .35f);
  for (int i = 0; i < st.riders; i++) { Rider *r = &st.r[i]; if (!r->alive) continue;
    r->step += dt * rate(i); while (r->step >= 1 && r->alive) { r->step -= 1; move(i); } }
  if (!st.r[0].alive) { end_run(NULL); return; }
  int left = 0; for (int i = 1; i < st.riders; i++) left += st.r[i].alive;
  if (!left) { st.score += 10; LIVE[G_CYCLE] = st.score; best_submit(G_CYCLE, st.score); sfx(SFX_CLEAR); st.mode = M_ROUND; st.roundT = 1.6f;
    char b[24]; snprintf(b, sizeof b, "ROUND %d CLEAR", st.round + 1); pops_add(&PO, b, VW / 2, VH / 2, rgb(C_YEL), &(Col){0, 0, 0}, 7, 0); }
}
static void draw_top(void) {
  Col ink = cINK(); bool lost = st.mode == M_OVER;
  backdrop(0, 0);
  pen_depth(Z_BACK, 0); stroke_rrect(2, OY - 4, VW - 4, GH * CELL + 8, 10, 4, tint(.5f));
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { int o = st.g[y][x]; if (!o) continue;
    bool head = st.r[o - 1].x == x && st.r[o - 1].y == y; pen_depth(head ? Z_PLAYER : Z_MID, 0);
    Col c = rider_col(o - 1); bool out = rippled(lost, st.dead, gx(st.r[0].x), gy(st.r[0].y), gx(x), gy(y));
    if (out) stroke_rrect(x * CELL + 2, OY + y * CELL + 2, CELL - 4, CELL - 4, 5, 2, c); else fill_rrect(x * CELL + 1, OY + y * CELL + 1, CELL - 2, CELL - 2, 5, c);
    if (head && !out) { pen_depth(Z_PLAYER + .02f, 0); stroke_rrect(x * CELL - 2, OY + y * CELL - 2, CELL + 4, CELL + 4, 7, 3, ink); } }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A DIRECTION TO RIDE", VW / 2, 80, 5, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48] = ""; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else { int left = 0; for (int i = 1; i < st.riders; i++) left += st.r[i].alive; snprintf(b, sizeof b, "ROUND %d  %d RIDER%s LEFT", st.round + 1, left, left == 1 ? "" : "S"); }
  if (MODE == 2) snprintf(h, sizeof h, "HOLD B: BOOST  %d%%", (int)(st.boost / BOOST_MAX * 100));
  else snprintf(h, sizeof h, "D-PAD OR SWIPE: TURN");
  score_card("PHILLY CYCLES", st.score, BEST[G_CYCLE], status, h);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || st.mode == M_ROUND; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_CYCLE = {"PHILLY CYCLES", G_CYCLE, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
