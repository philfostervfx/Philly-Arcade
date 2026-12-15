#include "common.h"

/* ---------------- grid wipe ---------------- */
void wipe_start(Wipe *w) { w->t = 0; w->done = false; }
bool wipe_active(const Wipe *w) { return w->t >= 0; }
bool wipe_step(Wipe *w, float dt) {
  if (w->t < 0) return false;
  w->t += dt; bool fire = false;
  if (!w->done && w->t >= WIPE_FILL + WIPE_HOLD / 2) { w->done = true; fire = true; }
  if (w->t >= WIPE_FILL + WIPE_HOLD + WIPE_CLEAR) w->t = -1;
  return fire;
}
static float hash2(int a, int b) { float v = sinf(a * 127.1f + b * 311.7f) * 43758.5453f; return v - floorf(v); }
void wipe_draw(const Wipe *w, float cell, float pad, float r, float ox, float oy) {
  if (w->t < 0) return;
  float s = cell - pad, sx = fmodf(fmodf(ox, cell) + cell, cell) - cell, sy = fmodf(fmodf(oy, cell) + cell, cell) - cell;
  float f = minf(1, w->t / WIPE_FILL), c = maxf(0, (w->t - WIPE_FILL - WIPE_HOLD) / WIPE_CLEAR);
  Col bg = cBG(), ink = cINK();
  for (float x = sx; x < VW; x += cell) {
    if (x + pad / 2 < 0 || x + pad / 2 + s > VW) continue;
    int i = (int)lroundf((x - ox) / cell);
    for (float y = sy; y < VH; y += cell) {
      if (y + pad / 2 < 0 || y + pad / 2 + s > VH) continue;
      int style = SET[S_WIPE]; float h = hash2(i, (int)lroundf((y - oy) / cell));
      /* when this cell covers: pixels = left to right with a scatter; triangles = a straight sweep; X cut = random; shutter = top to bottom */
      float o = style == 1 ? (x / VW) * .9f + (fmodf(y / cell, 2) < 1 ? 0 : .05f) : style == 2 ? h : style == 3 ? (y / VH) * .95f : (x / VW) * .72f + h * .28f;
      if (f <= o * .999f || c > o) continue;
      pen_depth(Z_WIPE - CUBE, 0); fill_rect(x - 1, y - 1, cell + 2, cell + 2, bg);    /* a covered cell hides whatever is under it */
      pen_depth(Z_WIPE, CUBE * .9f);
      if (style == 1) shape(&MESH_TRI, x + cell / 2, y + cell / 2, s * .95f, 0, ink, false, 0);
      else if (style == 2) shape(&MESH_X, x + cell / 2, y + cell / 2, s * .95f, 0, ink, false, 0);
      else if (style == 3) fill_rect(x - 1, y + pad / 2, cell + 2, s, ink);
      else fill_rrect(x + pad / 2, y + pad / 2, s, s, r, ink);
    }
  }
}

/* ---------------- sparks ---------------- */
Col burst_col(void) { int k = irand(5); return k == 4 ? cINK() : (k % 2 ? cBLUE() : cPINK()); }
void sparks_clear(Sparks *p) { p->n = 0; }
void sparks_add(Sparks *p, float x, float y, float vx, float vy, float size, float life) {
  if (p->n >= MAX_SPARKS) return;
  Spark *s = &p->s[p->n++]; s->x = x; s->y = y; s->vx = vx; s->vy = vy; s->ang = frand() * 6; s->spin = (frand() - .5f) * 16;
  s->size = size; s->age = 0; s->life = life; s->col = burst_col(); s->grav = 1;
}
void burst(Sparks *p, float x, float y, int n, float sp0, float sp1, float life, float size0) {
  for (int i = 0; i < n; i++) { float a = frand() * (float)M_PI * 2, sp = sp0 + frand() * sp1;
    sparks_add(p, x, y, cosf(a) * sp, sinf(a) * sp - 120, size0 + frand() * 24, life + frand() * .4f); }
}
void sparks_step(Sparks *p, float dt, float grav) {
  int k = 0;
  for (int i = 0; i < p->n; i++) {
    Spark *s = &p->s[i]; s->age += dt; s->x += s->vx * dt; s->y += s->vy * dt; s->vy += 500 * grav * dt; s->ang += s->spin * dt;
    if (s->age < s->life) p->s[k++] = *s;
  }
  p->n = k;
}
void sparks_draw(const Sparks *p) {
  if (SET[S_TRAIL] == 6) return;   /* NONE */
  for (int i = 0; i < p->n; i++) {
    const Spark *s = &p->s[i]; float life = 1 - s->age / s->life, k = s->size * life / 100;
    pen_depth(Z_SPARK + (i % 7) * .03f, .1f * life + .02f);
    int style = SET[S_TRAIL]; Col c = style == 1 ? (i % 3 ? cPINK() : cINK()) : s->col; float sz = s->size * life; (void)k;
    /* every shape moves the same way: flies out, spins, shrinks away */
    switch (style) {
      case 2: shape(&MESH_X, s->x, s->y, sz * .8f, s->ang, c, false, 0); break;
      case 3: pen_save(); pen_translate(s->x, s->y); pen_rotate(s->ang); fill_rrect(-sz * .36f, -sz * .36f, sz * .72f, sz * .72f, sz * .16f, c); pen_restore(); break;
      case 4: shape(&MESH_TRI, s->x, s->y, sz * .8f, s->ang, c, false, 0); break;
      case 5: shape(&MESH_BOLT, s->x, s->y, sz * .8f, s->ang, c, false, 0); break;
      case 7: { static const Mesh *M[4] = {&MESH_STAR, &MESH_X, &MESH_TRI, &MESH_BOLT}; Col cc[3] = {cPINK(), cBLUE(), cINK()}; shape(M[i % 4], s->x, s->y, sz * .8f, s->ang, cc[i % 3], false, 0); break; }
      default: shape(&MESH_STAR, s->x, s->y, sz * .8f, s->ang, c, false, 0); break;
    }
  }
}

/* ---------------- callouts ---------------- */
void pops_clear(Pops *p) { p->n = 0; }
void pops_add(Pops *p, const char *text, float x, float y, Col col, const Col *bg, float px, float delay) {
  if (!SET[S_CALLOUTS]) return;
  for (int i = 0; i < p->n; i++) p->p[i].age = maxf(p->p[i].age, p->p[i].life * .8f);   /* older callouts get out of the way */
  if (p->n >= MAX_POPS) { memmove(p->p, p->p + 1, sizeof(Pop) * (MAX_POPS - 1)); p->n--; }
  Pop *o = &p->p[p->n++]; snprintf(o->text, sizeof o->text, "%s", text);
  o->x = x; o->y = y; o->col = col; o->hasBg = bg != NULL; if (bg) o->bg = *bg; o->px = px * 1.3f; o->age = -delay; o->life = 1.2f;
}
void pops_step(Pops *p, float dt, float drift) {
  int k = 0;
  for (int i = 0; i < p->n; i++) { Pop *o = &p->p[i]; o->age += dt; if (o->age > 0) o->x -= drift * dt; if (o->age < o->life) p->p[k++] = *o; }
  p->n = k;
}
void pops_draw(const Pops *p) {
  for (int i = 0; i < p->n; i++) {
    const Pop *o = &p->p[i]; if (o->age < 0) continue;
    float k = o->age / o->life, W = (float)text_width(o->text), pad = o->hasBg ? 2.f : 0.f;
    float s = o->age < .08f ? .5f + o->age / .08f * .65f : maxf(1, 1.15f - (o->age - .08f) * 2), u = minf(o->px, (VW - 30) / (W + pad * 2) / s);
    float half = (W / 2 + pad) * u * s, hh = (3.5f + pad) * u * s;
    float x = clampf(o->x, half + 8, VW - half - 8), y = clampf(o->y - k * 50, hh + 8, VH - hh - 8);
    pen_depth(Z_POP + i * .02f, .12f);
    pen_save(); pen_translate(x, y); pen_scale(s * u, s * u); text_c(o->text, 0, 0, 1, o->hasBg ? o->col : rd(o->col, cBG()), o->hasBg ? &o->bg : NULL); pen_restore();
  }
}

void pixel_cube(float x, float y, float s, float r, Col c, bool outline) {
  if (outline) stroke_rrect(x + 1.5f, y + 1.5f, s - 3, s - 3, r - 1, 3, c);
  else fill_rrect(x, y, s, s, r, c);
}

const char *pick_line(const char *const *list, int n, const char *last) {
  const char *m; int guard = 0; do m = list[irand(n)]; while (m == last && n > 1 && guard++ < 20); return m;
}

/* ---------------- bottom-screen HUD ---------------- */
void hud_frame(const char *title) {
  fill_rect(0, 0, BOT_W, BOT_H, cBG());
  text_at(title, 10, 11, 2, cINK());
}
void hud_score(int score, int best) {
  char b[32]; snprintf(b, sizeof b, "%d", score);
  text_c(b, BOT_W / 2, 64, 6, cINK(), NULL);
  snprintf(b, sizeof b, "BEST %d", best); text_c(b, BOT_W / 2, 101, 2, cINK(), NULL);
}
void hud_message(const char *msg, const char *sub) {
  if (msg && *msg) { Col bg = cINK(); float u = minf(2, 296.f / (text_width(msg) + 4)); text_c(msg, BOT_W / 2, 132, u, cBG(), &bg); }
  if (sub && *sub) { float u = minf(2, 300.f / text_width(sub)); text_c(sub, BOT_W / 2, 156, u, cINK(), NULL); }
}
void hud_hint(const char *s) { float u = minf(1, 308.f / text_width(s)); text_c(s, BOT_W / 2, 229, u, cINK(), NULL); }

/* ---------------- shared by the newer games ---------------- */
Col pk_col(int k) { return k == PK_PINK ? rgb(C_PINK) : k == PK_BLUE ? rgb(C_BLUE) : k == PK_GREEN ? rgb(C_GREEN) : rgb(C_RED); }
Col tint(float a) { Col b = cBG(), k = cINK(); Col c = {lerpf(b.r, k.r, a), lerpf(b.g, k.g, a), lerpf(b.b, k.b, a)}; return c; }
void score_card(const char *title, int score, int best, const char *status, const char *hint) {
  Col ink = cINK(), bg = cBG(); char b[32];
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 30, ink); text_at(title, 10, 8, 2, bg);
  text_at("SCORE", 18, 40, 1, ink); snprintf(b, sizeof b, "%d", score); text_at(b, 16, 54, minf(11, 290.f / text_width(b)), ink);
  snprintf(b, sizeof b, "BEST %d", best); float w = text_width(b) * 2 + 28; fill_rrect(16, 140, w, 26, 13, ink); text_c(b, 16 + w / 2, 153, 2, bg, NULL);
  fill_rect(0, 180, BOT_W, 60, ink);
  if (status && *status) text_c(status, BOT_W / 2, 200, minf(3, 300.f / text_width(status)), bg, NULL);
  if (hint && *hint) text_c(hint, BOT_W / 2, 226, minf(1, 308.f / text_width(hint)), bg, NULL);
}
static void round_btn(float x, float y, const char *l, Col c, Col t) { fill_circle(x, y, 8, c); text_c(l, x, y, 1, t, NULL); }
void footer(const char *a, const char *b) {
  Col ink = cINK(), bg = cBG(); bool sw = SET[S_SWAP];
  fill_rect(0, 216, BOT_W, 24, ink);
  if (b && *b) { round_btn(18, 228, sw ? "A" : "B", bg, on(bg)); text_at(b, 30, 225, 1, bg); }
  if (a && *a) { float ax = BOT_W - 18 - text_width(a); round_btn(ax - 12, 228, sw ? "B" : "A", rd(cPINK(), ink), on(rd(cPINK(), ink))); text_at(a, ax, 225, 1, bg); }
}
int footer_hit(const Input *in) {
  if (!in->touchDown || in->ty < 212) return 0;
  return in->tx < 150 ? 1 : 2;
}
void game_icon(int g, float x, float y, float s, Col fg) {
  float u = s / 4;
  switch (g) {
  case G_FLAPPY: shape(&MESH_TRI, x, y, s * .7f, -.25f, fg, false, 0); break;
  case G_STACK: for (int k = 0; k < 3; k++) fill_rrect(x - s * .4f + (k == 1 ? u * .4f : 0), y + s * .25f - k * u * 1.1f - u / 2, s * .8f - (k == 2 ? u : 0), u, u * .25f, fg); break;
  case G_SWEEP: { for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) if (r * 3 + c != 4) fill_rrect(x - 1.5f * u + c * u + 1, y - 1.5f * u + r * u + 1, u - 2, u - 2, u * .25f, fg);
    shape(&MESH_X, x, y, u * .9f, 0, fg, false, 0); } break;
  case G_SNAKE: { static const int p[5][2] = {{-1, 1}, {0, 1}, {0, 0}, {0, -1}, {1, -1}}; for (int k = 0; k < 5; k++) fill_rrect(x + p[k][0] * u - u / 2 + 1, y + p[k][1] * u - u / 2 + 1, u - 2, u - 2, u * .25f, fg); } break;
  case G_PONG: fill_rrect(x - s * .45f, y - s * .3f, u * .6f, s * .5f, u * .2f, fg); fill_rrect(x + s * .45f - u * .6f, y - s * .15f, u * .6f, s * .5f, u * .2f, fg); shape(&MESH_STAR, x, y, u * 1.1f, 0, fg, false, 0); break;
  case G_ASTRO: shape(&MESH_STAR, x + u * .6f, y - u * .5f, s * .5f, .4f, fg, false, 0); shape(&MESH_TRI, x - u, y + u, u * 1.2f, -.7f, fg, false, 0); break;
  case G_BLOCKS: { static const int p[4][2] = {{-1, 0}, {0, 0}, {1, 0}, {0, -1}}; for (int k = 0; k < 4; k++) fill_rrect(x + p[k][0] * u - u / 2 + 1, y + p[k][1] * u + 1, u - 2, u - 2, u * .25f, fg); } break;
  case G_RUNNER: shape(&MESH_STAR, x - u * .6f, y - u * .6f, u * 1.6f, -.4f, fg, false, 0); shape(&MESH_X, x + u, y + u * .7f, u * 1.1f, 0, fg, false, 0); fill_rect(x - s * .45f, y + u * 1.4f, s * .9f, u * .35f, fg); break;
  case G_BRICK: for (int k = 0; k < 6; k++) fill_rrect(x - u * 1.8f + (k % 3) * u * 1.25f, y - u * 1.6f + (k / 3) * u * .75f, u * 1.1f, u * .6f, u * .2f, fg);
    fill_rrect(x - u, y + u * 1.4f, u * 2, u * .4f, u * .2f, fg); fill_circle(x + u * .4f, y + u * .6f, u * .35f, fg); break;
  case G_MAZE: { float mx0 = x - u * .6f, r = u * 1.2f; for (int k = 0; k < 10; k++) { float a0 = .6f + k * ((float)M_PI * 2 - 1.2f) / 10, a1 = a0 + ((float)M_PI * 2 - 1.2f) / 10;
      fill_tri3(mx0, y, mx0 + cosf(a0) * r, y + sinf(a0) * r, mx0 + cosf(a1) * r, y + sinf(a1) * r, fg); }
    for (int k = 0; k < 2; k++) fill_rrect(x + u * .9f + k * u * .8f, y - u * .2f, u * .4f, u * .4f, u * .1f, fg); } break;
  case G_CROSS: for (int k = 0; k < 3; k++) fill_rrect(x - u * 1.8f, y - u * 1.4f + k * u * 1.1f, u * 3.6f, u * .25f, u * .1f, fg);
    fill_rrect(x - u * .2f, y - u * .9f, u * 1.4f, u * .65f, u * .2f, fg); shape(&MESH_TRI, x - u * .9f, y + u * 1.1f, u * 1.2f, -(float)M_PI / 2, fg, false, 0); break;
  case G_CYCLE: fill_rect(x - u * 1.8f, y + u * .6f, u * 2.2f, u * .45f, fg); fill_rect(x + u * .2f, y - u * 1.4f, u * .45f, u * 2.45f, fg);
    fill_rrect(x + u * .05f, y - u * 1.8f, u * .75f, u * .75f, u * .2f, fg); break;
  case G_PINBALL: fill_circle(x, y - u * .8f, u * .7f, fg); fill_tri3(x - u * 1.8f, y + u * .9f, x - u * .3f, y + u * 1.6f, x - u * 1.8f, y + u * 1.3f, fg);
    fill_tri3(x + u * 1.8f, y + u * .9f, x + u * .3f, y + u * 1.6f, x + u * 1.8f, y + u * 1.3f, fg); break;
  case G_POP: for (int k = 0; k < 3; k++) fill_circle(x - u * .9f + k * u * .9f, y - u * .7f, u * .42f, fg); fill_circle(x - u * .45f, y + u * .05f, u * .42f, fg); fill_circle(x + u * .45f, y + u * .05f, u * .42f, fg);
    fill_circle(x, y + u * 1.4f, u * .42f, fg); break;
  case G_SIMON: for (int k = 0; k < 4; k++) fill_rrect(x - u * 1.5f + (k % 2) * u * 1.6f, y - u * 1.5f + (k / 2) * u * 1.6f, u * 1.4f, u * 1.4f, u * .35f, fg); break;
  case G_SHOOT: shape(&MESH_TRI, x - u, y, u * 1.8f, 0, fg, false, 0); for (int k = 0; k < 3; k++) fill_rrect(x + u * .3f + k * u * .8f, y - u * .2f, u * .5f, u * .4f, u * .15f, fg); break;
  case G_RHYTHMG: stroke_rrect(x - u * 1.6f, y - u * 1.6f, u * 3.2f, u * 3.2f, u * 1.6f, u * .35f, fg); shape(&MESH_STAR, x, y, u * 1.6f, 0, fg, false, 0); break;
  case G_QUEST: shape(&MESH_STAR, x - u * .8f, y + u * .4f, u * 1.8f, 0, fg, false, 0); fill_rect(x + u * .6f, y - u * 1.8f, u * .35f, u * 2.6f, fg); fill_rect(x + u * .2f, y + u * .2f, u * 1.15f, u * .3f, fg); break;
  case G_DATES: fill_circle(x - u * .6f, y - u * .4f, u * .9f, fg); fill_circle(x + u * .6f, y - u * .4f, u * .9f, fg); shape(&MESH_TRI, x, y + u * .5f, u * 2, (float)M_PI / 2, fg, false, 0); break;
  default: text_c(">_", x, y, s / 14, fg, NULL); break;
  }
}
