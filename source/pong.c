/* Philly Pong: you (left) against the CPU (right). The ball is a star.
   Modes: CLASSIC (beat the easy, medium and hard CPU, first to 5 each), LONG GAME (first to 11), WALL (solo rally). */
#include "game.h"

#define PX 50.f
#define CX 928.f
#define PW 22.f
#define PH 120.f
#define BIG 190.f
#define BR 18.f
#define PSPEED 760.f

enum { M_READY, M_SERVE, M_PLAY, M_OVER };
static struct {
  int mode; float t, dead, shake, serveT;
  float py, cy, bx, by, vx, vy, spin, aim;      /* paddles are centred on py/cy */
  int me, cpu, level, rally, score; int lastHit;   /* 0 = you, 1 = cpu */
  float x2, slow, big; bool shield; float shieldFlash;
  bool hasPu; int puKind; float pux, puy, puT, puNext; bool won; const char *msg;
} st;
static Sparks SP; static Pops PO;
static const char *LEVELS[3] = {"EASY CPU", "MEDIUM CPU", "HARD CPU"};
static const float CPU_SPEED[3] = {290, 420, 600}, CPU_ERR[3] = {60, 34, 14};
static int target(void) { return MODE == 0 ? 5 : 11; }
static bool wall(void) { return MODE == 2; }
static float ph(void) { return st.big > 0 ? BIG : PH; }

static void serve(int toward) {
  st.bx = VW / 2; st.by = VH / 2; st.vx = st.vy = 0; st.mode = M_SERVE; st.serveT = .8f; st.rally = 0;
  st.aim = toward;
}
static void start(void) {
  memset(&st, 0, sizeof st); st.shield = shield_start(); st.mode = M_READY; st.py = st.cy = VH / 2; st.bx = VW / 2; st.by = VH / 2;
  st.level = MODE == 1 ? 1 : 0; st.puNext = 6; sparks_clear(&SP); pops_clear(&PO);
}
static void end_run(bool won, const char *msg) {
  st.mode = M_OVER; st.dead = 0; st.won = won; st.msg = msg;
  if (won) { sfx(SFX_CLEAR); burst(&SP, VW / 2, VH / 2, 30, 200, 460, .9f, 18); } else { sfx(SFX_CRASH); st.shake = SHAKE_MAX; }
  best_submit(G_PONG, st.score); hist_push(G_PONG, st.score); settings_save();
}
static void point(bool mine) {
  Col ink = cINK(), pink = cPINK();
  if (mine) {
    st.me++; int pts = st.x2 > 0 ? 2 : 1; st.score += pts; stat_add(STT_PONG_POINTS, 1); sfx(SFX_POINT);
    burst(&SP, CX, st.by, 14, 140, 300, .5f, 16); pops_add(&PO, pts > 1 ? "+2" : "+1", VW * .7f, 70, ink, NULL, 5, 0);
  } else { st.cpu++; sfx(SFX_DROP); st.shake = 6; burst(&SP, PX, st.by, 10, 120, 240, .4f, 14); }
  best_submit(G_PONG, st.score);
  if (st.me >= target()) {
    st.score += 10;
    if (MODE == 0 && st.level < 2) { st.level++; st.me = st.cpu = 0; char b[32]; snprintf(b, sizeof b, "NEXT: %s", LEVELS[st.level]); pops_add(&PO, b, VW / 2, VH / 2 - 90, rgb(C_YEL), &ink, 6, 0); sfx(SFX_MILE); serve(-1); return; }
    if (MODE == 0) stat_max(STT_PONG_HARD, 1);
    end_run(true, "YOU WIN!"); return;
  }
  if (st.cpu >= target()) { end_run(false, MODE == 0 ? (st.level == 0 ? "THE EASY CPU GOT YOU." : st.level == 1 ? "MEDIUM CPU WINS." : "SO CLOSE. HARD CPU WINS.") : "CPU WINS."); return; }
  (void)pink; serve(mine ? 1 : -1);
}
static void grab_pu(void) {
  Col ink = cINK(), bg = cBG(), c = pk_col(st.puKind);
  if (st.lastHit == 0) {
    switch (st.puKind) {
      case PK_PINK: st.x2 = 10 * pu_mul(); pops_add(&PO, "2X POINTS", st.pux, st.puy - 60, ink, &c, 5, 0); break;
      case PK_BLUE: st.slow = 6 * pu_mul(); pops_add(&PO, "SLOW-MO", st.pux, st.puy - 60, ink, &c, 5, 0); break;
      case PK_GREEN: st.shield = true; pops_add(&PO, "SHIELD UP", st.pux, st.puy - 60, bg, &c, 5, 0); break;
      default: st.score += 5; pops_add(&PO, "+5", st.pux, st.puy - 60, rgb(C_YEL), &c, 6, 0); break;
    }
    stat_add(STT_POWER, 1); sfx(SFX_GRAB);
  } else sfx(SFX_CUT);
  burst(&SP, st.pux, st.puy, 12, 120, 240, .5f, 14); st.hasPu = false; st.puNext = 8 + frand() * 6;
}
static void bounce_off(float pyc, float h, int side) {
  float off = clampf((st.by - pyc) / (h / 2 + BR), -1, 1), sp = minf(1150, hypotf(st.vx, st.vy) * 1.05f + 8);
  float a = off * 1.0f; st.vx = cosf(a) * sp * (side == 0 ? 1 : -1); st.vy = sinf(a) * sp; st.spin = off * 12;
  st.lastHit = side; sfx(SFX_BOUNCE);
}
static void update(const Input *in, float dt) {
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  if (st.shieldFlash > 0) st.shieldFlash -= dt;
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  /* your paddle: D-pad / circle pad, or drag on the touch screen */
  float mv = ((in->held & K_DOWN) ? 1.f : 0.f) - ((in->held & K_UP) ? 1.f : 0.f);
  st.py += mv * PSPEED * dt;
  if (in->touching) st.py += (in->ty / 240.f * VH - st.py) * minf(1, dt * 18);
  st.py = clampf(st.py, ph() / 2, VH - ph() / 2);
  if (st.mode == M_READY) { if ((in->down & (K_A | K_UP | K_DOWN)) || in->touchDown) { PLAYED[G_PONG]++; serve(1); } return; }
  if (st.x2 > 0) st.x2 -= dt; if (st.slow > 0) st.slow -= dt; if (st.big > 0) st.big -= dt;
  /* cpu paddle follows the ball when it's coming, drifts home when it isn't */
  if (!wall()) {
    float goal = st.vx > 0 ? st.by + sinf(st.t * 1.7f) * CPU_ERR[st.level] : VH / 2;
    float d = goal - st.cy, m = CPU_SPEED[st.level] * dt; st.cy += clampf(d, -m, m); st.cy = clampf(st.cy, PH / 2, VH - PH / 2);
  }
  if (st.mode == M_SERVE) {
    st.serveT -= dt; if (st.serveT <= 0) { float a = (frand() - .5f) * .8f, sp = wall() ? 520 : 480; st.vx = cosf(a) * sp * st.aim; st.vy = sinf(a) * sp; st.mode = M_PLAY; st.lastHit = st.aim > 0 ? 0 : 1; }
    return;
  }
  float k = st.slow > 0 ? .55f : 1;
  st.bx += st.vx * dt * k; st.by += st.vy * dt * k;
  if (st.by < BR) { st.by = BR; st.vy = fabsf(st.vy); sfx(SFX_CLICK); }
  if (st.by > VH - BR) { st.by = VH - BR; st.vy = -fabsf(st.vy); sfx(SFX_CLICK); }
  /* your paddle */
  if (st.vx < 0 && st.bx - BR < PX + PW && st.bx > PX - 10 && fabsf(st.by - st.py) < ph() / 2 + BR) {
    st.bx = PX + PW + BR; bounce_off(st.py, ph(), 0); st.rally++; stat_max(STT_PONG_RALLY, st.rally);
    if (wall()) { st.score++; stat_add(STT_PONG_POINTS, 1); best_submit(G_PONG, st.score); if (st.score % 10 == 0) { char b[16]; snprintf(b, sizeof b, "%d!", st.score); pops_add(&PO, b, VW / 2, 80, rgb(C_YEL), &(Col){0, 0, 0}, 6, 0); sfx(SFX_MILE); } }
    if (st.rally > 0 && st.rally % 10 == 0) { char b[24]; snprintf(b, sizeof b, "%d HIT RALLY", st.rally); pops_add(&PO, b, VW / 2, 120, cINK(), NULL, 4, 0); }
  }
  /* the right side: the cpu paddle, or a wall */
  if (wall()) { if (st.bx > VW - 30 - BR) { st.bx = VW - 30 - BR; st.vx = -fabsf(st.vx) * 1.02f; st.vy += (frand() - .5f) * 120; sfx(SFX_BOUNCE); } }
  else if (st.vx > 0 && st.bx + BR > CX && st.bx < CX + PW + 10 && fabsf(st.by - st.cy) < PH / 2 + BR) { st.bx = CX - BR; bounce_off(st.cy, PH, 1); }
  /* power-ups float in the middle; the ball picks them up */
  if (!st.hasPu) { st.puNext -= dt; if (st.puNext <= 0) { st.hasPu = true; st.puKind = irand(PK_COUNT); st.pux = VW / 2 + (frand() - .5f) * 200; st.puy = 120 + frand() * (VH - 240); st.puT = 9; } }
  else { st.puT -= dt; if (st.puT <= 0) { st.hasPu = false; st.puNext = 6; } else if (hypotf(st.bx - st.pux, st.by - st.puy) < BR + 26) grab_pu(); }
  /* out */
  if (st.bx < -BR) {
    if (st.shield) { st.shield = false; st.bx = BR; st.vx = fabsf(st.vx); st.shieldFlash = .4f; sfx(SFX_FLAG); }
    else if (wall()) { end_run(false, st.rally > 20 ? "WHAT A RALLY." : "MISSED IT."); return; }
    else point(false);
  }
  if (!wall() && st.bx > VW + BR) point(true);
  LIVE[G_PONG] = st.score;
}
static void draw_top(void) {
  Col ink = cINK(), pink = cPINK(); char b[16];
  backdrop(0, 0);
  pen_depth(Z_BACK, 0);
  if (!wall()) for (int y = 0; y < 15; y++) fill_rrect(VW / 2 - 8, 12 + y * 40, 16, 16, 5, tint(.3f));
  else for (int y = 0; y < 15; y++) fill_rrect(VW - 30, y * 40 + 4, 26, 32, 7, ink);
  if (!wall()) { snprintf(b, sizeof b, "%d", st.me); text_c(b, VW / 2 - 110, 80, 11, tint(.45f), NULL); snprintf(b, sizeof b, "%d", st.cpu); text_c(b, VW / 2 + 110, 80, 11, tint(.45f), NULL); }
  else { snprintf(b, sizeof b, "%d", st.score); text_c(b, VW / 2, 80, 11, tint(.45f), NULL); }
  if (st.shield || st.shieldFlash > 0) { pen_depth(Z_MID, 0); fill_rrect(4, 0, 10, VH, 4, rgb(C_GREEN)); }
  if (st.hasPu && (st.puT > 2 || fmodf(st.t * 8, 2) < 1.4f)) { pen_depth(Z_MID, 0); draw_pickup(st.puKind, st.pux, st.puy, 44, pk_col(st.puKind), true); }
  /* paddles: stacks of rounded pixels */
  pen_depth(Z_PLAYER, 0);
  int n = (int)(ph() / 30); for (int k = 0; k < n; k++) fill_rrect(PX, st.py - ph() / 2 + k * (ph() / n) + 2, PW, ph() / n - 4, 6, st.big > 0 ? rgb(C_GREEN) : ink);
  if (!wall()) for (int k = 0; k < 4; k++) fill_rrect(CX, st.cy - PH / 2 + k * 30 + 2, PW, 26, 6, pink);
  if (st.mode != M_OVER || st.won) { pen_depth(Z_PLAYER + .03f, 0); shape(&MESH_STAR, st.bx, st.by, BR * 2.3f, st.t * (2 + fabsf(st.spin)), ink, false, 0); }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A TO SERVE", VW / 2, VH - 70, 5, cBG(), &ink); }
  if (st.mode == M_SERVE && !wall() && MODE == 0 && st.me == 0 && st.cpu == 0) { pen_depth(Z_POP, 0); text_c(LEVELS[st.level], VW / 2, VH / 2, 6, cBG(), &ink); }
}
static void draw_bottom(void) {
  char b[40], h[40]; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else if (wall()) snprintf(b, sizeof b, "RALLY %d", st.rally);
  else if (MODE == 0) snprintf(b, sizeof b, "%d - %d  VS %s", st.me, st.cpu, LEVELS[st.level]);
  else snprintf(b, sizeof b, "%d - %d  FIRST TO %d", st.me, st.cpu, target());
  snprintf(h, sizeof h, "%s", "D-PAD OR DRAG HERE: MOVE YOUR PADDLE");
  score_card("PHILLY PONG", st.score, BEST[G_PONG], status, h);
  float x = 290;
  if (st.shield) { draw_pickup(PK_GREEN, x, 153, 22, rgb(C_GREEN), true); x -= 30; }
  if (st.slow > 0) { draw_pickup(PK_BLUE, x, 153, 22, rgb(C_BLUE), true); x -= 30; }
  if (st.x2 > 0) draw_pickup(PK_PINK, x, 153, 22, rgb(C_PINK), true);
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || st.mode == M_SERVE; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_PONG = {"PHILLY PONG", G_PONG, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
