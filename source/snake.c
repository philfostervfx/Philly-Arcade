/* Philly Snake: a snake of rounded pixels eats stars and grows. Bolt coins, hourglasses, shields and 2X show up now and then.
   Modes: CLASSIC (walls kill), NO WALLS (wrap around), SPEED RUN (60 seconds, walls wrap). */
#include "game.h"

#define CELL 40.f
#define COLS 25
#define ROWS 14
#define OY 20.f
#define MAXLEN (COLS * ROWS)
#define PU_LIFE 8.f
#define RUN_TIME 60.f

enum { M_READY, M_PLAY, M_OVER };
typedef struct { int x, y; } P;
static struct {
  int mode; P body[MAXLEN]; int len, grow, dir, q[2], nq; float stepT, t, dead, shake;
  P food; P pu; int puKind; float puT; bool hasPu;
  float x2, slow; bool shield; int score, eaten; float left; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
static const char *CRASH[] = {"BIT YOURSELF.", "HIT THE WALL.", "TOO LONG.", "SNAKE EYES.", "TANGLED UP.", "GG.", "SO CLOSE.", "NOM NO MORE."};
static bool walls(void) { return MODE == 0; }

static bool on_body(int x, int y, int from) { for (int i = from; i < st.len; i++) if (st.body[i].x == x && st.body[i].y == y) return true; return false; }
static P free_cell(void) {
  P p; int guard = 0;
  do { p.x = irand(COLS); p.y = irand(ROWS); } while ((on_body(p.x, p.y, 0) || (p.x == st.food.x && p.y == st.food.y) || (st.hasPu && p.x == st.pu.x && p.y == st.pu.y)) && guard++ < 500);
  return p;
}
static float cx(int x) { return x * CELL + CELL / 2; }
static float cy(int y) { return OY + y * CELL + CELL / 2; }

static void start(void) {
  memset(&st, 0, sizeof st); st.shield = shield_start(); st.mode = M_READY; st.len = 4; st.dir = 0;
  for (int i = 0; i < st.len; i++) { st.body[i].x = 8 - i; st.body[i].y = ROWS / 2; }
  st.food = free_cell(); st.left = RUN_TIME;
  sparks_clear(&SP); pops_clear(&PO);
}
static void die(const char *why) {
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; st.msg = why ? why : pick_line(CRASH, 8, st.msg); sfx(SFX_CRASH);
  burst(&SP, cx(st.body[0].x), cy(st.body[0].y), 26, 180, 420, .7f, 16);
  best_submit(G_SNAKE, st.score); hist_push(G_SNAKE, st.score); settings_save();
}
static void turn(int d) {
  if (st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_SNAKE]++; }   /* any direction starts, even the one you face */
  int last = st.nq ? st.q[st.nq - 1] : st.dir;
  if (d == last || (d + 2) % 4 == last) return;
  if (st.nq < 2) st.q[st.nq++] = d;
}
static float speed(void) {           /* steps per second */
  float s = MODE == 2 ? 11 : minf(15, 7 + st.eaten * .18f);
  return st.slow > 0 ? s * .6f : s;
}
static void eat_pu(void) {
  Col ink = cINK(), bg = cBG(), c = pk_col(st.puKind); float x = cx(st.pu.x), y = cy(st.pu.y);
  switch (st.puKind) {
    case PK_PINK: st.x2 = 8 * pu_mul(); pops_add(&PO, "2X POINTS", x, y - 50, ink, &c, 5, 0); break;
    case PK_BLUE: st.slow = 6 * pu_mul(); pops_add(&PO, "SLOW-MO", x, y - 50, ink, &c, 5, 0); break;
    case PK_GREEN: st.shield = true; pops_add(&PO, "SHIELD UP", x, y - 50, bg, &c, 5, 0); break;
    default: st.score += 5; pops_add(&PO, "+5", x, y - 50, rgb(C_YEL), &c, 6, 0); break;
  }
  stat_add(STT_POWER, 1); sfx(SFX_GRAB); st.hasPu = false; burst(&SP, x, y, 12, 120, 240, .5f, 14);
}
static void step(void) {
  if (st.nq) { st.dir = st.q[0]; st.q[0] = st.q[1]; st.nq--; }
  P h = st.body[0]; h.x += DX[st.dir]; h.y += DY[st.dir];
  bool out = h.x < 0 || h.y < 0 || h.x >= COLS || h.y >= ROWS;
  if (out) {
    if (walls() && !st.shield) { die("HIT THE WALL."); return; }
    if (walls()) { st.shield = false; sfx(SFX_FLAG); }
    h.x = (h.x + COLS) % COLS; h.y = (h.y + ROWS) % ROWS;
  }
  bool grows = st.grow > 0;
  if (on_body(h.x, h.y, 0) && !(h.x == st.body[st.len - 1].x && h.y == st.body[st.len - 1].y && !grows)) {
    if (st.shield) { st.shield = false; sfx(SFX_FLAG); pops_add(&PO, "SHIELD SAVED YOU", VW / 2, 80, cBG(), &(Col){0, .65f, .31f}, 4, 0); }
    else { die("BIT YOURSELF."); return; }
  }
  if (grows) { if (st.len < MAXLEN) st.len++; st.grow--; }
  memmove(st.body + 1, st.body, sizeof(P) * (st.len - 1)); st.body[0] = h;
  if (h.x == st.food.x && h.y == st.food.y) {
    int pts = st.x2 > 0 ? 2 : 1; st.score += pts; st.eaten++; st.grow += 1;
    stat_add(STT_SNAKE_STARS, 1); stat_max(STT_SNAKE_LEN, st.len + st.grow);
    sfx_n(SFX_EAT, st.eaten % 9); burst(&SP, cx(h.x), cy(h.y), 10, 120, 240, .4f, 14);
    if (st.eaten % 10 == 0) { char b[24]; snprintf(b, sizeof b, "%d STARS!", st.eaten); pops_add(&PO, b, VW / 2, 90, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0); sfx(SFX_MILE); }
    st.food = free_cell();
    if (!st.hasPu && st.eaten % 4 == 0 && frand() < .7f) { st.hasPu = true; st.pu = free_cell(); st.puKind = irand(PK_COUNT); st.puT = PU_LIFE; }
    best_submit(G_SNAKE, st.score);
  }
  if (st.hasPu && h.x == st.pu.x && h.y == st.pu.y) eat_pu();
}
static void update(const Input *in, float dt) {
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (in->down & K_RIGHT) turn(0); if (in->down & K_DOWN) turn(1); if (in->down & K_LEFT) turn(2); if (in->down & K_UP) turn(3);
  /* swipe on the touch screen */
  static int sx, sy; static bool sw;
  if (in->touchDown) { sx = in->tx; sy = in->ty; sw = true; }
  if (sw && in->touching) { int dx = in->tx - sx, dy = in->ty - sy;
    if (abs(dx) > 18 || abs(dy) > 18) { if (abs(dx) > abs(dy)) turn(dx > 0 ? 0 : 2); else turn(dy > 0 ? 1 : 3); sx = in->tx; sy = in->ty; } }
  if (!in->touching) sw = false;
  if (st.mode != M_PLAY) return;
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt;
  if (st.hasPu && (st.puT -= dt) <= 0) st.hasPu = false;
  if (MODE == 2) { st.left -= dt; if (st.left <= 0) { st.left = 0; die("TIME!"); return; } }
  st.stepT += dt * speed();
  while (st.stepT >= 1 && st.mode == M_PLAY) { st.stepT -= 1; step(); }
  LIVE[G_SNAKE] = st.score;
}

static void draw_top(void) {
  Col ink = cINK(), pink = cPINK(); bool lost = st.mode == M_OVER;
  backdrop(0, 0);
  pen_depth(Z_BACK, 0);
  if (walls()) { Col w = tint(.35f); for (int x = 0; x < COLS; x++) { fill_rrect(x * CELL + 6, 4, CELL - 12, 10, 4, w); fill_rrect(x * CELL + 6, VH - 14, CELL - 12, 10, 4, w); } }
  /* the star to eat, and a power-up */
  pen_depth(Z_MID, 0); shape(&MESH_STAR, cx(st.food.x), cy(st.food.y), 34 + sinf(st.t * 6) * 3, st.t, pink, false, 0);
  if (st.hasPu && (st.puT > 2 || fmodf(st.t * 8, 2) < 1.4f)) draw_pickup(st.puKind, cx(st.pu.x), cy(st.pu.y), 32, pk_col(st.puKind), true);
  /* the snake: ink pixels, the head in pink */
  for (int i = st.len - 1; i >= 0; i--) {
    float x = cx(st.body[i].x), y = cy(st.body[i].y), s = CELL - 6;
    bool out = rippled(lost, st.dead, cx(st.body[0].x), cy(st.body[0].y), x, y);
    pen_depth(i ? Z_MID : Z_PLAYER, 0);
    Col c = i ? ink : (st.shield ? rgb(C_GREEN) : pink);
    pixel_cube(x - s / 2, y - s / 2, s, 8, c, out);
    if (!i && !out) { /* eyes look where it's going */
      float ex = DX[st.dir] * 6, ey = DY[st.dir] * 6, px = -DY[st.dir] * 8, py = DX[st.dir] * 8; pen_depth(Z_PLAYER + .02f, 0);
      fill_rrect(x + ex + px - 4, y + ey + py - 4, 8, 8, 2, ink); fill_rrect(x + ex - px - 4, y + ey - py - 4, 8, 8, 2, ink);
    }
  }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A DIRECTION", VW / 2, VH - 70, 5, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48] = ""; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else if (MODE == 2) snprintf(b, sizeof b, "0:%02d LEFT", (int)ceilf(st.left));
  else snprintf(b, sizeof b, "LENGTH %d", st.len);
  if (st.mode == M_PLAY) { int n = 0; if (st.x2 > 0) n += snprintf(h + n, sizeof h - n, "2X  "); if (st.slow > 0) n += snprintf(h + n, sizeof h - n, "SLOW-MO  "); if (st.shield) snprintf(h + n, sizeof h - n, "SHIELD"); }
  if (!*h) snprintf(h, sizeof h, "D-PAD OR SWIPE: TURN");
  score_card("PHILLY SNAKE", st.score, BEST[G_SNAKE], status, h);
  /* active power-ups as icons */
  float x = 290; pen_depth(0, 0);
  if (st.shield) { draw_pickup(PK_GREEN, x, 153, 22, rgb(C_GREEN), true); x -= 30; }
  if (st.slow > 0) { draw_pickup(PK_BLUE, x, 153, 22, rgb(C_BLUE), true); x -= 30; }
  if (st.x2 > 0) draw_pickup(PK_PINK, x, 153, 22, rgb(C_PINK), true);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_SNAKE = {"PHILLY SNAKE", G_SNAKE, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
