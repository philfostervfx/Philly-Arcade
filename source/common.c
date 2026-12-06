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
  for (int i = 0; i < p->n; i++) {
    const Spark *s = &p->s[i]; float life = 1 - s->age / s->life, k = s->size * life / 100;
    pen_depth(Z_SPARK + (i % 7) * .03f, .1f * life + .02f);
    int style = SET[S_TRAIL]; Col c = style == 1 ? (i % 3 ? cPINK() : cINK()) : s->col; float sz = s->size * life;
    switch (style) {
      case 2: shape(&MESH_X, s->x, s->y, sz * .7f, 0, c, false, 0); break;
      case 3: pen_save(); pen_translate(s->x, s->y); fill_rrect(-sz * .32f, -sz * .32f, sz * .64f, sz * .64f, sz * .14f, c); pen_restore(); break;
      case 4: shape(&MESH_TRI, s->x, s->y, sz * .75f, atan2f(s->vy, s->vx), c, false, 0); break;   /* triangles point where they fly */
      case 5: shape(&MESH_BOLT, s->x, s->y, sz * .8f, 0, c, false, 0); break;
      default: pen_save(); pen_translate(s->x, s->y); pen_rotate(s->ang); pen_scale(k, k); pen_translate(-50, -52); fill_mesh(&MESH_STAR, c); pen_restore();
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
    pen_save(); pen_translate(x, y); pen_scale(s * u, s * u); text_c(o->text, 0, 0, 1, o->col, o->hasBg ? &o->bg : NULL); pen_restore();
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
