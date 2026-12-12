/* One-screen compositor for the browser build (also used by the PC harness to test it).
   Draws a whole frame into ONE image of 1200 x 720 pixels:
     LAYOUT_ONE:   the top scene fills the image; the "bottom" batch is a flat overlay in the same 1000 x 600 game units.
     LAYOUT_SPLIT: a screen not redesigned yet: the top scene on the left, the old touch screen on the right. */
#pragma once
#include "../source/app.h"

#define CW 1200
#define CH 720
#define CU (CW / VW)              /* pixels per game unit */
/* the split layout: where each pane goes */
#define SP_TX 20
#define SP_TY 138
#define SP_TW 760
#define SP_TH 456
#define SP_BX 800
#define SP_BY 216
#define SP_BS 1.2f               /* the touch screen's scale */

typedef struct { int w, h; uint32_t *px; } Img;   /* pixels are 0xAABBGGRR (canvas byte order) */
typedef struct { int x0, y0, x1, y1; } Clip;

static inline uint32_t cv_col(float r, float g, float b) {
  return 0xFF000000u | (uint32_t)(clampf(b, 0, 1) * 255) << 16 | (uint32_t)(clampf(g, 0, 1) * 255) << 8 | (uint32_t)(clampf(r, 0, 1) * 255);
}
static inline uint32_t cv_hex(uint32_t h) { return cv_col((h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f); }
static void cv_fill(Img *m, Clip c, uint32_t col) { for (int y = c.y0; y < c.y1; y++) for (int x = c.x0; x < c.x1; x++) m->px[y * m->w + x] = col; }

static void cv_tri(Img *m, Clip c, const float sx[3], const float sy[3], uint32_t col) {
  float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sy[1] - sy[0]) * (sx[2] - sx[0]);
  if (fabsf(area) < 1e-9f) return;
  int x0 = (int)fmaxf(c.x0, floorf(fminf(sx[0], fminf(sx[1], sx[2])))), x1 = (int)fminf(c.x1 - 1, ceilf(fmaxf(sx[0], fmaxf(sx[1], sx[2]))));
  int y0 = (int)fmaxf(c.y0, floorf(fminf(sy[0], fminf(sy[1], sy[2])))), y1 = (int)fminf(c.y1 - 1, ceilf(fmaxf(sy[0], fmaxf(sy[1], sy[2]))));
  if (x0 > x1 || y0 > y1) return;
  float ia = 1 / area, A0 = (sy[1] - sy[2]) * ia, A1 = (sy[2] - sy[0]) * ia;
  for (int y = y0; y <= y1; y++) {
    float px = x0 + .5f, py = y + .5f;
    float w0 = ((sx[1] - px) * (sy[2] - py) - (sy[1] - py) * (sx[2] - px)) * ia;
    float w1 = ((sx[2] - px) * (sy[0] - py) - (sy[2] - py) * (sx[0] - px)) * ia;
    uint32_t *row = m->px + y * m->w;
    for (int x = x0; x <= x1; x++, w0 += A0, w1 += A1) if (w0 >= 0 && w1 >= 0 && 1 - w0 - w1 >= 0) row[x] = col;
  }
}
/* the 3D top scene, with the same camera as the 3DS, into a rectangle */
static void cv_top(Img *m, const Frame *f, Clip c) {
  float fy = 1.f / .3f, asp = TOP_W / (float)TOP_H, W = c.x1 - c.x0, H = c.y1 - c.y0;
  float cyw = cosf(f->yaw), syw = sinf(f->yaw), cp = cosf(f->pitch), spi = sinf(f->pitch);
  for (int t = 0; t + 2 < f->top.n; t += 3) {
    float sx[3], sy[3]; bool ok = true;
    for (int k = 0; k < 3; k++) {
      const Vtx *v = &f->top.v[t + k];
      float x = v->x * cyw + v->z * syw, z = -v->x * syw + v->z * cyw, y = v->y;
      float y2 = y * cp - z * spi, z2 = y * spi + z * cp;
      x += f->shx; y2 += f->shy; z2 -= CAM_D;
      if (z2 > -.05f) { ok = false; break; }
      float w = -z2, nx = x * fy / asp / w, ny = y2 * fy / w;
      sx[k] = c.x0 + (nx * .5f + .5f) * W; sy[k] = c.y0 + (.5f - ny * .5f) * H;
    }
    const Vtx *v = &f->top.v[t];
    if (ok) cv_tri(m, c, sx, sy, cv_col(v->r, v->g, v->b));
  }
}
/* a flat batch (overlay units, or touch-screen pixels) scaled into place */
static void cv_flat(Img *m, const Batch *b, float s, float ox, float oy, Clip c) {
  for (int t = 0; t + 2 < b->n; t += 3) {
    float sx[3], sy[3];
    for (int k = 0; k < 3; k++) { sx[k] = ox + b->v[t + k].x * s; sy[k] = oy + b->v[t + k].y * s; }
    const Vtx *v = &b->v[t]; cv_tri(m, c, sx, sy, cv_col(v->r, v->g, v->b));
  }
}
static void compose(Img *m, const Frame *f) {
  Clip all = {0, 0, CW, CH};
  if (f->layout == LAYOUT_ONE) {
    cv_fill(m, all, cv_hex(f->clearTop)); cv_top(m, f, all); cv_flat(m, &f->bot, CU, 0, 0, all);
  } else {
    uint32_t bg = cv_hex(f->clearTop), dark = cv_hex(0x000000);
    cv_fill(m, all, bg);
    Clip tc = {SP_TX - 6, SP_TY - 6, SP_TX + SP_TW + 6, SP_TY + SP_TH + 6}; cv_fill(m, tc, dark);
    Clip t = {SP_TX, SP_TY, SP_TX + SP_TW, SP_TY + SP_TH}; cv_fill(m, t, bg); cv_top(m, f, t);
    Clip bc = {SP_BX - 6, SP_BY - 6, SP_BX + (int)(BOT_W * SP_BS) + 6, SP_BY + (int)(BOT_H * SP_BS) + 6}; cv_fill(m, bc, dark);
    Clip b = {SP_BX, SP_BY, SP_BX + (int)(BOT_W * SP_BS), SP_BY + (int)(BOT_H * SP_BS)}; cv_fill(m, b, cv_hex(f->clearBot));
    cv_flat(m, &f->bot, SP_BS, SP_BX, SP_BY, b);
  }
}
/* where a click on the canvas lands, for the layout shown last frame. u, v are 0..1 across the canvas. */
static bool map_touch(int layout, float u, float v, int *tx, int *ty) {
  if (layout == LAYOUT_ONE) { *tx = (int)(u * VW); *ty = (int)(v * VH); return true; }
  float px = u * CW, py = v * CH;
  float bx = (px - SP_BX) / SP_BS, by = (py - SP_BY) / SP_BS;
  if (bx < 0 || by < 0 || bx >= BOT_W || by >= BOT_H) return false;
  *tx = (int)bx; *ty = (int)by; return true;
}
