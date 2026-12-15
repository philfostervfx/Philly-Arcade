/* Philly Asteroids: your ship is the play triangle, and it only moves the way it points. Big stars split into smaller ones.
   Modes: CLASSIC (3 ships), ONE LIFE (1 ship, double points), TIME ATTACK (2 minutes, ships come back). */
#include "game.h"

#define MAXR 48
#define MAXB 12
#define SHIP 26.f
#define TURN 4.6f
#define THRUST 520.f
#define MAXV 520.f
#define BSPEED 860.f
#define ATTACK_TIME 120.f

enum { M_READY, M_PLAY, M_DEAD, M_OVER };
typedef struct { float x, y, vx, vy, ang, spin; int size, hp; bool boss, alive; } Rock;
typedef struct { float x, y, vx, vy, life; } Bullet;
static struct {
  int mode; float t, dead, shake, respawn, inv, fireT, waveT, left;
  float x, y, vx, vy, a; bool thrusting;
  Rock r[MAXR]; Bullet b[MAXB]; int lives, wave, score; bool hitThisWave;
  float x2, slow; bool shield; bool hasPu; int puKind; float pux, puy, puT; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const float RAD[4] = {0, 24, 44, 72};
static const int PTS[4] = {0, 100, 50, 20};

static void add_rock(float x, float y, int size, bool boss) {
  if (size < 1) return;
  for (int i = 0; i < MAXR; i++) if (!st.r[i].alive) { Rock *k = &st.r[i];
    float a = frand() * 6.283f, sp = (50 + frand() * 70) * (1 + (3 - size) * .35f) * (1 + st.wave * .04f);
    k->x = x; k->y = y; k->vx = cosf(a) * sp; k->vy = sinf(a) * sp; k->ang = frand() * 6; k->spin = (frand() - .5f) * 2;
    k->size = size; k->boss = boss; k->hp = boss ? 8 : 1; k->alive = true; return; }
}
static void new_wave(void) {
  st.wave++; st.hitThisWave = false; stat_max(STT_AST_WAVE, st.wave);
  int n = 2 + st.wave; if (n > 9) n = 9;
  for (int i = 0; i < n; i++) { float x, y; do { x = frand() * VW; y = frand() * VH; } while (hypotf(x - st.x, y - st.y) < 260); add_rock(x, y, 3, false); }
  if (st.wave % 3 == 0) add_rock(st.x < VW / 2 ? VW - 120 : 120, 120, 3, true);
  if (st.wave > 1) { char b[16]; snprintf(b, sizeof b, "WAVE %d", st.wave); pops_add(&PO, b, VW / 2, VH / 2 - 120, rgb(C_YEL), &(Col){0, 0, 0}, 7, 0); sfx(SFX_MILE); }
}
static void start(void) {
  memset(&st, 0, sizeof st); st.shield = shield_start(); st.mode = M_READY; st.x = VW / 2; st.y = VH / 2; st.a = -(float)M_PI / 2;
  st.lives = MODE == 0 ? 3 : 1; st.left = ATTACK_TIME; sparks_clear(&SP); pops_clear(&PO); new_wave();
}
static void finish(const char *msg) {
  st.mode = M_OVER; st.dead = 0; st.msg = msg; best_submit(G_ASTRO, st.score); hist_push(G_ASTRO, st.score); settings_save();
}
static void ship_hit(void) {
  if (st.inv > 0) return;
  if (st.shield) { st.shield = false; st.inv = 1.2f; sfx(SFX_FLAG); burst(&SP, st.x, st.y, 10, 120, 240, .4f, 14); return; }
  sfx_n(SFX_BOOM, 2); st.shake = SHAKE_MAX; burst(&SP, st.x, st.y, 28, 180, 440, .8f, 18); st.hitThisWave = true;
  if (MODE != 2) st.lives--;
  if (MODE != 2 && st.lives <= 0) { finish(MODE == 1 ? "ONE AND DONE." : "OUT OF SHIPS."); return; }
  st.mode = M_DEAD; st.respawn = 1.4f;
}
static void break_rock(Rock *k, bool byBullet) {
  int pts = PTS[k->size] * (k->boss ? 10 : 1) * (MODE == 1 ? 2 : 1) * (st.x2 > 0 ? 2 : 1);
  if (byBullet) { st.score += pts; stat_add(STT_ROCKS, 1); }
  sfx_n(SFX_BOOM, 3 - k->size); burst(&SP, k->x, k->y, k->boss ? 26 : 6 + k->size * 3, 100, 300, .5f, 12 + k->size * 2); st.shake = maxf(st.shake, k->size * 2.f);
  if (k->boss) pops_add(&PO, "BOSS DOWN!", k->x, k->y - 80, rgb(C_YEL), &(Col){1, 0, .6f}, 6, 0);
  if (k->size == 3 && !st.hasPu && frand() < .22f) { st.hasPu = true; st.puKind = irand(PK_COUNT); st.pux = k->x; st.puy = k->y; st.puT = 8; }
  /* copy first: the first piece can reuse this rock's slot */
  float x = k->x, y = k->y; int size = k->size, pieces = k->boss ? 4 : 2;
  k->alive = false;
  if (size > 1) for (int i = 0; i < pieces; i++) add_rock(x, y, size - 1, false);
  best_submit(G_ASTRO, st.score);
}
static void grab_pu(void) {
  Col ink = cINK(), bg = cBG(), c = pk_col(st.puKind);
  switch (st.puKind) {
    case PK_PINK: st.x2 = 10 * pu_mul(); pops_add(&PO, "2X POINTS", st.pux, st.puy - 60, ink, &c, 5, 0); break;
    case PK_BLUE: st.slow = 6 * pu_mul(); pops_add(&PO, "SLOW-MO", st.pux, st.puy - 60, ink, &c, 5, 0); break;
    case PK_GREEN: st.shield = true; pops_add(&PO, "SHIELD UP", st.pux, st.puy - 60, bg, &c, 5, 0); break;
    default: st.score += 500; pops_add(&PO, "+500", st.pux, st.puy - 60, rgb(C_YEL), &c, 6, 0); break;
  }
  stat_add(STT_POWER, 1); sfx(SFX_GRAB); st.hasPu = false;
}
static void wrap(float *x, float *y, float m) { if (*x < -m) *x += VW + 2 * m; if (*x > VW + m) *x -= VW + 2 * m; if (*y < -m) *y += VH + 2 * m; if (*y > VH + m) *y -= VH + 2 * m; }
static void update(const Input *in, float dt) {
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 0); pops_step(&PO, dt, 0);
  float rk = st.slow > 0 ? .45f : 1;
  /* rocks drift even before you start and after the end */
  for (int i = 0; i < MAXR; i++) if (st.r[i].alive) { Rock *k = &st.r[i]; k->x += k->vx * dt * rk; k->y += k->vy * dt * rk; k->ang += k->spin * dt; wrap(&k->x, &k->y, RAD[k->size]); }
  if (st.mode == M_OVER) { st.dead += dt; return; }
  bool fire = in->down & (K_B | K_Y | K_X), thrust = (in->held & (K_A | K_UP)) != 0;
  if (in->touching && in->ty < 212) { fire = fire || in->touchDown; }
  if (st.mode == M_READY) { if ((in->down & (K_A | K_B | K_Y | K_X | K_UP | K_LEFT | K_RIGHT)) || in->touchDown) { st.mode = M_PLAY; PLAYED[G_ASTRO]++; } else return; }
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt; if (st.inv > 0) st.inv -= dt;
  if (MODE == 2) { st.left -= dt; if (st.left <= 0) { st.left = 0; sfx(SFX_CLEAR); finish("TIME!"); return; } }
  if (st.mode == M_DEAD) { st.respawn -= dt; if (st.respawn <= 0) { st.mode = M_PLAY; st.x = VW / 2; st.y = VH / 2; st.vx = st.vy = 0; st.inv = 2; } }
  else {
    float turn = ((in->held & K_RIGHT) ? 1.f : 0.f) - ((in->held & K_LEFT) ? 1.f : 0.f);
    st.a += turn * TURN * dt;
    st.thrusting = thrust;
    if (thrust) { st.vx += cosf(st.a) * THRUST * dt; st.vy += sinf(st.a) * THRUST * dt;
      if (frand() < dt * 30) sparks_add(&SP, st.x - cosf(st.a) * SHIP, st.y - sinf(st.a) * SHIP, -cosf(st.a) * 200 + (frand() - .5f) * 80, -sinf(st.a) * 200 + (frand() - .5f) * 80, 10, .35f); }
    float v = hypotf(st.vx, st.vy); if (v > MAXV) { st.vx *= MAXV / v; st.vy *= MAXV / v; }
    float drag = expf(-dt * .7f); st.vx *= drag; st.vy *= drag;
    st.x += st.vx * dt; st.y += st.vy * dt; wrap(&st.x, &st.y, SHIP);
    st.fireT -= dt;
    if (fire && st.fireT <= 0) { for (int i = 0; i < MAXB; i++) if (st.b[i].life <= 0) { Bullet *b = &st.b[i];
        b->x = st.x + cosf(st.a) * SHIP; b->y = st.y + sinf(st.a) * SHIP; b->vx = cosf(st.a) * BSPEED + st.vx * .5f; b->vy = sinf(st.a) * BSPEED + st.vy * .5f; b->life = .85f; break; }
      st.fireT = .12f; sfx(SFX_SHOOT); }
    for (int i = 0; i < MAXR; i++) if (st.r[i].alive && hypotf(st.r[i].x - st.x, st.r[i].y - st.y) < RAD[st.r[i].size] * (st.r[i].boss ? 1.4f : 1) * .8f + SHIP * .6f) { ship_hit(); break; }
    if (st.hasPu && hypotf(st.pux - st.x, st.puy - st.y) < 50) grab_pu();
  }
  if (st.hasPu && (st.puT -= dt) <= 0) st.hasPu = false;
  for (int i = 0; i < MAXB; i++) { Bullet *b = &st.b[i]; if (b->life <= 0) continue; b->life -= dt; b->x += b->vx * dt; b->y += b->vy * dt; wrap(&b->x, &b->y, 0);
    for (int j = 0; j < MAXR; j++) { Rock *k = &st.r[j]; if (!k->alive) continue; float rr = RAD[k->size] * (k->boss ? 1.4f : 1) * .85f;
      if (hypotf(k->x - b->x, k->y - b->y) < rr) { b->life = 0; if (--k->hp <= 0) break_rock(k, true); else { sfx(SFX_CLICK); burst(&SP, b->x, b->y, 4, 80, 160, .3f, 10); } break; } } }
  int left = 0; for (int i = 0; i < MAXR; i++) left += st.r[i].alive;
  if (!left) { st.waveT += dt; if (st.waveT > 1.2f) { if (!st.hitThisWave) stat_max(STT_CLEAN_WAVE, 1); st.waveT = 0; new_wave(); } }
  LIVE[G_ASTRO] = st.score;
}
static void draw_top(void) {
  Col ink = cINK(), pink = cPINK();
  backdrop(0, 0);
  for (int i = 0; i < MAXR; i++) if (st.r[i].alive) { const Rock *k = &st.r[i]; pen_depth(Z_BACK + k->size * .02f, 0);
    shape(&MESH_STAR, k->x, k->y, RAD[k->size] * 2 * (k->boss ? 1.4f : 1), k->ang, k->boss ? pink : ink, false, 0); }
  if (st.hasPu && (st.puT > 2 || fmodf(st.t * 8, 2) < 1.4f)) { pen_depth(Z_MID, 0); draw_pickup(st.puKind, st.pux, st.puy, 40, pk_col(st.puKind), true); }
  pen_depth(Z_MID, 0); for (int i = 0; i < MAXB; i++) if (st.b[i].life > 0) fill_rrect(st.b[i].x - 5, st.b[i].y - 5, 10, 10, 3, ink);
  if ((st.mode == M_PLAY || st.mode == M_READY) && !(st.inv > 0 && fmodf(st.t * 10, 2) < 1)) {
    pen_depth(Z_PLAYER, 0); shape(&MESH_TRI, st.x, st.y, SHIP * 2, st.a, st.shield ? rgb(C_GREEN) : ink, false, 0);
  }
  sparks_draw(&SP); pops_draw(&PO);
  /* ships left */
  if (MODE != 2) { pen_depth(Z_MID, 0); for (int i = 0; i < st.lives; i++) shape(&MESH_TRI, 30 + i * 36, 30, 26, -(float)M_PI / 2, ink, false, 0); }
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A TO LAUNCH", VW / 2, VH - 70, 5, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[48]; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else if (MODE == 2) snprintf(b, sizeof b, "WAVE %d   %d:%02d", st.wave, (int)st.left / 60, (int)ceilf(st.left) % 60);
  else snprintf(b, sizeof b, "WAVE %d", st.wave);
  snprintf(h, sizeof h, "LEFT/RIGHT: TURN   A: THRUST   B: FIRE");
  score_card("PHILLY ASTEROIDS", st.score, BEST[G_ASTRO], status, h);
  float x = 290;
  if (st.shield) { draw_pickup(PK_GREEN, x, 153, 22, rgb(C_GREEN), true); x -= 30; }
  if (st.slow > 0) { draw_pickup(PK_BLUE, x, 153, 22, rgb(C_BLUE), true); x -= 30; }
  if (st.x2 > 0) draw_pickup(PK_PINK, x, 153, 22, rgb(C_PINK), true);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || st.mode == M_DEAD; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_ASTRO = {"PHILLY ASTEROIDS", G_ASTRO, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
