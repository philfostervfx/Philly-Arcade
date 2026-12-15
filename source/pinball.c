/* Philly Pinball: a small table with two flippers, three bumpers, two slingshots and a bank of drop targets.
   Knock down all three targets for a bonus; do it twice and a second ball joins in. A drained ball in the first
   few seconds after a launch is saved. Pull back the plunger (hold B or DOWN, let go) to launch.
   Modes: CLASSIC (3 balls), ONE BALL, FRENZY (starts with two balls, bumpers score double). */
#include "game.h"

#define BR 11.f
#define GRAV 1050.f
#define VMAX 1700.f
#define SUB 10
#define FL_LEN 78.f
#define FL_R 9.f
#define FL_REST .45f
#define FL_UP -.5f
#define FL_SPEED 20.f
#define LANE_X 670.f
#define MAXBALL 3
#define SAVE_T 6.f

enum { M_READY, M_PLAY, M_OVER };
typedef struct { float x0, y0, x1, y1; int kind; } Seg;   /* kind 0 wall, 1 slingshot face */
typedef struct { float x, y, vx, vy; bool on, inLane; } Ball;
static const Seg WALLS[] = {
  {300, 445, 300, 110, 0}, {300, 110, 318, 58, 0}, {318, 58, 360, 26, 0}, {360, 26, 430, 10, 0}, {430, 10, 560, 10, 0},
  {560, 10, 640, 24, 0}, {640, 24, 688, 56, 0}, {688, 56, 705, 100, 0}, {705, 100, 705, 600, 0},
  {LANE_X, 600, LANE_X, 150, 0},
  {300, 445, 390, 525, 0}, {LANE_X, 445, 580, 525, 0},
  {340, 370, 340, 440, 0}, {340, 440, 382, 462, 0}, {340, 370, 382, 462, 1},
  {630, 370, 630, 440, 0}, {630, 440, 588, 462, 0}, {630, 370, 588, 462, 1},
};
#define NWALL (int)(sizeof WALLS / sizeof WALLS[0])
static const float BUMP[3][3] = {{420, 170, 26}, {540, 170, 26}, {480, 255, 26}};
static const float TGT_X[3] = {430, 482, 534};
#define TGT_Y 84.f
static struct {
  int mode; float t, dead, shake; Ball b[MAXBALL]; int balls, score, banks; float fl[2], flPrev[2], pull, saveT, bumpFx[3], slingFx[2], resetT;
  bool tgt[3]; bool pulling; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const float PIV[2][2] = {{390, 525}, {580, 525}};

static void flip_pos(int side, float a, float s, float *x, float *y) { float d = side ? -1 : 1; *x = PIV[side][0] + d * cosf(a) * s; *y = PIV[side][1] + sinf(a) * s; }
static void add(int n, float x, float y) {
  st.score += n; LIVE[G_PINBALL] = st.score; best_submit(G_PINBALL, st.score);
  char b[12]; snprintf(b, sizeof b, "+%d", n); pops_add(&PO, b, x, y - 24, cINK(), &(Col){1, 1, 1}, 3, 0);
}
static void to_lane(Ball *b) { *b = (Ball){687, 570, 0, 0, true, true}; }
static int live_balls(void) { int n = 0; for (int i = 0; i < MAXBALL; i++) n += st.b[i].on; return n; }
static void start(void) {
  memset(&st, 0, sizeof st); st.mode = M_READY; st.balls = (MODE == 1 ? 1 : 3) + my_perk(2); st.fl[0] = st.fl[1] = st.flPrev[0] = st.flPrev[1] = FL_REST;
  to_lane(&st.b[0]); sparks_clear(&SP); pops_clear(&PO);
}
static void end_run(void) {
  st.mode = M_OVER; st.dead = 0; st.shake = SHAKE_MAX; st.msg = st.score > 1000 ? "WHAT A RUN." : "DRAINED."; sfx(SFX_CRASH);
  best_submit(G_PINBALL, st.score); hist_push(G_PINBALL, st.score); settings_save();
}
/* push a ball out of a capsule (segment with radius) and bounce; vsx/vsy is the surface's own velocity */
static bool collide(Ball *b, float x0, float y0, float x1, float y1, float rad, float e, float vsx, float vsy) {
  float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, t = l2 > 0 ? clampf(((b->x - x0) * dx + (b->y - y0) * dy) / l2, 0, 1) : 0;
  float cx = x0 + dx * t, cy = y0 + dy * t, nx = b->x - cx, ny = b->y - cy, d = sqrtf(nx * nx + ny * ny);
  if (d >= BR + rad || d < 1e-4f) return false;
  nx /= d; ny /= d; b->x = cx + nx * (BR + rad); b->y = cy + ny * (BR + rad);
  float rvx = b->vx - vsx, rvy = b->vy - vsy, vn = rvx * nx + rvy * ny;
  if (vn < 0) { b->vx -= (1 + e) * vn * nx; b->vy -= (1 + e) * vn * ny; }
  return true;
}
static void step_ball(Ball *b, float dt) {
  b->vy += GRAV * dt; b->x += b->vx * dt; b->y += b->vy * dt;
  float s = hypotf(b->vx, b->vy); if (s > VMAX) { b->vx *= VMAX / s; b->vy *= VMAX / s; }
  b->inLane = b->x > LANE_X && b->y > 150;
  for (int i = 0; i < NWALL; i++) { const Seg *w = &WALLS[i];
    if (collide(b, w->x0, w->y0, w->x1, w->y1, 2, w->kind ? .2f : .45f, 0, 0) && w->kind == 1) {
      float nx = w->y1 - w->y0, ny = -(w->x1 - w->x0), l = hypotf(nx, ny); nx /= l; ny /= l; if (w->x0 > 500) { nx = -nx; ny = -ny; }
      if ((b->x - w->x0) * nx + (b->y - w->y0) * ny > 0) { b->vx += nx * 520; b->vy += ny * 520; add(5, b->x, b->y); sfx(SFX_BOUNCE); st.slingFx[w->x0 > 500] = .15f; } } }
  /* the one-way gate at the top of the launch lane: balls go out, never back in */
  if (b->x > LANE_X - BR && b->y < 170 && b->vy > 0 && !b->inLane) collide(b, LANE_X, 152, 705, 118, 2, .3f, 0, 0);
  /* the plunger floor */
  if (b->x > LANE_X && b->y > 582 - BR) { b->y = 582 - BR; if (b->vy > 0) b->vy = 0; b->vx = 0; }
  for (int k = 0; k < 3; k++) { float dx = b->x - BUMP[k][0], dy = b->y - BUMP[k][1], d = hypotf(dx, dy);
    if (d < BUMP[k][2] + BR && d > 1e-3f) { dx /= d; dy /= d; b->x = BUMP[k][0] + dx * (BUMP[k][2] + BR); b->y = BUMP[k][1] + dy * (BUMP[k][2] + BR);
      float sp = maxf(680, hypotf(b->vx, b->vy) * .9f); b->vx = dx * sp; b->vy = dy * sp; st.bumpFx[k] = .2f; add(MODE == 2 ? 20 : 10, BUMP[k][0], BUMP[k][1]); sfx(SFX_BLIP); } }
  for (int k = 0; k < 3; k++) if (st.tgt[k] == false && collide(b, TGT_X[k] - 17, TGT_Y, TGT_X[k] + 17, TGT_Y, 5, .5f, 0, 0)) {
    st.tgt[k] = true; add(25, TGT_X[k], TGT_Y); sfx(SFX_POINT);
    if (st.tgt[0] && st.tgt[1] && st.tgt[2]) { st.banks++; add(100 * st.banks, VW / 2, 140); st.resetT = 1; sfx(SFX_MILE);
      if (st.banks % 2 == 0) { for (int i = 0; i < MAXBALL; i++) if (!st.b[i].on) { to_lane(&st.b[i]); st.b[i].vy = -1500; st.saveT = SAVE_T; pops_add(&PO, "MULTIBALL!", VW / 2, 300, rgb(C_YEL), &(Col){0, 0, 0}, 7, 0); break; } }
      else pops_add(&PO, "BANK CLEAR", VW / 2, 300, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0); } }
  for (int side = 0; side < 2; side++) {
    float tx, ty, px, py; flip_pos(side, st.fl[side], FL_LEN, &tx, &ty);
    /* the flipper's speed where the ball touches it */
    float dx = tx - PIV[side][0], dy = ty - PIV[side][1], l2 = dx * dx + dy * dy, t = clampf(((b->x - PIV[side][0]) * dx + (b->y - PIV[side][1]) * dy) / l2, 0, 1);
    flip_pos(side, st.flPrev[side], FL_LEN * t, &px, &py); float cx = PIV[side][0] + dx * t, cy = PIV[side][1] + dy * t;
    float vsx = (cx - px) / dt, vsy = (cy - py) / dt;
    collide(b, PIV[side][0], PIV[side][1], tx, ty, FL_R, .35f, vsx, vsy);
  }
}
#ifdef PC_AUTOPILOT   /* test player for the PC harness only: flip when a ball comes down onto a flipper */
static Input bot(const Input *in) {
  Input o = *in; o.held = 0; static int pullF;
  bool lane = false; for (int i = 0; i < MAXBALL; i++) lane |= st.b[i].on && st.b[i].inLane && st.b[i].vy == 0;
  if (lane) { if (++pullF < 50) o.held |= K_B; else pullF = 0; return o; }
  static int hold[2];
  for (int i = 0; i < MAXBALL; i++) { Ball *b = &st.b[i]; if (!b->on || b->y < 470 || b->y > 570) continue;
    if (b->x > 392 && b->x < 475 && hold[0] <= -20) hold[0] = 10; if (b->x > 495 && b->x < 578 && hold[1] <= -20) hold[1] = 10; }
  for (int k = 0; k < 2; k++) { if (hold[k] > 0) o.held |= k ? K_R : K_L; hold[k]--; }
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
  for (int k = 0; k < 3; k++) st.bumpFx[k] = maxf(0, st.bumpFx[k] - dt);
  st.slingFx[0] = maxf(0, st.slingFx[0] - dt); st.slingFx[1] = maxf(0, st.slingFx[1] - dt);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  bool anyLane = false; for (int i = 0; i < MAXBALL; i++) anyLane |= st.b[i].on && st.b[i].inLane && st.b[i].vy == 0;
  bool tl = in->touching && in->tx < BOT_W / 2 && !anyLane, tr = in->touching && in->tx >= BOT_W / 2 && !anyLane;
  bool L = (in->held & (K_L | K_LEFT | K_Y)) || tl, R = (in->held & (K_R | K_RIGHT | K_A)) || tr;
  if ((L || R) && !anyLane && st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_PINBALL]++; }
  if ((L && st.fl[0] == FL_REST) || (R && st.fl[1] == FL_REST)) sfx(SFX_FLIP_UP);
  /* plunger */
  bool pull = anyLane && ((in->held & (K_B | K_DOWN | K_X)) || in->touching);
  if (pull) { st.pulling = true; st.pull = minf(1, st.pull + dt * 1.1f); }
  else if (st.pulling) { st.pulling = false;
    for (int i = 0; i < MAXBALL; i++) if (st.b[i].on && st.b[i].inLane && st.b[i].vy == 0) { st.b[i].vy = -(950 + 750 * st.pull); }
    if (st.mode == M_READY) { st.mode = M_PLAY; PLAYED[G_PINBALL]++; }
    if (MODE == 2 && live_balls() < 2) for (int i = 0; i < MAXBALL; i++) if (!st.b[i].on) { to_lane(&st.b[i]); st.b[i].vy = -1300; break; }
    st.saveT = my_perk(1) ? 12.f : SAVE_T; st.pull = 0; sfx(SFX_SHOOT); }
  if (st.mode != M_PLAY) return;
#ifdef PC_AUTOPILOT
  if (getenv("PCTRACE") && fmodf(st.t, .1f) < dt) fprintf(stderr, "t %.1f ball %.0f %.0f v %.0f %.0f lane %d score %d\n", st.t, st.b[0].x, st.b[0].y, st.b[0].vx, st.b[0].vy, st.b[0].inLane, st.score);
#endif
  if (st.saveT > 0) st.saveT -= dt;
  if (st.resetT > 0 && (st.resetT -= dt) <= 0) st.tgt[0] = st.tgt[1] = st.tgt[2] = false;
  float h = dt / SUB;
  for (int s = 0; s < SUB; s++) {
    for (int k = 0; k < 2; k++) { bool up = k ? R : L; st.flPrev[k] = st.fl[k];
      st.fl[k] = up ? maxf(FL_UP, st.fl[k] - FL_SPEED * h) : minf(FL_REST, st.fl[k] + FL_SPEED * .6f * h); }
    for (int i = 0; i < MAXBALL; i++) if (st.b[i].on) step_ball(&st.b[i], h);
  }
  for (int i = 0; i < MAXBALL; i++) { Ball *b = &st.b[i]; if (!b->on || b->y < VH + 30) continue;
    b->on = false;
    if (st.saveT > 0) { to_lane(b); pops_add(&PO, "BALL SAVED", VW / 2, 330, cBG(), &(Col){0, .65f, .31f}, 5, 0); sfx(SFX_FLAG); continue; }
    if (live_balls() == 0) { st.balls--; sfx(SFX_DROP); st.shake = 8;
      if (st.balls <= 0) { end_run(); return; }
      to_lane(b); char m[24]; snprintf(m, sizeof m, "%d BALL%s LEFT", st.balls, st.balls > 1 ? "S" : ""); pops_add(&PO, m, VW / 2, 330, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0); } }
}
static void seg(float x0, float y0, float x1, float y1, float w, Col c) {
  float dx = x1 - x0, dy = y1 - y0, l = hypotf(dx, dy); if (l < 1e-3f) return; float nx = -dy / l * w / 2, ny = dx / l * w / 2;
  float p[8] = {x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny}; fill_poly(p, 4, c); fill_circle(x0, y0, w / 2, c); fill_circle(x1, y1, w / 2, c);
}
static void draw_top(void) {
  Col ink = cINK(), pk = cPINK(), bl = cBLUE(), bg = cBG(); bool lost = st.mode == M_OVER; char b[32];
  backdrop(0, 0);
  pen_depth(Z_BACK - .02f, 0); fill_rrect(292, 2, 420, 610, 40, tint(.08f));
  pen_depth(Z_BACK, 0); for (int i = 0; i < NWALL; i++) seg(WALLS[i].x0, WALLS[i].y0, WALLS[i].x1, WALLS[i].y1, WALLS[i].kind ? 8 : 6, WALLS[i].kind ? (st.slingFx[WALLS[i].x0 > 500] > 0 ? pk : bl) : ink);
  for (int k = 0; k < 3; k++) { pen_depth(Z_MID, 0); float r = BUMP[k][2] + st.bumpFx[k] * 20;
    fill_circle(BUMP[k][0], BUMP[k][1], r, ink); fill_circle(BUMP[k][0], BUMP[k][1], r - 6, st.bumpFx[k] > 0 ? rgb(C_YEL) : pk);
    pen_depth(Z_MID + .02f, 0); shape(&MESH_STAR, BUMP[k][0], BUMP[k][1], r, st.t, ink, false, 0); }
  for (int k = 0; k < 3; k++) { pen_depth(Z_MID, 0); if (!st.tgt[k]) fill_rrect(TGT_X[k] - 17, TGT_Y - 5, 34, 10, 4, bl); else stroke_rrect(TGT_X[k] - 17, TGT_Y - 5, 34, 10, 4, 2, tint(.4f)); }
  for (int side = 0; side < 2; side++) { float tx, ty; flip_pos(side, st.fl[side], FL_LEN, &tx, &ty); pen_depth(Z_PLAYER, 0); seg(PIV[side][0], PIV[side][1], tx, ty, FL_R * 2, pk);
    pen_depth(Z_PLAYER + .01f, 0); fill_circle(PIV[side][0], PIV[side][1], 5, ink); }
  pen_depth(Z_BACK, 0); seg(LANE_X, 152, 705, 118, 4, tint(.5f));
  /* plunger */
  pen_depth(Z_MID, 0); fill_rrect(676, 582 + st.pull * 16, 22, 14, 4, pk);
  if (st.saveT > 0 && fmodf(st.t * 4, 2) < 1.3f) { pen_depth(Z_MID, 0); text_c("SAVE", 485, 585, 2.4f, bg, &ink); }
  for (int i = 0; i < MAXBALL; i++) if (st.b[i].on && !lost) { pen_depth(Z_PLAYER + .03f, 0); fill_circle(st.b[i].x, st.b[i].y, BR + 2, ink); fill_circle(st.b[i].x, st.b[i].y, BR - 1, rgb(0xFFFFFF)); }
  /* the side panels */
  pen_depth(Z_MID, 0); snprintf(b, sizeof b, "%d", st.score); text_c(b, 145, 230, minf(8, 250.f / text_width(b)), ink, NULL);
  text_c("SCORE", 145, 180, 3, ink, NULL);
  snprintf(b, sizeof b, "BALL %d", st.balls); text_c(b, 855, 200, 4, ink, NULL);
  snprintf(b, sizeof b, "BANKS %d", st.banks); text_c(b, 855, 260, 3, ink, NULL);
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("HOLD B, LET GO TO LAUNCH", VW / 2, 330, 4, bg, &ink); }
}
static void draw_bottom(void) {
  char b[40]; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else snprintf(b, sizeof b, "BALL %d  BANKS %d", st.balls, st.banks);
  score_card("PHILLY PINBALL", st.score, BEST[G_PINBALL], status, "L/R OR TAP SIDES: FLIP   B: PLUNGER");
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_PINBALL = {"PHILLY PINBALL", G_PINBALL, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
