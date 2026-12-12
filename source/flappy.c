/* Flappy Philly — a star tumbles through columns of pixels. Ported from phillyfoster.com/play.html. */
#include "game.h"

#define G_ 1900.f
#define FLAP -560.f
#define SPEED 230.f
#define CELL 40.f
#define PAD 6.f
#define GAP (5 * CELL)
#define SPACING 330.f
#define R 26.f
#define MOVER_EVERY 10
#define MOVER_FIRST 5
#define MOVER_STEP .64f
#define X_AFTER 10
#define X_CHANCE .25f
#define TRI_AFTER 3
#define TRI_CHANCE .3f
#define FF_TIME 3.f
#define FF_SPEED 1.7f
#define FLIP_AT 50
#define FLIP_LEN 10
#define RAMP_COLS 150.f
#define RAMP_SPEED .1f
#define SLOW_TIME 3.5f
#define SLOW_SPEED .6f
#define SHIELD_GRACE .9f
#define CHOICE_CHANCE .8f
#define CLOSE_ROOM 16.f
#define MILESTONE 10
#define CRASH_BURST 28
#define BURST_N 5
#define BURST_LIFE .45f
#define SPIN 2.4f
#define KICK 7.f
#define MIN_ROW 2
#define MAX_ROW ((int)(VH / CELL - GAP / CELL - 2))
#define BIRD_X 260.f
#define FB_GROUND 540.f

static const int PK_W[PK_COUNT] = {4, 3, 2, 2};

enum { M_READY, M_PLAY, M_OVER, M_REWIND };
typedef struct { int kind; float y; } Choice;
typedef struct {
  float x; int row; bool gate; int flip; bool mover, flipped, tri; int kind; bool hasChoice; Choice choice[2];
  bool got, passed, closeDone; int dir; float tick, minRoom;
  bool solid, boss; uint16_t holes, armor;                               /* story: a column with no gap, and the cells you've shot out */
  float flash; Col flashC;                                  /* the column lights up as you clear it */
} Pipe;
#define MAXP 10
static struct {
  int mode; float y, v, t; Pipe p[MAXP]; int np, made, score; float dead, ang, spin, ff; int mult;
  float slow; bool shield; float grace; float grav; int cols, mile; char note[64]; float noteT; int gateAt;
  float shake, cx, cy, scroll; int runPU, runClose;
} st;
/* flap effects for the non-star shapes */
typedef struct { int kind; float y, t, g; } Fx;
static Fx FX[8]; static int nfx = 0;
static Sparks SP; static Pops PO; static Wipe WIPE = {-1, false};
static const char *CRASH[] = {"WIPEOUT!", "BONK!", "OOF.", "CUT!", "THAT'S A WRAP.", "DROPPED FRAMES.", "RENDER FAILED.", "OUT OF FRAME.",
                              "BAD KEYFRAME.", "MISSED THE CUE.", "CTRL+Z?", "GG.", "SO CLOSE.", "NICE TRY.", "RE-RENDER?", "TOO MUCH EASE."};
static const char *crashMsg = "WIPEOUT!";
/* story mode lives in flappy_story.h, included at the end */
static bool story(void); static void story_pipe(Pipe *q); static void story_col(Pipe *p); static void story_crash(void); static void story_flap(void);
static void story_start(void); static void story_update(const Input *in, float dt); static void story_top(void); static void story_bottom(void);
static bool story_fb(void); static void draw_fb(void);
static const char *MILES[] = {"", "WARMED UP", "ON A ROLL", "IN THE ZONE", "LOCKED IN", "HALFWAY", "NO BRAKES", "UNREAL", "STAR POWER", "ALMOST 100", "LEGEND"};

typedef struct { char t[32]; Col fg, bg; float age; } Stamp;
static Stamp STQ[4]; static int stqN = 0;
static void reset(void) {
  memset(&st, 0, sizeof st); st.mode = M_READY; st.y = VH * .45f; st.spin = SPIN; st.mult = 1; st.grav = 1; st.gateAt = -1;
  sparks_clear(&SP); pops_clear(&PO); nfx = 0; stqN = 0;
}
static bool storyOn;
static void start(void) { reset(); WIPE.t = -1; storyOn = MODE == 3; if (storyOn) story_start(); }

static int pick(int not) {
  int tot = 0; for (int k = 0; k < PK_COUNT; k++) if (k != not) tot += PK_W[k];
  float r = frand() * tot; for (int k = 0; k < PK_COUNT; k++) { if (k == not) continue; r -= PK_W[k]; if (r < 0) return k; }
  return not == 0 ? 1 : 0;
}
static void add_pipe(float x) {
  if (st.np >= MAXP) return;
  Pipe *q = &st.p[st.np]; memset(q, 0, sizeof *q); q->x = x; q->minRoom = 1e9f;
  int m = st.made % FLIP_AT;
  if (SET[F_FLIP] && st.made >= FLIP_AT && (m == 0 || m == FLIP_LEN) && st.gateAt != st.made) {   /* the break: a gate of arrows */
    st.gateAt = st.made; q->gate = true; q->flip = m == 0 ? -1 : 1; st.np++; return;
  }
  if (!SET[F_FLIP] && st.grav < 0) st.grav = 1;
  st.made++;
  Pipe *prev = st.np ? &st.p[st.np - 1] : NULL;
  bool mover = SET[F_MOVERS] && st.made % MOVER_EVERY == MOVER_FIRST % MOVER_EVERY;
  bool flipped = SET[F_XCOLS] && !mover && st.made > X_AFTER && !(prev && (prev->flipped || prev->gate)) && frand() < X_CHANCE;
  int rows = mover ? MIN_ROW + 1 + irand(MAX_ROW - MIN_ROW - 1) : MIN_ROW + irand(MAX_ROW - MIN_ROW + 1);
  bool tri = SET[F_POWERUPS] && !flipped && st.made > TRI_AFTER && frand() < TRI_CHANCE;
  q->row = rows; q->mover = mover; q->flipped = flipped; q->tri = tri; q->kind = tri ? pick(-1) : -1;
  if (SET[F_POWERUPS] && flipped && frand() < CHOICE_CHANCE) {
    int a = pick(-1), b = pick(a); float t0 = rows * CELL, b0 = t0 + GAP;
    q->hasChoice = true; q->choice[0].kind = a; q->choice[0].y = maxf(t0 / 2, t0 - CELL * 2); q->choice[1].kind = b; q->choice[1].y = minf((b0 + VH) / 2, b0 + CELL * 2);
  }
  q->dir = frand() < .5f ? -1 : 1;
  if (story()) story_pipe(q);
  st.np++;
}
/* callouts: the top screen stays clean. The column you clear lights up, and the words stamp onto the bottom screen's status bar. */
static void pop(const char *text, Col col, const Col *bg, float px, float dy) {
  (void)px; (void)dy; if (!SET[S_CALLOUTS]) return;
  if (stqN == 4) { memmove(STQ, STQ + 1, sizeof(Stamp) * 3); stqN--; }
  Stamp *s = &STQ[stqN++]; snprintf(s->t, sizeof s->t, "%s", text); s->fg = bg ? col : cINK(); s->bg = bg ? *bg : cPINK(); s->age = 0;
  if (stqN == 1) s->age = 0;
}
static void rewind_(void) {
  st.mode = M_REWIND; sparks_clear(&SP); pops_clear(&PO);
  for (int i = 0; i < st.np; i++) st.p[i].x = roundf(st.p[i].x / CELL) * CELL;
  wipe_start(&WIPE); sfx(SFX_REWIND);
}
static void flap(void) {
  if (st.mode == M_REWIND || wipe_active(&WIPE)) return;
  if (st.mode == M_OVER) { if (st.dead > .45f) rewind_(); return; }
  if (st.mode == M_READY) { st.mode = M_PLAY; if (!story()) PLAYED[G_FLAPPY]++; for (int i = 0; i < 4; i++) add_pipe(VW + 80 + i * SPACING); }
  st.v = FLAP * st.grav; st.spin = SPIN + KICK; sfx(SFX_FLAP); stat_add(STT_FLAPS, 1);
  if (story()) story_flap();
  if (SET[S_SHAPE] != 0) {                     /* each shape has its own flap */
    if (nfx == 8) { memmove(FX, FX + 1, sizeof(Fx) * 7); nfx--; }
    FX[nfx].kind = SET[S_SHAPE]; FX[nfx].y = st.y; FX[nfx].t = 0; FX[nfx].g = st.grav; nfx++; return;
  }
  for (int i = 0; i < BURST_N; i++) {
    float a = (float)M_PI * (.55f + frand() * .6f), sp = 120 + frand() * 160;
    sparks_add(&SP, BIRD_X - 10, st.y + 12 * st.grav, cosf(a) * sp - 60, sinf(a) * sp * st.grav, 20 + frand() * 14, BURST_LIFE);
  }
}
static bool cell_solid(const Pipe *p, int r) {
  if (p->holes >> r & 1) return false; if (p->solid) return true;
  float y0 = r * CELL, top = p->row * CELL; return y0 < top - .5f || y0 >= top + GAP - .5f;
}
static bool hit(const Pipe *p) {
  if (p->gate) return false;
  float bx = BIRD_X, cx = maxf(p->x, minf(bx, p->x + 2 * CELL)), top = p->row * CELL;
  if (p->solid || p->holes) {   /* cell by cell: shot-out cells are open */
    float r = R * .82f; if (fabsf(cx - bx) >= r) return false;
    for (int k = 0; k < (int)(VH / CELL); k++) if (cell_solid(p, k)) { float cy = clampf(st.y, k * CELL, (k + 1) * CELL); if (hypotf(cx - bx, cy - st.y) < r) return true; }
    return false; }
  if (p->flipped) { float xc = p->x + CELL, half = GAP / 3 / 2;
    return fabsf(bx - xc) < half + R * .7f && st.y + R * .7f > top && st.y - R * .7f < top + GAP; }
  bool inTop = st.y - R * .82f < top, inBot = st.y + R * .82f > top + GAP;
  return fabsf(cx - bx) < R * .82f && (inTop || inBot);
}
static void note(const char *s, float t) { snprintf(st.note, sizeof st.note, "%s", s); st.noteT = t; }

static void step(float dt) {
  st.t += dt;
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  if (wipe_step(&WIPE, dt)) { reset(); sfx(SFX_CUT); }
  sparks_step(&SP, dt, st.grav);
  for (int i = 0; i < st.np; i++) if (st.p[i].flash > 0) st.p[i].flash -= dt;
  if (stqN) { STQ[0].age += dt; if (STQ[0].age > (stqN > 1 ? .7f : 1.1f)) { memmove(STQ, STQ + 1, sizeof(Stamp) * (stqN - 1)); stqN--; } }
  { int k = 0; for (int i = 0; i < nfx; i++) { FX[i].t += dt; if (FX[i].t < .3f) FX[k++] = FX[i]; } nfx = k; }
  st.spin += (SPIN - st.spin) * minf(1, dt * 2.5f);
  if (st.mode != M_OVER) st.ang += st.spin * dt;
  if (st.mode == M_READY) { st.y = VH * .45f + sinf(st.t * 4) * 10; st.scroll += SPEED * .3f * dt; return; }
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (st.mode == M_REWIND) return;
  st.v += G_ * st.grav * dt; st.y += st.v * dt;
  if (st.noteT > 0) st.noteT -= dt;
  pops_step(&PO, dt, 0);
  if (st.ff > 0) { st.ff = maxf(0, st.ff - dt); if (st.ff == 0) st.mult = 1; }
  if (st.slow > 0) st.slow = maxf(0, st.slow - dt);
  if (st.grace > 0) st.grace -= dt;
  float spd = SPEED * (1 + (SET[F_RAMP] ? RAMP_SPEED * minf(1, st.cols / RAMP_COLS) : 0)) * (st.ff > 0 ? FF_SPEED : 1) * (st.slow > 0 ? SLOW_SPEED : 1);
  st.scroll += spd * dt;
  char buf[48]; Col ink = cINK(), yel = rgb(C_YEL), blue = rgb(C_BLUE), green = rgb(C_GREEN), red = rgb(C_RED), pink = rgb(C_PINK);
  for (int i = 0; i < st.np; i++) {
    Pipe *p = &st.p[i]; p->x -= spd * dt;
    if (p->gate) {
      if (!p->passed && p->x + CELL < BIRD_X) { p->passed = true; st.grav = (float)p->flip; st.v *= .25f; sfx(p->flip < 0 ? SFX_FLIP_UP : SFX_FLIP_DOWN); if (p->flip > 0) stat_add(STT_FLIPS, 1);
        note(p->flip < 0 ? "UPSIDE DOWN!" : "BACK DOWN", 1.6f); pop(st.note, ink, &blue, 5, 0); }
      continue;
    }
    int grabbed = -1;
    if (!p->got) {
      if (p->tri && hypotf(BIRD_X - (p->x + CELL), st.y - (p->row * CELL + GAP / 2)) < R + 20) grabbed = p->kind;
      else if (p->hasChoice) for (int c = 0; c < 2; c++) if (hypotf(BIRD_X - (p->x + CELL), st.y - p->choice[c].y) < R + 20) { grabbed = p->choice[c].kind; break; }
    }
    if (grabbed >= 0) {
      p->got = true; p->kind = grabbed; sfx(SFX_GRAB); stat_add(STT_POWER, 1); stat_max(STT_BEST_PU_RUN, ++st.runPU);
      if (grabbed == PK_BLUE) { st.score++; st.slow = SLOW_TIME; pop("SLOW-MO", ink, &blue, 5, 0); }
      else if (grabbed == PK_GREEN) { st.score++; st.shield = true; pop("SHIELD UP", ink, &green, 5, 0); }
      else if (grabbed == PK_RED) { st.score += 5; pop("+5", yel, &red, 6, 0); }
      else { st.score++; st.mult = st.ff > 0 ? st.mult + 1 : 2; st.ff = FF_TIME; snprintf(buf, sizeof buf, ">> %dX POINTS", st.mult); pop(buf, ink, &pink, 5, 0); }
    }
    if (p->mover && (p->tick += dt) >= MOVER_STEP) {
      p->tick -= MOVER_STEP;
      if (p->row + p->dir < MIN_ROW || p->row + p->dir > MAX_ROW) p->dir *= -1;
      p->row += p->dir;
    }
    if (!p->passed && p->x + 2 * CELL < BIRD_X) {
      p->passed = true; p->flash = .3f; p->flashC = cPINK(); st.cols++; st.score += st.ff > 0 ? st.mult : 1; sfx(SFX_POINT); if (!story()) stat_add(STT_COLS, 1); else story_col(p);
      if (st.ff > 0) { snprintf(buf, sizeof buf, "+%d", st.mult); pop(buf, ink, NULL, 4, 0); }
    }
    if (p->x < BIRD_X + R && p->x + 2 * CELL > BIRD_X - R) {
      float top = p->row * CELL, room = minf(st.y - R - top, top + GAP - (st.y + R)); p->minRoom = minf(p->minRoom, room);
    }
    if (p->passed && !p->closeDone) {
      p->closeDone = true;
      if (SET[F_CLOSE] && !p->flipped && p->minRoom >= 0 && p->minRoom < CLOSE_ROOM) { st.score++; p->flashC = rgb(C_YEL); p->flash = .5f; pop("CLOSE! +1", yel, &ink, 4, 0); sfx(SFX_POINT); stat_add(STT_CLOSE, 1); stat_max(STT_BEST_CLOSE_RUN, ++st.runClose); }
    }
  }
  int mile = st.score / MILESTONE * MILESTONE;
  if (mile > st.mile) {
    st.mile = mile; snprintf(buf, sizeof buf, "%d! %s", mile, mile <= 100 ? MILES[mile / 10] : "KEEP GOING"); note(buf, 1.8f); sfx(SFX_MILE);
    Col bg = cINK(); pop(st.note, yel, &bg, 5, 0);
    for (int i = 0; i < 14; i++) { float a = frand() * (float)M_PI * 2, sp = 140 + frand() * 260;
      sparks_add(&SP, BIRD_X, st.y, cosf(a) * sp, sinf(a) * sp, 16 + frand() * 18, .6f + frand() * .3f); }
  }
  if (st.np && st.p[0].x < -150) {
    float lastx = st.p[st.np - 1].x; memmove(st.p, st.p + 1, sizeof(Pipe) * (st.np - 1)); st.np--; add_pipe(lastx + SPACING);
  }
#ifdef PC_GOD
  st.y = clampf(st.y, R, VH - R); st.grace = 1;
#endif
  bool hitCol = false; if (st.grace <= 0) for (int i = 0; i < st.np; i++) if (hit(&st.p[i])) { hitCol = true; break; }
  if (story() && story_fb() && st.y > FB_GROUND - R * .8f && st.grace <= 0) hitCol = true;   /* Flappy Bird has a floor */
  if (hitCol && st.shield) { st.shield = false; st.grace = SHIELD_GRACE; sfx(SFX_CRASH); st.shake = 6; pop("SHIELD SAVED YOU", ink, &green, 5, 0); }
  else if (st.y > VH + R || st.y < -R * 2 || hitCol) {
    st.mode = M_OVER; st.dead = 0; pops_clear(&PO); crashMsg = pick_line(CRASH, 16, crashMsg); sfx(SFX_CRASH);
    st.y = clampf(st.y, R * 1.2f, VH - R * 1.2f); st.v = 0; st.cx = BIRD_X; st.cy = st.y; st.shake = SHAKE_MAX;
    for (int i = 0; i < CRASH_BURST; i++) { float a = frand() * (float)M_PI * 2, sp = 180 + frand() * 420;
      sparks_add(&SP, st.cx, st.cy, cosf(a) * sp, sinf(a) * sp - 120, 18 + frand() * 30, .7f + frand() * .5f); }
    if (story()) story_crash(); else { best_submit(G_FLAPPY, st.score); hist_push(G_FLAPPY, st.score); settings_save(); }
  }
}
static void update(const Input *in, float dt) {
  if (story()) { story_update(in, dt); return; }
  if ((in->down & (K_A | K_B | K_X | K_UP)) || in->touchDown) flap();
#ifdef PC_AUTOPILOT   /* test harness only: steer toward the next gap */
  if (st.mode == M_PLAY) { float target = VH / 2; for (int i = 0; i < st.np; i++) if (!st.p[i].gate && st.p[i].x + 2 * CELL > BIRD_X - R) {
      target = st.p[i].flipped ? (st.p[i].row * CELL > VH / 2 ? st.p[i].row * CELL / 2 : (st.p[i].row * CELL + GAP + VH) / 2) : st.p[i].row * CELL + GAP / 2; break; }
    if (st.grav > 0 ? (st.y > target + 18 && st.v > -100) : (st.y < target - 18 && st.v < 100)) flap(); }
#endif
  if (in->down & K_Y) { /* handled by the app (sound) */ }
  step(dt * speed_scale(SET[F_SPEED]));
  LIVE[G_FLAPPY] = st.score;
}

/* ---------------- drawing ---------------- */
static bool lost(void) { return st.mode == M_OVER || st.mode == M_REWIND; }
static bool outl(float x, float y) { return rippled(lost(), st.dead, st.cx, st.cy, x, y); }
static float edge(float x) { return clampf(minf(x, VW - x) / minf(CELL * 5, VW * .15f), 0, 1); }
static int wipe_e(float e, float order) {         /* 0 = hidden, 1 = solid, 2 = outline */
  if (e >= 1) return 1;
  float o = clampf(order, 0, 1) * .6f;
  if (e <= o) return 0;
  return e < o + .3f ? 2 : 1;
}
static uint16_t curHoles = 0, curArmor = 0;   /* cells shot out of the column being drawn */
static void draw_stack(float x, float y0, float y1, Col col, float e, bool fromTop) {
  float span = maxf(CELL, y1 - y0), s = CELL - PAD;
  for (float y = y0; y + CELL <= y1 + .5f; y += CELL) for (int c = 0; c < 2; c++) {
    float cx = x + c * CELL + PAD / 2, cy = y + PAD / 2;
    if (cx < 0 || cx + s > VW) continue;
    int row = (int)(y / CELL + .5f); if (curHoles >> row & 1) continue;
    int w = wipe_e(e, fromTop ? (y - y0) / span : (y1 - y - CELL) / span);
    if (!w) continue;
    pixel_cube(cx, cy, s, 7, curArmor >> row & 1 ? cPINK() : col, w == 2 || outl(cx + s / 2, cy + s / 2));
  }
}
static void tri_at(float x, float y, float s, float rot, Col c) {
  pen_save(); pen_translate(x, y); pen_rotate(rot); pen_scale(s / 100, s / 100); pen_translate(-MESH_TRI.w / 2, -MESH_TRI.h / 2); fill_mesh(&MESH_TRI, c); pen_restore();
}
void draw_pickup(int kind, float x, float y, float s, Col col, bool solid) {
  Col c = solid ? col : cINK(); float z = pen_z(), d = pen_thick();
  if (kind == PK_PINK) { tri_at(x - s * .26f, y, s * .72f, 0, c); tri_at(x + s * .26f, y, s * .72f, 0, c); }
  else if (kind == PK_BLUE) {                       /* slow-mo: an hourglass */
    shape(&MESH_HOURGLASS, x, y, s * .92f, 0, c, false, 0);
  } else if (kind == PK_GREEN) {                     /* shield: a plus (a sideways X) on a green square */
    Col mark = solid ? rgb(C_YEL) : cBG();
    fill_rrect(x - s * .5f, y - s * .5f, s, s, s * .24f, c);
    pen_depth(z + .02f, 0); shape(&MESH_X, x, y, s * .62f, (float)M_PI / 4, mark, false, 0); pen_depth(z, d);
  } else {                                           /* +5: a lightning bolt coin */
    Col mark = solid ? rgb(C_YEL) : cBG();
    fill_circle(x, y, s * .5f, c);
    pen_depth(z + .02f, 0); shape(&MESH_BOLT, x, y, s * .6f, 0, mark, false, 0); pen_depth(z, d);
  }
}

/* the player: every shape tumbles, except the play triangle, which flies like Flappy Bird */
static void draw_player(Col c, bool crashed) {
  int sh = SET[S_SHAPE]; float s = R * 2.3f, z = Z_PLAYER; Col ink = cINK(), bg = cBG();
  float rot = st.ang;
  if (sh == 2) { float v = st.v * st.grav; rot = (v < 0 ? -.25f : minf(1.57f, -.25f + v / 600 * 1.82f)) * st.grav; }
  pen_depth(z, .22f);
  if (sh == 0) {
    float k = s / 100;
    pen_save(); pen_translate(BIRD_X, st.y); pen_rotate(rot); pen_scale(k, k); pen_translate(-50, -52);
    if (crashed) { fill_mesh(&MESH_STAR, bg); pen_depth(z + .02f, .24f); stroke_mesh(&MESH_STAR, 3 / k, ink); } else fill_mesh(&MESH_STAR, c);
    pen_restore(); return;
  }
  if (sh == 4) {
    float w = s * .68f;
    pen_save(); pen_translate(BIRD_X, st.y); pen_rotate(rot);
    if (crashed) { fill_rrect(-w / 2, -w / 2, w, w, w * .22f, bg); pen_depth(z + .02f, .24f); stroke_rrect(-w / 2, -w / 2, w, w, w * .22f, 3, ink); }
    else fill_rrect(-w / 2, -w / 2, w, w, w * .22f, c);
    pen_restore(); return;
  }
  const Mesh *m = sh == 1 ? &MESH_X : sh == 2 ? &MESH_TRI : &MESH_BOLT; float size = s * (sh == 1 ? .8f : sh == 2 ? .85f : .95f);
  if (crashed) { shape(m, BIRD_X, st.y, size, rot, bg, false, 0); pen_depth(z + .02f, .24f); shape(m, BIRD_X, st.y, size, rot, ink, true, 3); }
  else shape(m, BIRD_X, st.y, size, rot, c, false, 0);
}
static void draw_fx(const Fx *f) {
  Col ink = cINK(), pink = cPINK(), blue = cBLUE(); float x = BIRD_X, y = f->y, t = f->t, g = f->g;
  pen_depth(Z_SPARK, 0);
  static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  switch (f->kind) {
    case 1: case 4:                                                  /* X or pixel: little ones pop on in a plus, twice */
      for (int ring = 0; ring < 2; ring++) { float on = ring * .07f; if (t < on || t > on + .1f) continue;
        float d = 46 + ring * 26, sz = (f->kind == 1 ? 20 : 16) - ring * 4;
        for (int k = 0; k < 4; k++) { float px = x + dirs[k][0] * d, py = y + dirs[k][1] * d; Col c = ring ? pink : ink;
          if (f->kind == 1) shape(&MESH_X, px, py, sz, 0, c, false, 0); else fill_rrect(px - sz / 2, py - sz / 2, sz, sz, sz * .25f, c); } }
      break;
    case 2: if (t < .24f) for (int i = 0; i < 2; i++) {               /* triangle: two little triangles fire straight back */
        float dist = 26 + t * 380 + i * 10; shape(&MESH_TRI, x - dist, y + (i ? -14 : 14), 24, (float)M_PI, i ? blue : pink, false, 0); }
      break;
    case 3: if (t < .06f || (t >= .08f && t < .13f)) {                /* bolt: two bolts flash under it, twice */
        shape(&MESH_BOLT, x - 30, y + 36 * g, 26, 0, pink, false, 0); shape(&MESH_BOLT, x + 6, y + 48 * g, 20, 0, ink, false, 0); }
      break;
  }
}
static void draw_top(void) {
  if (story() && story_fb()) { draw_fb(); story_top(); return; }
  backdrop(st.scroll * .35f, 0);
  Col ink = cINK();
  int next = -1; for (int j = 0; j < st.np; j++) if (!st.p[j].gate && st.p[j].x + 2 * CELL > BIRD_X - R) { next = j; break; }
  for (int i = 0; i < st.np; i++) {
    const Pipe *p = &st.p[i]; float top = p->row * CELL;
    pen_depth(Z_BACK, CUBE);
    if (i == next) pen_depth(Z_BACK + .09f * clampf(1 - (p->x - BIRD_X) / 500, 0, 1), CUBE);   /* the next column eases toward you */
    if (p->gate) {
      float k = .3f, stp = CELL * 1.6f, off = fmodf(st.t * 120, stp) * p->flip;
      for (float y = -stp; y < VH + stp; y += stp) {
        float cy = y + off, cx = p->x + CELL, e = edge(cx); if (e <= 0) continue;
        int g = wipe_e(e, fabsf(cy / VH - .5f) * -2 + 1); if (!g) continue;
        pen_save(); pen_translate(cx, cy); pen_rotate(p->flip < 0 ? -(float)M_PI / 2 : (float)M_PI / 2); pen_scale(k, k); pen_translate(-MESH_TRI.w / 2, -MESH_TRI.h / 2);
        if (g == 2 || outl(cx, cy)) stroke_mesh(&MESH_TRI, 3 / k, ink); else fill_mesh(&MESH_TRI, ink);
        pen_restore();
      }
      continue;
    }
    if (p->flipped) {
      float e = edge(p->x + CELL); if (e <= 0) continue;
      float size = GAP / 3 - 6, k = size / 100;
      for (int j = 0; j < 3; j++) {
        int w = wipe_e(e, j == 1 ? 1 : .5f); if (!w) continue;
        float ox = p->x + CELL - size / 2, oy = top + (j + .5f) * GAP / 3 - size / 2;
        pen_save(); pen_translate(ox, oy); pen_scale(k, k);
        if (w == 2 || outl(ox + size / 2, oy + size / 2)) stroke_mesh(&MESH_X, 3 / k, ink); else fill_mesh(&MESH_X, ink);
        pen_restore();
      }
      if (p->hasChoice && !p->got) {
        float s = 44 + sinf(st.t * 6) * 3; int w = wipe_e(e, 1);
        pen_depth(Z_MID, .16f);
        if (w) for (int c = 0; c < 2; c++) draw_pickup(p->choice[c].kind, p->x + CELL, p->choice[c].y, s, pk_col(p->choice[c].kind), !(w == 2 || outl(p->x + CELL, p->choice[c].y)));
      }
      continue;
    }
    float e = edge(p->x + CELL); if (e <= 0) continue;
    Col pc = p->flash > 0 && fmodf(p->flash * 14, 2) < 1.3f ? p->flashC : ink;
    curHoles = p->holes; curArmor = p->armor;
    if (p->solid) draw_stack(p->x, 0, VH, pc, e, true);
    else { draw_stack(p->x, 0, top, pc, e, true); draw_stack(p->x, top + GAP, VH, pc, e, false); }
    curHoles = 0; curArmor = 0;
    if (p->tri && !p->got) {
      float s = 44 + sinf(st.t * 6) * 3; int w = wipe_e(e, 1);
      pen_depth(Z_MID, .16f);
      if (w) draw_pickup(p->kind, p->x + CELL, top + GAP / 2, s, pk_col(p->kind), !(w == 2 || outl(p->x + CELL, top + GAP / 2)));
    }
  }
  /* the player */
  draw_player(st.mode == M_OVER ? ink : (st.shield || st.grace > 0) && !(st.grace > 0 && fmodf(st.t * 12, 2) < 1) ? rgb(C_GREEN) : ink, st.mode == M_OVER);
  for (int i = 0; i < nfx; i++) draw_fx(&FX[i]);
  /* active power-ups ride just above the player */
  if (st.mode == M_PLAY) { int n = (st.ff > 0) + (st.slow > 0) + st.shield; float x = BIRD_X - (n - 1) * 16, y = st.y - 58 * st.grav; pen_depth(Z_POP, 0);
    if (st.ff > 0) { draw_pickup(PK_PINK, x, y, 22, rgb(C_PINK), true); x += 32; }
    if (st.slow > 0) { draw_pickup(PK_BLUE, x, y, 22, rgb(C_BLUE), true); x += 32; }
    if (st.shield) draw_pickup(PK_GREEN, x, y, 22, rgb(C_GREEN), true); }
  sparks_draw(&SP);
  pops_draw(&PO);
  wipe_draw(&WIPE, CELL, PAD, 7, 0, 0);
  if (story()) story_top();
}

static void draw_bottom(void) {
  if (story()) { story_bottom(); return; }
  /* the score card: big score, best, three power-up slots with pixel timers, a status strip */
  Col ink = cINK(), bg = cBG(); char b[40];
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  fill_rect(0, 0, BOT_W, 30, ink); text_at("FLAPPY PHILLY", 10, 8, 2, bg);
  text_at("SCORE", 18, 42, 1, ink);
  snprintf(b, sizeof b, "%d", st.score); float u = minf(12, 158.f / text_width(b)); text_at(b, 16, 56, u, ink);
  snprintf(b, sizeof b, "BEST %d", BEST[G_FLAPPY]); float bw = text_width(b) * 2 + 28; fill_rrect(16, 152, bw, 26, 13, ink); text_c(b, 16 + bw / 2, 165, 2, bg, NULL);
  static const char *lab[3] = {"2X", "SLOW", "SHIELD"}; static const int kind[3] = {PK_PINK, PK_BLUE, PK_GREEN};
  float act[3] = {st.ff / FF_TIME, st.slow / SLOW_TIME, st.shield ? 1.f : 0.f};
  for (int i = 0; i < 3; i++) {
    float y = 38 + i * 50; bool on = act[i] > 0; Col pc = pk_col(kind[i]);
    if (on) fill_rrect(186, y, 126, 44, 8, ink); else stroke_rrect(187, y + 1, 124, 42, 8, 2, ink);
    if (i == 0 && on) snprintf(b, sizeof b, "%dX", st.mult); else snprintf(b, sizeof b, "%s", lab[i]);
    draw_pickup(kind[i], 208, y + 22, 24, pc, on); text_at(b, 228, y + 9, 2, on ? bg : ink);
    int lit = i == 2 ? (on ? 5 : 0) : (int)ceilf(act[i] * 5);
    for (int k = 0; k < 5; k++) { float x = 228 + k * 15;
      if (on) fill_rrect(x, y + 28, 11, 8, 2, k < lit ? (TH == &THEMES[4] ? bg : pc) : rgb(0x3a3a3a));   /* Game Boy: lit pips go light so they read */ else stroke_rrect(x + .5f, y + 28.5f, 10, 7, 2, 1, ink); }
  }
  const char *msg = "", *sub = "A, B, X OR TAP TO FLAP";
  if (st.mode == M_READY) msg = "TAP TO FLAP";
  else if (st.mode == M_OVER) { msg = crashMsg; sub = "TAP TO REWIND"; }
  else if (st.mode == M_REWIND || wipe_active(&WIPE)) msg = "RESETTING";
  else if (st.noteT > 0) msg = st.note;
  else if (st.ff > 0) { snprintf(b, sizeof b, ">> %dX POINTS", st.mult); msg = b; }
  else if (st.slow > 0) msg = "SLOW-MO";
  else if (st.shield) msg = "SHIELD ON";
  else { snprintf(b, sizeof b, "COLUMN %d", st.cols); msg = b; }
  fill_rect(0, 196, BOT_W, 44, ink);
  if (stqN && st.mode == M_PLAY) {   /* a callout stamps onto the bar: slams in big, settles, holds */
    const Stamp *s = &STQ[0]; float a = s->age, k = a < .09f ? 1.35f - .35f * (a / .09f) : 1, u = minf(2.4f, 260.f / text_width(s->t));
    float w = text_width(s->t) * u + 28, h = 7 * u + 14;
    pen_save(); pen_translate(BOT_W / 2, 218); pen_rotate(-.05f); pen_scale(k, k);
    fill_rrect(-w / 2 - 3, -h / 2 - 3, w + 6, h + 6, h / 2 + 3, bg); fill_rrect(-w / 2, -h / 2, w, h, h / 2, s->bg); text_c(s->t, 0, 0, u, rd(s->fg, s->bg), NULL); pen_restore();
  } else { text_c(msg, BOT_W / 2, 212, minf(2, 300.f / text_width(msg)), bg, NULL); text_c(sub, BOT_W / 2, 230, 1, bg, NULL); }
}
/* browser, one screen: the score floats over the play area; power-ups top right; messages along the bottom */
static bool hud_one(bool draw) {
  if (story()) return false;
  if (!draw) return true;
  Col ink = cINK(), bg = cBG(); char b[48];
  fill_rrect(20, 20, 60, 60, 16, ink); fill_rect(38, 34, 8, 32, bg); fill_rect(54, 34, 8, 32, bg);   /* pause */
  snprintf(b, sizeof b, "%d", st.score); text_c(b, VW / 2, 58, 7, bg, &ink);
  snprintf(b, sizeof b, "BEST %d", BEST[G_FLAPPY]); text_c(b, VW / 2, 112, 2, bg, &ink);
  static const int kind[3] = {PK_PINK, PK_BLUE, PK_GREEN};
  float act[3] = {st.ff / FF_TIME, st.slow / SLOW_TIME, st.shield ? 1.f : 0.f}; int n = 0;
  for (int i = 0; i < 3; i++) { if (act[i] <= 0) continue; float x = VW - 62 - n++ * 92; Col pc = pk_col(kind[i]);
    fill_rrect(x - 40, 20, 80, 80, 20, ink); draw_pickup(kind[i], x, 50, 30, pc, true);
    int lit = i == 2 ? 5 : (int)ceilf(act[i] * 5); for (int k = 0; k < 5; k++) fill_rrect(x - 30 + k * 12.5f, 80, 10, 8, 2, k < lit ? pc : rgb(0x3a3a3a)); }
  const char *msg = "";
  if (st.mode == M_READY) msg = "TAP, CLICK OR SPACE TO FLAP";
  else if (st.mode == M_OVER) msg = crashMsg;
  else if (st.mode == M_REWIND || wipe_active(&WIPE)) msg = "RESETTING";
  else if (st.noteT > 0) msg = st.note;
  else if (st.ff > 0) { snprintf(b, sizeof b, ">> %dX POINTS", st.mult); msg = b; }
  else if (st.slow > 0) msg = "SLOW-MO";
  if (stqN && st.mode == M_PLAY) {   /* callouts stamp in along the bottom, same as the 3DS status bar */
    const Stamp *s = &STQ[0]; float a = s->age, k = a < .09f ? 1.35f - .35f * (a / .09f) : 1, u = minf(5, 640.f / text_width(s->t));
    float w = text_width(s->t) * u + 48, h = 7 * u + 26;
    pen_save(); pen_translate(VW / 2, 545); pen_rotate(-.05f); pen_scale(k, k);
    fill_rrect(-w / 2 - 6, -h / 2 - 6, w + 12, h + 12, h / 2 + 6, bg); fill_rrect(-w / 2, -h / 2, w, h, h / 2, s->bg); text_c(s->t, 0, 0, u, rd(s->fg, s->bg), NULL); pen_restore();
  } else if (msg[0]) text_c(msg, VW / 2, 548, minf(4, 880.f / text_width(msg)), bg, &ink);
  return true;
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || story(); }
static void camera(float t, float *yaw, float *pitch) { (void)t; (void)pitch; (void)yaw; }

static int score_(void) { return st.score; }
static bool over_(void) { return !story() && st.mode == M_OVER; }
#include "flappy_story.h"
/* the genre games: Flappy's engine with the story engine driving it */
static void gstart(int g) { reset(); WIPE.t = -1; genre_start(g); }
static void st_shoot(void) { gstart(GN_SHOOTER); } static void st_rhythm(void) { gstart(GN_RHYTHM); } static void st_quest(void) { gstart(GN_QUEST); }
static void st_dates(void) { gstart(GN_DATES); } static void st_text(void) { gstart(GN_TEXT); }
static int g_score(void) { return SY.score; }
static bool g_over(void) { return SY.over; }
static bool g_running(void) { return !SY.over; }
const GameDef GAME_SHOOT = {"PHILLY SHOOTER", G_SHOOT, st_shoot, update, draw_top, draw_bottom, shake, camera, g_running, g_score, g_over};
const GameDef GAME_RHYTHMG = {"PHILLY RHYTHM", G_RHYTHMG, st_rhythm, update, draw_top, draw_bottom, shake, camera, g_running, g_score, g_over};
const GameDef GAME_QUEST = {"PHILLY QUEST", G_QUEST, st_quest, update, draw_top, draw_bottom, shake, camera, g_running, g_score, g_over};
const GameDef GAME_DATES = {"PHILLY DATES", G_DATES, st_dates, update, draw_top, draw_bottom, shake, camera, g_running, g_score, g_over};
const GameDef GAME_ADVENT = {"PHILLY ADVENTURE", G_ADVENT, st_text, update, draw_top, draw_bottom, shake, camera, g_running, g_score, g_over};
const GameDef GAME_FLAPPY = {"FLAPPY PHILLY", G_FLAPPY, start, update, draw_top, draw_bottom, shake, camera, running, score_, over_, hud_one};
