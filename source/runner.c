/* Philly Runner: your shape runs and jumps X's, ducks flying triangles. Day turns to night as you go.
   Modes: CLASSIC, HARD (starts fast, more X's), PURE (no power-ups). */
#include "game.h"

#define GROUND 500.f
#define RX 240.f
#define PS 60.f
#define JUMP 980.f
#define GRAV 2900.f
#define GRAV_HOLD 1650.f
#define MAXO 16
#define NIGHT_EVERY 500

enum { M_READY, M_PLAY, M_OVER };
typedef struct { float x, y; int kind, n; bool alive, passed; } Ob;    /* kind 0 = X's on the ground, 1 = a flying triangle, 2 = a power-up */
static struct {
  int mode; float t, dead, shake, y, vy, speed, dist, nextOb, ang; bool ground, duck; int jumps;
  Ob o[MAXO]; float x2, slow; bool shield; float inv; int score, bonus; bool night; int nextNight; const char *msg;
} st;
static Sparks SP; static Pops PO; static Wipe WIPE = {-1, false};
static Theme NIGHT_TH;

static void start(void) {
  memset(&st, 0, sizeof st); st.mode = M_READY; st.y = GROUND; st.ground = true; st.speed = MODE == 1 ? 640 : 440; st.nextOb = 500; st.nextNight = NIGHT_EVERY;
  sparks_clear(&SP); pops_clear(&PO); WIPE.t = -1;
}
static void add(int kind, float x, float y, int n) { for (int i = 0; i < MAXO; i++) if (!st.o[i].alive) { Ob *o = &st.o[i]; o->x = x; o->y = y; o->kind = kind; o->n = n; o->alive = true; o->passed = false; return; } }
static void spawn(void) {
  float x = VW + 80; float r = frand();
  if (st.dist > 1500 && r < .28f) add(1, x, 452, 1);
  else add(0, x, GROUND - 26, 1 + (frand() < (MODE == 1 ? .55f : .35f)) + (st.dist > 2500 && frand() < .3f));
  if (MODE != 2 && frand() < .14f) add(2, x + 260, 300 + frand() * 100, irand(PK_COUNT));
  float gap = 380 + frand() * 420; if (MODE == 1) gap *= .85f;
  st.nextOb = gap * (st.speed / 500);
}
static void finish(void) {
  static const char *M[] = {"TRIPPED.", "HIT AN X.", "FACE PLANT.", "WIPEOUT.", "GG.", "SO CLOSE.", "OUCH."};
  st.mode = M_OVER; st.dead = 0; st.msg = pick_line(M, 7, st.msg); sfx(SFX_CRASH); st.shake = SHAKE_MAX;
  burst(&SP, RX, st.y - PS / 2, 26, 180, 420, .7f, 16);
  best_submit(G_RUNNER, st.score); hist_push(G_RUNNER, st.score); settings_save();
}
static void grab(Ob *o) {
  Col ink = cINK(), bg = cBG(), c = pk_col(o->n);
  switch (o->n) {
    case PK_PINK: st.x2 = 8; pops_add(&PO, "2X POINTS", VW * .6f, 120, ink, &c, 5, 0); break;
    case PK_BLUE: st.slow = 5; pops_add(&PO, "SLOW-MO", VW * .6f, 120, ink, &c, 5, 0); break;
    case PK_GREEN: st.shield = true; pops_add(&PO, "SHIELD UP", VW * .6f, 120, bg, &c, 5, 0); break;
    default: st.bonus += 50; pops_add(&PO, "+50", VW * .6f, 120, rgb(C_YEL), &c, 6, 0); break;
  }
  stat_add(STT_POWER, 1); sfx(SFX_GRAB); o->alive = false; burst(&SP, o->x, o->y, 12, 120, 240, .5f, 14);
}
static void update(const Input *in, float dt) {
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (wipe_step(&WIPE, dt)) { st.night = !st.night; if (st.night) stat_max(STT_NIGHT, 1); }
  if (st.mode == M_OVER) { st.dead += dt; return; }
  bool jump = (in->down & (K_A | K_B | K_X | K_UP)) || (in->touchDown && in->ty < 212), hold = (in->held & (K_A | K_B | K_X | K_UP)) || in->touching;
  st.duck = (in->held & K_DOWN) != 0;
  if (st.mode == M_READY) { st.ang += dt * 3; if (jump) { st.mode = M_PLAY; PLAYED[G_RUNNER]++; } else return; }
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt; if (st.inv > 0) st.inv -= dt;
  if (jump && st.ground) { st.vy = -JUMP; st.ground = false; st.jumps++; stat_add(STT_JUMPS, 1); sfx(SFX_JUMP); }
  float g = (!st.ground && st.vy < 0 && hold && !st.duck) ? GRAV_HOLD : st.duck ? GRAV * 2.2f : GRAV;
  st.vy += g * dt; st.y += st.vy * dt;
  if (st.y >= GROUND) { if (!st.ground && st.vy > 900) burst(&SP, RX, GROUND, 4, 60, 140, .25f, 10); st.y = GROUND; st.vy = 0; st.ground = true; }
  st.speed = minf(1150, st.speed + dt * (MODE == 1 ? 11 : 8));
  float v = st.speed * (st.slow > 0 ? .6f : 1);
  st.dist += v * dt / 10 * (st.x2 > 0 ? 2 : 1); 
  st.score = (int)st.dist + st.bonus;
  st.ang += dt * v / 60;
  if (st.score >= st.nextNight) { st.nextNight += NIGHT_EVERY; wipe_start(&WIPE); sfx(SFX_SWEEP); }
  st.nextOb -= v * dt; if (st.nextOb <= 0) spawn();
  float h = st.duck && st.ground ? PS * .5f : PS, top = st.y - h, bot = st.y;
  for (int i = 0; i < MAXO; i++) { Ob *o = &st.o[i]; if (!o->alive) continue; o->x -= v * dt * (o->kind == 1 ? 1.25f : 1);
    if (o->x < -120) { o->alive = false; continue; }
    if (o->kind == 2) { if (fabsf(o->x - RX) < 50 && fabsf(o->y - (top + bot) / 2) < 60) grab(o); continue; }
    float w = o->kind == 0 ? o->n * 48 - 8 : 52, oh = o->kind == 0 ? 52 : 36, ox0 = o->x - (o->kind == 0 ? 24 : 26), oy0 = o->y - oh / 2;
    bool hitx = RX + PS * .32f > ox0 && RX - PS * .32f < ox0 + w, hity = bot - 4 > oy0 && top + 6 < oy0 + oh;
    if (hitx && hity && st.inv <= 0) {
      if (st.shield) { st.shield = false; st.inv = 1; sfx(SFX_FLAG); o->alive = false; burst(&SP, o->x, o->y, 10, 120, 240, .4f, 14); }
      else { finish(); return; } }
    if (!o->passed && o->x < RX - 40) { o->passed = true; if (o->kind == 0 && o->n >= 3) pops_add(&PO, "TRIPLE!", RX + 200, 200, cINK(), NULL, 4, 0); }
  }
  { static int lastHundred = 0; if (st.score / 100 > lastHundred) sfx(SFX_POINT); lastHundred = st.score / 100; }
  best_submit(G_RUNNER, st.score);
  LIVE[G_RUNNER] = st.score;
}
static void draw_top(void) {
  const Theme *day = TH;
  if (st.night) { NIGHT_TH = *TH; NIGHT_TH.bg = TH->ink; NIGHT_TH.ink = TH->bg; TH = &NIGHT_TH; }
  Col ink = cINK(), bg = cBG(); char b[16];
  pen_depth(Z_FAR - .3f, 0); fill_rect(-400, -400, VW + 800, VH + 800, bg);
  backdrop(st.dist * 10 * .3f, 0);
  if (st.night) { pen_depth(Z_FAR + .1f, 0); for (int i = 0; i < 18; i++) { float x = fmodf(i * 211.f - st.dist * 2, VW + 100); if (x < -50) x += VW + 100; shape(&MESH_STAR, x, 60 + (i * 97) % 300, 14 + (i % 3) * 6, i, tint(.5f), false, 0); } }
  /* the ground: a row of rounded pixels scrolling by */
  float off = fmodf(st.dist * 10, 40);
  pen_depth(Z_BACK, 0); for (int i = -1; i < 27; i++) fill_rrect(i * 40 - off + 3, GROUND + 3, 34, 34, 8, ink);
  for (int i = -1; i < 27; i++) if (i % 3 == 0) fill_rrect(i * 40 - fmodf(st.dist * 10 * .6f, 120) + 8, GROUND + 60, 22, 22, 6, tint(.3f));
  for (int i = 0; i < MAXO; i++) { const Ob *o = &st.o[i]; if (!o->alive) continue;
    if (o->kind == 0) { pen_depth(Z_MID, 0); for (int k = 0; k < o->n; k++) shape(&MESH_X, o->x + k * 48, o->y, 54, 0, ink, false, 0); }
    else if (o->kind == 1) { pen_depth(Z_MID, 0); shape(&MESH_TRI, o->x, o->y, 48, (float)M_PI, cPINK(), false, 0); }
    else { pen_depth(Z_MID, 0); draw_pickup(o->n, o->x, o->y + sinf(st.t * 5 + i) * 8, 40, pk_col(o->n), true); } }
  if (!(st.inv > 0 && fmodf(st.t * 10, 2) < 1)) {
    bool d = st.duck && st.ground && st.mode == M_PLAY; float h = d ? PS * .5f : PS;
    pen_depth(Z_PLAYER, 0); pen_save(); pen_translate(RX, st.y - h / 2); pen_scale(d ? 1.25f : 1, d ? .55f : 1);
    player_shape(SET[S_SHAPE], 0, 0, PS * 1.15f, SET[S_SHAPE] == 2 ? (st.ground ? 0 : st.vy < 0 ? -.25f : .5f) : (st.mode == M_OVER ? 0 : st.ang), st.shield ? rgb(C_GREEN) : (st.mode == M_OVER ? ink : cPINK()));
    pen_restore();
  }
  pen_depth(Z_MID, 0); snprintf(b, sizeof b, "%05d", st.score); text_c(b, VW - 140, 50, 5, ink, NULL);
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A TO RUN", VW / 2, 200, 5, bg, &ink); }
  TH = day;
  wipe_draw(&WIPE, 40, 6, 7, 0, 0);
}
static void draw_bottom(void) {
  char b[40]; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else snprintf(b, sizeof b, "SPEED %d%s", (int)(st.speed / 110), st.night ? "   NIGHT" : "");
  score_card("PHILLY RUNNER", st.score, BEST[G_RUNNER], status, "A OR TAP: JUMP (HOLD = HIGHER)   DOWN: DUCK");
  float x = 290;
  if (st.shield) { draw_pickup(PK_GREEN, x, 153, 22, rgb(C_GREEN), true); x -= 30; }
  if (st.slow > 0) { draw_pickup(PK_BLUE, x, 153, 22, rgb(C_BLUE), true); x -= 30; }
  if (st.x2 > 0) draw_pickup(PK_PINK, x, 153, 22, rgb(C_PINK), true);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_RUNNER = {"PHILLY RUNNER", G_RUNNER, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
