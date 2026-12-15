/* Philly Maze: eat every dot in a maze while three X's chase you. Eat a star and the X's run; catch them for points.
   Every level is a new maze, built so it has no dead ends. The middle row wraps around the sides.
   Modes: CLASSIC (3 lives), NO STARS (no power stars, 3 lives), TURBO (everything faster). */
#include "game.h"

#define MW 25
#define MH 15
#define CELL 38.f
#define OX ((VW - MW * CELL) / 2)
#define OY ((VH - MH * CELL) / 2)
#define NG 3
#define POWER_T 6.f
#define WRAP_ROW 7

enum { M_READY, M_PLAY, M_DYING, M_OVER };
enum { T_WALL, T_EMPTY, T_DOT, T_STAR };
typedef struct { int x, y, dir, want; float prog, speed; } Mover;   /* on tile (x, y), moving prog (0..1) toward the next tile in dir */
typedef struct { Mover m; float fright, home; int chain; } Ghost;
static struct {
  int mode; float t, dead, shake, dieT; uint8_t g[MH][MW]; int dots, eaten, level, lives, score, chainPts;
  Mover p; Ghost gh[NG]; float power, x2, slow; bool shield; float puT; int puX, puY, puKind; bool hasPu; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
static const char *CRASH[] = {"X MARKS THE SPOT.", "CORNERED.", "CAUGHT.", "WRONG TURN.", "GG.", "SO CLOSE."};

static float tx(int x) { return OX + x * CELL + CELL / 2; }
static float ty(int y) { return OY + y * CELL + CELL / 2; }
static bool open_at(int x, int y) { if (y == WRAP_ROW) x = (x + MW) % MW; return x >= 0 && y >= 0 && x < MW && y < MH && st.g[y][x] != T_WALL; }
static float turbo(void) { return MODE == 2 ? 1.45f : 1; }

/* a maze with no dead ends: carve a tree, then knock through every dead end, then a few extra loops */
static void build(void) {
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) st.g[y][x] = T_WALL;
  static int sx[200], sy[200]; int n = 0; sx[n] = 1; sy[n++] = 1; st.g[1][1] = T_EMPTY;
  while (n) {
    int x = sx[n - 1], y = sy[n - 1], d0 = irand(4), moved = 0;
    for (int k = 0; k < 4 && !moved; k++) { int d = (d0 + k) % 4, nx = x + DX[d] * 2, ny = y + DY[d] * 2;
      if (nx > 0 && ny > 0 && nx < MW - 1 && ny < MH - 1 && st.g[ny][nx] == T_WALL) { st.g[y + DY[d]][x + DX[d]] = T_EMPTY; st.g[ny][nx] = T_EMPTY; sx[n] = nx; sy[n++] = ny; moved = 1; } }
    if (!moved) n--;
  }
  for (int y = 1; y < MH - 1; y += 2) for (int x = 1; x < MW - 1; x += 2) {
    int exits = 0; for (int d = 0; d < 4; d++) exits += st.g[y + DY[d]][x + DX[d]] != T_WALL;
    if (exits > 1) continue;
    int d0 = irand(4); for (int k = 0; k < 4; k++) { int d = (d0 + k) % 4, wx = x + DX[d], wy = y + DY[d];
      if (wx > 0 && wy > 0 && wx < MW - 1 && wy < MH - 1 && st.g[wy][wx] == T_WALL) { st.g[wy][wx] = T_EMPTY; break; } }
  }
  for (int k = 0; k < 10; k++) { int x = 1 + irand(MW - 2), y = 1 + irand(MH - 2); if ((x + y) % 2 == 1) st.g[y][x] = T_EMPTY; }
  st.g[WRAP_ROW][0] = st.g[WRAP_ROW][MW - 1] = T_EMPTY;
  for (int x = 1; x < MW - 1; x++) if (st.g[WRAP_ROW][x] == T_WALL && (x == 1 || x == MW - 2)) st.g[WRAP_ROW][x] = T_EMPTY;
  /* the X's home in the middle is open */
  for (int x = 10; x <= 14; x++) st.g[WRAP_ROW][x] = T_EMPTY;
  st.dots = 0;
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (st.g[y][x] == T_EMPTY && !(y == WRAP_ROW && x >= 10 && x <= 14)) { st.g[y][x] = T_DOT; st.dots++; }
  if (MODE != 1) { int C[4][2] = {{1, 1}, {MW - 2, 1}, {1, MH - 2}, {MW - 2, MH - 2}};
    for (int k = 0; k < 4; k++) { if (st.g[C[k][1]][C[k][0]] == T_DOT) st.dots--; st.g[C[k][1]][C[k][0]] = T_STAR; st.dots++; } }
}
static void place(void) {
  st.p = (Mover){3, MH - 2, 0, 0, 0, 5.2f * turbo()};
  for (int i = 0; i < NG; i++) { st.gh[i] = (Ghost){{11 + i, WRAP_ROW, i == 1 ? 2 : 0, 0, 0, (4.2f + st.level * .25f) * turbo()}, 0, i * 1.5f + .8f, 0}; }
}
static void start(void) {
  memset(&st, 0, sizeof st); st.shield = shield_start(); st.mode = M_READY; st.lives = 3; build(); place();
  sparks_clear(&SP); pops_clear(&PO);
}
static void end_run(void) {
  st.mode = M_OVER; st.dead = 0; st.msg = pick_line(CRASH, 6, st.msg);
  best_submit(G_MAZE, st.score); hist_push(G_MAZE, st.score); settings_save();
}
static void points(int n, float x, float y, bool show) {
  int p = n * (st.x2 > 0 ? 2 : 1); st.score += p; LIVE[G_MAZE] = st.score; best_submit(G_MAZE, st.score);
  if (show) { char b[12]; snprintf(b, sizeof b, "+%d", p); pops_add(&PO, b, x, y - 30, cINK(), &(Col){1, 1, 1}, 4, 0); }
}
static float mx(const Mover *m) { return tx(m->x) + DX[m->dir] * m->prog * CELL; }
static float my(const Mover *m) { return ty(m->y) + DY[m->dir] * m->prog * CELL; }
/* advance a mover; at each tile centre it calls choose() to pick the next direction (or -1 to stop) */
static void advance(Mover *m, float dt, int (*choose)(Mover *, int), int who) {
  float left = m->speed * dt;
  while (left > 0) {
    if (m->prog == 0) { int d = choose(m, who); if (d < 0) return; m->dir = d; }
    float step = minf(left, 1 - m->prog); m->prog += step; left -= step;
    if (m->prog >= 1) { m->prog = 0; m->x += DX[m->dir]; m->y += DY[m->dir]; if (m->y == WRAP_ROW) m->x = (m->x + MW) % MW;
      if (who < 0) { /* the player arrives on a tile */
        uint8_t *c = &st.g[m->y][m->x];
        if (*c == T_DOT) { *c = T_EMPTY; st.eaten++; points(1, tx(m->x), ty(m->y), false); sfx_n(SFX_EAT, st.eaten % 9); }
        else if (*c == T_STAR) { *c = T_EMPTY; st.eaten++; st.power = POWER_T; points(5, tx(m->x), ty(m->y), true); sfx(SFX_GRAB);
          for (int i = 0; i < NG; i++) { Mover *q = &st.gh[i].m; st.gh[i].fright = POWER_T; if (q->prog > 0) { q->dir = (q->dir + 2) % 4; q->prog = 1 - q->prog; q->x -= DX[q->dir]; q->y -= DY[q->dir]; if (q->y == WRAP_ROW) q->x = (q->x + MW) % MW; } } st.chainPts = 20; }
        if (st.hasPu && m->x == st.puX && m->y == st.puY) { Col c = pk_col(st.puKind), ink = cINK();
          switch (st.puKind) { case PK_PINK: st.x2 = 10 * pu_mul(); pops_add(&PO, "2X POINTS", tx(m->x), ty(m->y) - 40, ink, &c, 4, 0); break;
            case PK_BLUE: st.slow = 8 * pu_mul(); pops_add(&PO, "X'S SLOWED", tx(m->x), ty(m->y) - 40, ink, &c, 4, 0); break;
            case PK_GREEN: st.shield = true; pops_add(&PO, "SHIELD UP", tx(m->x), ty(m->y) - 40, cBG(), &c, 4, 0); break;
            default: points(5, tx(m->x), ty(m->y), true); break; }
          st.hasPu = false; stat_add(STT_POWER, 1); sfx(SFX_GRAB); }
      }
    }
  }
}
static int choose_player(Mover *m, int who) {
  (void)who;
  if (open_at(m->x + DX[m->want], m->y + DY[m->want])) return m->want;
  if (open_at(m->x + DX[m->dir], m->y + DY[m->dir])) return m->dir;
  return -1;
}
static int choose_ghost(Mover *m, int who) {
  Ghost *g = &st.gh[who]; int best = -1; float bd = 0;
  int px = st.p.x, py = st.p.y;
  if (who == 1) { px += DX[st.p.dir] * 4; py += DY[st.p.dir] * 4; }        /* this one heads you off */
  bool wander = who == 2 && frand() < .5f;                                 /* this one is a bit lost */
  for (int d = 0; d < 4; d++) {
    if (d == (m->dir + 2) % 4) continue;
    int nx = m->x + DX[d], ny = m->y + DY[d]; if (!open_at(nx, ny)) continue;
    float dd = hypotf((float)(nx - px), (float)(ny - py)) + (wander ? frand() * 20 : 0);
    if (g->fright > 0) dd = -dd;
    if (best < 0 || dd < bd) { best = d; bd = dd; }
  }
  if (best < 0) best = (m->dir + 2) % 4;
  return best;
}
static void lose_life(void) {
  if (st.shield) { st.shield = false; sfx(SFX_FLAG); pops_add(&PO, "SHIELD SAVED YOU", VW / 2, 60, cBG(), &(Col){0, .65f, .31f}, 4, 0);
    for (int i = 0; i < NG; i++) { st.gh[i].m.x = 11 + i; st.gh[i].m.y = WRAP_ROW; st.gh[i].m.prog = 0; st.gh[i].home = 1.5f; } return; }
  st.mode = M_DYING; st.dieT = 0; st.shake = SHAKE_MAX; sfx(SFX_CRASH); burst(&SP, mx(&st.p), my(&st.p), 24, 160, 380, .7f, 16);
}
#ifdef PC_AUTOPILOT   /* test player for the PC harness only: walk to the nearest dot, keeping away from the X's */
static Input bot(const Input *in) {
  Input o = *in; o.held = 0; static int prev[MH][MW]; static int qx[MW * MH], qy[MW * MH]; memset(prev, -1, sizeof prev);
  int h = 0, t = 0; qx[t] = st.p.x; qy[t++] = st.p.y; prev[st.p.y][st.p.x] = 4; int fx = -1, fy = -1;
  while (h < t) { int x = qx[h], y = qy[h++];
    if ((st.g[y][x] == T_DOT || st.g[y][x] == T_STAR) && !(x == st.p.x && y == st.p.y)) { fx = x; fy = y; break; }
    for (int d = 0; d < 4; d++) { int nx = x + DX[d], ny = y + DY[d]; if (ny == WRAP_ROW) nx = (nx + MW) % MW; if (!open_at(nx, ny) || prev[ny][nx] >= 0) continue;
      bool bad = false; for (int i = 0; i < NG; i++) if (st.gh[i].fright <= 0 && st.gh[i].home <= 0 && abs(st.gh[i].m.x - nx) + abs(st.gh[i].m.y - ny) < 3) bad = true;
      if (bad) continue; prev[ny][nx] = d; qx[t] = nx; qy[t++] = ny; } }
  if (fx < 0) { o.held = K_UP << irand(4); return o; }
  int x = fx, y = fy, d = 0; while (!(x == st.p.x && y == st.p.y)) { d = prev[y][x]; x -= DX[d]; y -= DY[d]; if (y == WRAP_ROW) x = (x + MW) % MW; }
  static const uint32_t K[4] = {K_RIGHT, K_DOWN, K_LEFT, K_UP}; o.held = K[d]; return o;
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
  if (st.mode == M_DYING) { if ((st.dieT += dt) > 1.2f) { if (--st.lives <= 0) { end_run(); return; } place(); st.power = 0; st.mode = M_PLAY; } return; }
  int want = -1;
  if (in->held & K_RIGHT) want = 0; if (in->held & K_DOWN) want = 1; if (in->held & K_LEFT) want = 2; if (in->held & K_UP) want = 3;
  static int sx, sy; static bool sw;
  if (in->touchDown) { sx = in->tx; sy = in->ty; sw = true; }
  if (sw && in->touching) { int dx = in->tx - sx, dy = in->ty - sy;
    if (abs(dx) > 16 || abs(dy) > 16) { want = abs(dx) > abs(dy) ? (dx > 0 ? 0 : 2) : (dy > 0 ? 1 : 3); sx = in->tx; sy = in->ty; } }
  if (!in->touching) sw = false;
  if (want >= 0) { st.p.want = want; if (want == (st.p.dir + 2) % 4 && st.p.prog > 0) { st.p.x += DX[st.p.dir]; st.p.y += DY[st.p.dir]; if (st.p.y == WRAP_ROW) st.p.x = (st.p.x + MW) % MW; st.p.dir = want; st.p.prog = 1 - st.p.prog; } }
  if (st.mode == M_READY) { if (want >= 0) { st.mode = M_PLAY; PLAYED[G_MAZE]++; } else return; }
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt; if (st.power > 0) st.power -= dt;
  advance(&st.p, dt, choose_player, -1);
  for (int i = 0; i < NG; i++) { Ghost *g = &st.gh[i];
    if (g->home > 0) { g->home -= dt; continue; }
    if (g->fright > 0) g->fright -= dt;
    float sp = g->m.speed; g->m.speed *= g->fright > 0 ? .55f : st.slow > 0 ? .6f : 1;
    advance(&g->m, dt, choose_ghost, i); g->m.speed = sp;
    if (hypotf(mx(&g->m) - mx(&st.p), my(&g->m) - my(&st.p)) < CELL * .6f) {
      if (g->fright > 0) { points(st.chainPts, mx(&g->m), my(&g->m), true); st.chainPts *= 2; sfx(SFX_BOOM); burst(&SP, mx(&g->m), my(&g->m), 14, 140, 300, .5f, 14);
        g->m = (Mover){11 + i, WRAP_ROW, 0, 0, 0, g->m.speed}; g->fright = 0; g->home = 2.5f; }
      else { lose_life(); return; }
    }
  }
  /* a power-up now and then */
  if (!st.hasPu && (st.puT += dt) > 12) { st.puT = 0; for (int k = 0; k < 40; k++) { int x = irand(MW), y = irand(MH); if (st.g[y][x] == T_EMPTY) { st.hasPu = true; st.puX = x; st.puY = y; st.puKind = irand(PK_COUNT); break; } } }
  if (st.eaten >= st.dots) {
    st.level++; points(50, VW / 2, VH / 2, true); char b[24]; snprintf(b, sizeof b, "LEVEL %d", st.level + 1);
    pops_add(&PO, b, VW / 2, VH / 2 - 60, rgb(C_YEL), &(Col){0, 0, 0}, 7, .2f); sfx(SFX_CLEAR); st.eaten = 0; st.hasPu = false; build(); place();
  }
}
static void draw_top(void) {
  Col ink = cINK(), pk = cPINK(), bl = cBLUE(); bool lost = st.mode == M_OVER;
  backdrop(0, 0);
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
    float cx = tx(x), cy = ty(y); int c = st.g[y][x];
    if (c == T_WALL) {   /* walls as one joined line: a knot on each wall tile, bridges to wall neighbours */
      pen_depth(Z_BACK, 0); bool o = rippled(lost, st.dead, mx(&st.p), my(&st.p), cx, cy); float k = 18;
      if (o) { stroke_rrect(cx - k / 2, cy - k / 2, k, k, 5, 2, ink); continue; }
      fill_rrect(cx - k / 2, cy - k / 2, k, k, 6, ink);
      if (x + 1 < MW && st.g[y][x + 1] == T_WALL) fill_rect(cx, cy - k / 2, CELL, k, ink);
      if (y + 1 < MH && st.g[y + 1][x] == T_WALL) fill_rect(cx - k / 2, cy, k, CELL, ink); }
    else if (c == T_DOT) { pen_depth(Z_MID, 0); fill_rrect(cx - 4, cy - 4, 8, 8, 2, ink); }
    else if (c == T_STAR) { pen_depth(Z_MID, 0); shape(&MESH_STAR, cx, cy, 26 + sinf(st.t * 8) * 4, st.t * 2, pk, false, 0); }
  }
  if (st.hasPu) { pen_depth(Z_MID, 0); draw_pickup(st.puKind, tx(st.puX), ty(st.puY), 26, pk_col(st.puKind), true); }
  for (int i = 0; i < NG; i++) { Ghost *g = &st.gh[i]; if (g->home > 0 && fmodf(st.t * 6, 2) < 1) continue;
    Col c = g->fright > 0 ? (g->fright < 1.5f && fmodf(st.t * 8, 2) < 1 ? cBG() : tint(.45f)) : (i == 0 ? pk : i == 1 ? bl : rgb(0xFFFFFF));
    pen_depth(Z_PLAYER, 0); shape(&MESH_X, mx(&g->m), my(&g->m), CELL * .9f, sinf(st.t * 5 + i) * .2f, c, false, 0);
    if (g->fright <= 0) { pen_depth(Z_PLAYER + .01f, 0); shape(&MESH_X, mx(&g->m), my(&g->m), CELL * .9f, sinf(st.t * 5 + i) * .2f, ink, true, 3); } }
  if (st.mode != M_DYING || fmodf(st.dieT * 10, 2) < 1) {
    pen_depth(Z_PLAYER + .03f, 0); float a = st.mode == M_PLAY ? fabsf(sinf(st.t * 14)) * .5f : .3f, ang = st.p.dir * (float)M_PI / 2;
    Col pc = st.shield ? rgb(C_GREEN) : rgb(C_YEL);
    fill_circle(mx(&st.p), my(&st.p), CELL * .42f, ink); fill_circle(mx(&st.p), my(&st.p), CELL * .36f, pc);
    /* the mouth */
    float r = CELL * .5f, x = mx(&st.p), y = my(&st.p);
    pen_depth(Z_PLAYER + .04f, 0); fill_tri3(x, y, x + cosf(ang - a) * r, y + sinf(ang - a) * r, x + cosf(ang + a) * r, y + sinf(ang + a) * r, cBG());
  }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A DIRECTION", VW / 2, VH / 2, 5, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48] = ""; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else snprintf(b, sizeof b, "LEVEL %d  %d LI%s  %d%%", st.level + 1, st.lives, st.lives == 1 ? "FE" : "VES", st.dots ? st.eaten * 100 / st.dots : 0);
  if (st.mode == M_PLAY) { int n = 0; if (st.power > 0) n += snprintf(h + n, sizeof h - n, "CATCH THE X'S!  "); if (st.x2 > 0) n += snprintf(h + n, sizeof h - n, "2X  "); if (st.shield) snprintf(h + n, sizeof h - n, "SHIELD"); }
  if (!*h) snprintf(h, sizeof h, "D-PAD OR SWIPE: STEER");
  score_card("PHILLY MAZE", st.score, BEST[G_MAZE], status, h);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || st.mode == M_DYING; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_MAZE = {"PHILLY MAZE", G_MAZE, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
