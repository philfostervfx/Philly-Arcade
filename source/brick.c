/* Philly Breaker: a paddle, a star for a ball, and a wall of pixel bricks.
   Pink bricks take two hits, cyan bricks drop a power-up. The red power-up here is MULTIBALL.
   Modes: CLASSIC (3 balls, levels), ONE BALL (1 ball), ENDLESS (the wall creeps down; don't let it reach you). */
#include "game.h"

#define FX0 40.f
#define FX1 960.f
#define FY0 40.f
#define BCOLS 12
#define BROWS 10
#define BW 70.f
#define BH 28.f
#define BGAP 6.f
#define BX0 (FX0 + 6)
#define BY0 74.f
#define PADY 556.f
#define PADW 150.f
#define PADBIG 230.f
#define PADH 18.f
#define BR 12.f
#define MAXB 6
#define MAXDROP 6
#define CREEP 11.f                       /* ENDLESS: seconds between rows */

enum { M_READY, M_PLAY, M_OVER };
enum { B_NONE, B_INK, B_ARMOR, B_GIFT };
typedef struct { float x, y, vx, vy; bool on; } Ball;
typedef struct { float x, y; int kind; bool on; } Drop;
static struct {
  int mode; float t, dead, shake; int level, lives, score, broken, combo;
  uint8_t br[BROWS][BCOLS]; float hitFx[BROWS][BCOLS];
  float px, pvx; bool stuck; Ball b[MAXB]; Drop d[MAXDROP];
  float x2, slow, big; bool shield; float creep; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const char *CRASH[] = {"DROPPED IT.", "THROUGH THE GAP.", "BUTTERFINGERS.", "THE FLOOR WINS.", "GG.", "SO CLOSE."};

static float padw(void) { return st.big > 0 ? PADBIG : PADW; }
static float bx(int c) { return BX0 + c * (BW + BGAP); }
static float by(int r) { return BY0 + r * (BH + BGAP); }
static float speed(void) { float s = minf(820, 470 + st.level * 30 + st.broken * 1.2f); return st.slow > 0 ? s * .6f : s; }
static int bricks_left(void) { int n = 0; for (int r = 0; r < BROWS; r++) for (int c = 0; c < BCOLS; c++) n += st.br[r][c] != B_NONE; return n; }
static int brick_kind(void) { float a = minf(.35f, .08f + st.level * .04f); float f = frand(); return f < .12f ? B_GIFT : f < .12f + a ? B_ARMOR : B_INK; }
static void fill_row(int r) { for (int c = 0; c < BCOLS; c++) st.br[r][c] = frand() < .12f ? B_NONE : brick_kind(); }
static void build_level(void) {
  memset(st.br, 0, sizeof st.br);
  int rows = MODE == 2 ? 4 : (int)minf(8, 4 + st.level);
  int pat = st.level % 4;
  for (int r = 0; r < rows; r++) for (int c = 0; c < BCOLS; c++) {
    bool on = pat == 0 ? true : pat == 1 ? ((r + c) % 2 == 0 || r == 0) : pat == 2 ? (c != 5 && c != 6) || r < 2 : abs(c * 2 - (BCOLS - 1)) <= (rows - r) * 3;
    st.br[r][c] = on ? brick_kind() : B_NONE;
  }
}
static void reset_ball(void) {
  memset(st.b, 0, sizeof st.b); st.b[0].on = true; st.stuck = true;
  st.b[0].x = st.px; st.b[0].y = PADY - BR - 2;
}
static void start(void) {
  memset(&st, 0, sizeof st); st.shield = shield_start(); st.mode = M_READY; st.level = 0; st.lives = MODE == 1 ? 1 : 3; st.px = VW / 2;
  build_level(); reset_ball(); st.creep = CREEP;
  sparks_clear(&SP); pops_clear(&PO);
}
static void end_run(const char *why) {
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; st.msg = why ? why : pick_line(CRASH, 6, st.msg); sfx(SFX_CRASH);
  burst(&SP, st.px, PADY, 26, 180, 420, .7f, 16);
  best_submit(G_BRICK, st.score); hist_push(G_BRICK, st.score); settings_save();
}
static void launch(void) {
  if (!st.stuck) return;
  if (st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_BRICK]++; }
  st.stuck = false; float a = -1.2f + frand() * .3f; st.b[0].vx = cosf(a) * speed(); st.b[0].vy = -fabsf(sinf(a)) * speed(); sfx(SFX_FLAP);
}
static void add_points(int n, float x, float y) {
  int p = n * (st.x2 > 0 ? 2 : 1); st.score += p; LIVE[G_BRICK] = st.score; best_submit(G_BRICK, st.score);
  char b[12]; snprintf(b, sizeof b, "+%d", p); pops_add(&PO, b, x, y, cINK(), NULL, 3, 0);
}
static void hit_brick(int r, int c) {
  float x = bx(c) + BW / 2, y = by(r) + BH / 2; Col pk = cPINK();
  if (st.br[r][c] == B_ARMOR) { st.br[r][c] = B_INK; st.hitFx[r][c] = 1; sfx(SFX_BLIP); burst(&SP, x, y, 4, 80, 160, .3f, 10); return; }
  if (st.br[r][c] == B_GIFT) for (int i = 0; i < MAXDROP; i++) if (!st.d[i].on) { st.d[i] = (Drop){x, y, irand(PK_COUNT), true}; break; }
  st.br[r][c] = B_NONE; st.broken++; st.combo++;
  add_points(st.combo > 4 ? 2 : 1, x, y - 10); sfx_n(SFX_EAT, st.combo % 9); burst(&SP, x, y, 8, 120, 260, .4f, 12);
  if (st.combo == 8) { pops_add(&PO, "COMBO!", VW / 2, 300, rgb(C_YEL), &pk, 6, 0); sfx(SFX_MILE); }
  if (bricks_left() == 0 && MODE != 2) {
    st.level++; add_points(10 * st.level, VW / 2, 300); char b[24]; snprintf(b, sizeof b, "LEVEL %d", st.level + 1);
    pops_add(&PO, b, VW / 2, 240, rgb(C_YEL), &(Col){0, 0, 0}, 7, .3f); sfx(SFX_CLEAR); build_level(); reset_ball();
  }
}
static void grab(int k, float x) {
  Col c = pk_col(k), ink = cINK(), bg = cBG();
  switch (k) {
    case PK_PINK: st.x2 = 10 * pu_mul(); pops_add(&PO, "2X POINTS", x, 470, ink, &c, 4, 0); break;
    case PK_BLUE: st.slow = 8 * pu_mul(); pops_add(&PO, "SLOW-MO", x, 470, ink, &c, 4, 0);
      for (int i = 0; i < MAXB; i++) { st.b[i].vx *= .6f; st.b[i].vy *= .6f; } break;
    case PK_GREEN: st.shield = true; pops_add(&PO, "FLOOR SHIELD", x, 470, bg, &c, 4, 0); break;
    default: { pops_add(&PO, "MULTIBALL", x, 470, rgb(C_YEL), &c, 4, 0);
      Ball src = st.b[0]; for (int i = 0; i < MAXB; i++) if (st.b[i].on) { src = st.b[i]; break; }
      if (st.stuck) break;
      for (int n = 0, i = 0; i < MAXB && n < 2; i++) if (!st.b[i].on) { float a = atan2f(src.vy, src.vx) + (n ? .5f : -.5f), s = speed();
        st.b[i] = (Ball){src.x, src.y, cosf(a) * s, sinf(a) * s, true}; n++; } } break;
  }
  stat_add(STT_POWER, 1); sfx(SFX_GRAB);
}
/* one small move of one ball; true if it left through the floor */
static bool move_ball(Ball *b, float dt) {
  b->x += b->vx * dt; b->y += b->vy * dt;
  if (b->x < FX0 + BR) { b->x = FX0 + BR; b->vx = fabsf(b->vx); sfx(SFX_BOUNCE); }
  if (b->x > FX1 - BR) { b->x = FX1 - BR; b->vx = -fabsf(b->vx); sfx(SFX_BOUNCE); }
  if (b->y < FY0 + BR) { b->y = FY0 + BR; b->vy = fabsf(b->vy); sfx(SFX_BOUNCE); }
  /* the paddle: where it hits sets the angle */
  float w = padw();
  if (b->vy > 0 && b->y + BR >= PADY && b->y + BR <= PADY + PADH + 10 && b->x >= st.px - w / 2 - BR && b->x <= st.px + w / 2 + BR) {
    float off = clampf((b->x - st.px) / (w / 2), -1, 1), a = -(float)M_PI / 2 + off * 1.05f, s = speed();
    b->vx = cosf(a) * s + st.pvx * .15f; b->vy = -fabsf(sinf(a) * s); b->y = PADY - BR; st.combo = 0; sfx(SFX_FLAP);
  }
  /* bricks: push out along the shallower side */
  int c0 = (int)((b->x - BR - BX0) / (BW + BGAP)), c1 = (int)((b->x + BR - BX0) / (BW + BGAP));
  int r0 = (int)((b->y - BR - BY0) / (BH + BGAP)), r1 = (int)((b->y + BR - BY0) / (BH + BGAP));
  for (int r = r0; r <= r1; r++) for (int c = c0; c <= c1; c++) {
    if (r < 0 || c < 0 || r >= BROWS || c >= BCOLS || !st.br[r][c]) continue;
    float x0 = bx(c), y0 = by(r), nx = clampf(b->x, x0, x0 + BW), ny = clampf(b->y, y0, y0 + BH), dx = b->x - nx, dy = b->y - ny;
    if (dx * dx + dy * dy > BR * BR) continue;
    float ox = minf(fabsf(b->x - x0), fabsf(b->x - x0 - BW)), oy = minf(fabsf(b->y - y0), fabsf(b->y - y0 - BH));
    if (b->x > x0 && b->x < x0 + BW) b->vy = b->y < y0 + BH / 2 ? -fabsf(b->vy) : fabsf(b->vy);
    else if (b->y > y0 && b->y < y0 + BH) b->vx = b->x < x0 + BW / 2 ? -fabsf(b->vx) : fabsf(b->vx);
    else if (ox < oy) b->vx = -b->vx; else b->vy = -b->vy;
    hit_brick(r, c); return false;
  }
  if (b->y > PADY + 40) {
    if (st.shield) { st.shield = false; b->vy = -fabsf(b->vy); b->y = PADY + 30; sfx(SFX_FLAG); pops_add(&PO, "SHIELD SAVED IT", b->x, 480, cBG(), &(Col){0, .65f, .31f}, 4, 0); return false; }
    return b->y > VH + 20;
  }
  return false;
}
#ifdef PC_AUTOPILOT   /* test player for the PC harness only */
static Input bot(const Input *in) {
  Input o = *in; o.held = o.down = 0; float tx = st.px; float by0 = -1;
  for (int i = 0; i < MAXB; i++) if (st.b[i].on && st.b[i].y > by0 && (st.b[i].vy > 0 || st.stuck)) { by0 = st.b[i].y; tx = st.b[i].x + (st.b[i].vx > 0 ? 18 : -18); }
  if (tx > st.px + 12) o.held |= K_RIGHT; if (tx < st.px - 12) o.held |= K_LEFT;
  if (st.stuck && fmodf(st.t, 1) < .02f) o.down |= K_A;
  return o;
}
#endif
static void update(const Input *in, float dt) {
#ifdef PC_AUTOPILOT
  Input bi; if (getenv("PCBOT")) { bi = bot(in); in = &bi; }
#endif
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  for (int r = 0; r < BROWS; r++) for (int c = 0; c < BCOLS; c++) if (st.hitFx[r][c] > 0) st.hitFx[r][c] -= dt * 4;
  if (st.mode == M_OVER) { st.dead += dt; return; }
  /* the paddle: d-pad, or drag on the touch screen */
  float old = st.px, w = padw(), mv = ((in->held & K_RIGHT) ? 1.f : 0.f) - ((in->held & K_LEFT) ? 1.f : 0.f);
  st.px += mv * 980 * dt;
  if (in->touching) st.px += (in->tx / (float)BOT_W * VW - st.px) * minf(1, dt * 20);
  st.px = clampf(st.px, FX0 + w / 2, FX1 - w / 2); st.pvx = (st.px - old) / maxf(dt, 1e-4f);
  if (st.stuck) { st.b[0].x = st.px; st.b[0].y = PADY - BR - 2;
    if ((in->down & (K_A | K_B | K_UP | K_X)) || in->touchUp) launch(); }
  if (st.mode != M_PLAY) return;
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt; if (st.big > 0) st.big -= dt;
  /* falling power-ups */
  for (int i = 0; i < MAXDROP; i++) { Drop *d = &st.d[i]; if (!d->on) continue; d->y += 210 * dt;
    if (d->y > PADY - 14 && d->y < PADY + PADH + 14 && fabsf(d->x - st.px) < w / 2 + 18) { grab(d->kind, d->x); d->on = false; }
    else if (d->y > VH + 30) d->on = false; }
  /* balls, in small steps so they never skip through a brick */
  if (!st.stuck) {
    int live = 0;
    for (int i = 0; i < MAXB; i++) { Ball *b = &st.b[i]; if (!b->on) continue;
      float s = hypotf(b->vx, b->vy), want = speed(); if (s > 1) { b->vx *= want / s; b->vy *= want / s; }
      if (fabsf(b->vy) < want * .25f) { b->vy = (b->vy < 0 ? -1 : 1) * want * .25f; }   /* never too flat */
      int n = (int)ceilf(want * dt / 6); for (int k = 0; k < n && b->on; k++) if (move_ball(b, dt / n)) b->on = false;
      live += b->on; }
    if (!live) {
      st.lives--; st.combo = 0; sfx(SFX_DROP); st.shake = 8;
      if (st.lives <= 0) { end_run(NULL); return; }
      char b[24]; snprintf(b, sizeof b, "%d BALL%s LEFT", st.lives, st.lives > 1 ? "S" : ""); pops_add(&PO, b, VW / 2, 330, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0);
      reset_ball(); st.x2 = st.slow = 0 * pu_mul();
    }
  }
  /* ENDLESS: the wall creeps down a row and a new row appears on top */
  if (MODE == 2 && (st.creep -= dt) <= 0) {
    st.creep = maxf(5, CREEP - st.broken * .03f);
    for (int c = 0; c < BCOLS; c++) if (st.br[BROWS - 1][c]) { end_run("THE WALL GOT YOU."); return; }
    memmove(st.br[1], st.br[0], sizeof(st.br[0]) * (BROWS - 1)); fill_row(0); sfx(SFX_DROP); st.level = st.broken / 40;
  }
}

static void draw_top(void) {
  Col ink = cINK(), pk = cPINK(), bl = cBLUE(); bool lost = st.mode == M_OVER;
  backdrop(0, 0);
  pen_depth(Z_BACK, 0); Col w = tint(.3f);
  fill_rect(FX0 - 14, FY0 - 14, FX1 - FX0 + 28, 10, w); fill_rect(FX0 - 14, FY0 - 14, 10, VH, w); fill_rect(FX1 + 4, FY0 - 14, 10, VH, w);
  if (st.shield) { pen_depth(Z_MID, 0); fill_rrect(FX0, PADY + 34, FX1 - FX0, 8, 4, rgb(C_GREEN)); }
  for (int r = 0; r < BROWS; r++) for (int c = 0; c < BCOLS; c++) { int k = st.br[r][c]; if (!k) continue;
    float x = bx(c), y = by(r); bool out = rippled(lost, st.dead, st.px, PADY, x, y);
    pen_depth(Z_MID, 0); Col cc = k == B_ARMOR ? pk : k == B_GIFT ? bl : ink;
    if (st.hitFx[r][c] > 0) cc = cBG();
    if (out) stroke_rrect(x + 1, y + 1, BW - 2, BH - 2, 7, 3, cc); else fill_rrect(x, y, BW, BH, 7, cc);
    if (k == B_GIFT && !out) fill_circle(x + BW / 2, y + BH / 2, 5, on(cc)); }
  if (MODE == 2) { pen_depth(Z_BACK, 0); fill_rect(FX0, by(BROWS) - 4, FX1 - FX0, 3, pk); }
  for (int i = 0; i < MAXDROP; i++) if (st.d[i].on) { pen_depth(Z_PLAYER, 0); draw_pickup(st.d[i].kind, st.d[i].x, st.d[i].y, 30, pk_col(st.d[i].kind), true); }
  pen_depth(Z_PLAYER, 0); float w2 = padw();
  if (!lost) fill_rrect(st.px - w2 / 2, PADY, w2, PADH, 9, pk); else stroke_rrect(st.px - w2 / 2, PADY, w2, PADH, 9, 3, pk);
  for (int i = 0; i < MAXB; i++) if (st.b[i].on && !lost) { pen_depth(Z_PLAYER + .02f, 0); shape(&MESH_STAR, st.b[i].x, st.b[i].y, BR * 2.6f, st.t * 6, ink, false, 0); }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A TO LAUNCH", VW / 2, 420, 5, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48] = ""; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else if (MODE == 2) snprintf(b, sizeof b, "%d BRICKS", st.broken);
  else snprintf(b, sizeof b, "LEVEL %d  %d BALL%s", st.level + 1, st.lives, st.lives == 1 ? "" : "S");
  if (st.mode == M_PLAY) { int n = 0; if (st.x2 > 0) n += snprintf(h + n, sizeof h - n, "2X  "); if (st.slow > 0) n += snprintf(h + n, sizeof h - n, "SLOW-MO  "); if (st.shield) snprintf(h + n, sizeof h - n, "SHIELD"); }
  if (!*h) snprintf(h, sizeof h, "D-PAD OR DRAG: MOVE   A: LAUNCH");
  score_card("PHILLY BREAKER", st.score, BEST[G_BRICK], status, h);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_BRICK = {"PHILLY BREAKER", G_BRICK, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
