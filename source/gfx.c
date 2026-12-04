#include "gfx.h"

uint32_t rng_state = 0x9E3779B9u;

const Theme THEMES[] = {
  {"YELLOW", 0xFFF000, 0x000000, 0xFF0098, 0x00C9FF, 0xFFFFFF},
  {"NIGHT",  0x000000, 0xFFF000, 0xFF0098, 0x00C9FF, 0xFFFFFF},
  {"PINK",   0xFF0098, 0x000000, 0xFFF000, 0x00C9FF, 0xFFFFFF},
  {"CYAN",   0x00C9FF, 0x000000, 0xFF0098, 0xFFF000, 0xFFFFFF},
  {"GAMEBOY",0x9BBC0F, 0x0F380F, 0x306230, 0x8BAC0F, 0xE0F8D0},
  {"PAPER",  0xFFFFFF, 0x000000, 0xFF0098, 0x00C9FF, 0xFFF000},
};
const int THEME_COUNT = sizeof(THEMES) / sizeof(THEMES[0]);
const Theme *TH = &THEMES[0];
Col cBG(void) { return rgb(TH->bg); }
Col cINK(void) { return rgb(TH->ink); }
Col cPINK(void) { return rgb(TH->pink); }
Col cBLUE(void) { return rgb(TH->blue); }
Col cPAPER(void) { return rgb(TH->paper); }

/* ---------------- brand shapes ---------------- */
static const char *P_X = "M18.1 0.5L0.9 17.5L0.3 18.5L0.1 19.2L0.1 20.9L0.8 22.4L25.2 47.0L26.0 48.6L26.0 50.7L25.2 52.3L1.1 76.5L0.6 77.5L0.4 78.4L0.5 79.7L1.0 81.0L18.1 98.3L19.4 98.9L20.9 99.1L22.1 98.8L23.0 98.3L47.1 74.3L48.8 73.4L50.8 73.4L51.7 73.8L52.6 74.4L77.1 98.9L77.9 99.5L79.2 99.9L80.5 99.9L81.9 99.4L84.0 97.5L99.2 82.0L99.9 80.3L99.9 78.7L99.2 77.2L74.2 52.0L73.5 50.5L73.5 48.8L74.3 47.2L98.3 23.1L98.9 21.9L99.2 21.2L99.2 19.7L98.7 18.5L81.6 1.2L80.3 0.5L78.4 0.3L77.4 0.6L76.3 1.3L51.8 24.9L50.5 25.6L48.7 25.6L46.9 24.8L22.5 0.8L21.8 0.3L20.7 0.0L19.5 0.0Z";
static const char *P_TRI = "M5.5 0.0L3.5 0.5L2.3 1.3L0.7 3.1L0.0 5.1L0.0 94.9L0.8 97.0L1.4 97.9L2.4 98.8L4.5 99.8L7.0 100.0L8.4 99.6L85.3 55.3L87.0 53.8L87.5 52.9L88.1 51.4L88.2 49.9L88.1 48.6L87.4 46.8L86.8 46.1L85.4 44.8L9.4 0.9L7.2 0.1Z";
static const char *P_STAR = "M48.0 0.3L46.3 1.3L45.0 2.9L32.8 30.3L3.1 37.1L2.0 37.8L1.3 38.5L0.5 39.9L0.0 41.5L0.0 42.8L0.3 44.0L1.2 45.6L2.8 47.2L21.0 64.5L20.1 87.5L20.5 89.9L21.2 91.1L22.4 92.3L24.4 93.2L26.3 93.3L52.5 85.0L79.9 99.7L80.9 100.0L82.2 100.0L83.4 99.7L85.5 98.5L86.5 97.2L87.1 95.5L87.2 93.7L81.8 65.9L99.2 45.8L99.7 45.0L100.0 43.8L100.0 42.3L99.6 40.9L98.6 39.2L97.5 38.2L96.4 37.7L69.0 29.4L54.4 2.1L53.2 1.0L51.7 0.2L50.7 0.0L49.2 0.0Z";
/* a chunky lightning bolt, 64 x 100 */
static const char *P_BOLT = "M40 0L4 56L28 56L18 100L60 38L36 38L52 0Z";

Mesh MESH_STAR, MESH_X, MESH_TRI, MESH_BOLT;

static float tri_cross(const float *a, const float *b, const float *c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); }
static float poly_area(const float *p, int n) { float s = 0; for (int i = 0; i < n; i++) { int j = (i + 1) % n; s += p[i * 2] * p[j * 2 + 1] - p[j * 2] * p[i * 2 + 1]; } return s * .5f; }

/* ear clipping: simple polygons only (all the brand shapes are) */
static int earclip(const float *p, int n, uint16_t *out) {
  int idx[512], m = n, nt = 0; for (int i = 0; i < n; i++) idx[i] = i;
  float sg = poly_area(p, n) > 0 ? 1.f : -1.f;
  int guard = 0;
  while (m > 3 && guard++ < 100000) {
    bool found = false;
    for (int i = 0; i < m && !found; i++) {
      int i0 = idx[(i + m - 1) % m], i1 = idx[i], i2 = idx[(i + 1) % m];
      const float *a = p + i0 * 2, *b = p + i1 * 2, *c = p + i2 * 2;
      if (tri_cross(a, b, c) * sg <= 1e-7f) continue;
      bool inside = false;
      for (int k = 0; k < m && !inside; k++) {
        int j = idx[k]; if (j == i0 || j == i1 || j == i2) continue;
        const float *q = p + j * 2;
        float d0 = tri_cross(a, b, q) * sg, d1 = tri_cross(b, c, q) * sg, d2 = tri_cross(c, a, q) * sg;
        if (d0 > 0 && d1 > 0 && d2 > 0) inside = true;
      }
      if (inside) continue;
      out[nt * 3] = i0; out[nt * 3 + 1] = i1; out[nt * 3 + 2] = i2; nt++;
      for (int k = i; k < m - 1; k++) idx[k] = idx[k + 1];
      m--; found = true;
    }
    if (!found) { out[nt * 3] = idx[m - 1]; out[nt * 3 + 1] = idx[0]; out[nt * 3 + 2] = idx[1]; nt++; for (int k = 0; k < m - 1; k++) idx[k] = idx[k + 1]; m--; }
  }
  if (m == 3) { out[nt * 3] = idx[0]; out[nt * 3 + 1] = idx[1]; out[nt * 3 + 2] = idx[2]; nt++; }
  return nt;
}

static void mesh_from_path(Mesh *m, const char *d, float w, float h) {
  float pts[1024]; int n = 0; const char *s = d;
  while (*s) {
    if (*s == 'M' || *s == 'L') {
      s++; float x = strtof(s, (char **)&s), y = strtof(s, (char **)&s);
      if (n && fabsf(pts[n * 2 - 2] - x) < .01f && fabsf(pts[n * 2 - 1] - y) < .01f) continue;
      pts[n * 2] = x; pts[n * 2 + 1] = y; n++;
    } else s++;
  }
  if (n > 2 && fabsf(pts[0] - pts[n * 2 - 2]) < .01f && fabsf(pts[1] - pts[n * 2 - 1]) < .01f) n--;
  m->n = n; m->pt = malloc(sizeof(float) * n * 2); memcpy(m->pt, pts, sizeof(float) * n * 2);
  m->tri = malloc(sizeof(uint16_t) * 3 * n); m->nt = earclip(m->pt, n, m->tri); m->w = w; m->h = h;
}

/* ---------------- the pen ---------------- */
typedef struct { float a, b, c, d, e, f, z, depth; } PenState;
static PenState P, stack[24]; static int sp = 0;
static Batch *B; static bool is3d;

void pen_begin(Batch *b, bool three) { B = b; is3d = three; sp = 0; pen_identity(); P.z = 0; P.depth = 0; }
void pen_identity(void) { P.a = 1; P.b = 0; P.c = 0; P.d = 1; P.e = 0; P.f = 0; }
void pen_save(void) { if (sp < 24) stack[sp++] = P; }
void pen_restore(void) { if (sp > 0) P = stack[--sp]; }
void pen_translate(float x, float y) { P.e += P.a * x + P.c * y; P.f += P.b * x + P.d * y; }
void pen_scale(float sx, float sy) { P.a *= sx; P.b *= sx; P.c *= sy; P.d *= sy; }
void pen_rotate(float r) {
  float cs = cosf(r), sn = sinf(r), a = P.a, b = P.b, c = P.c, d = P.d;
  P.a = a * cs + c * sn; P.b = b * cs + d * sn; P.c = -a * sn + c * cs; P.d = -b * sn + d * cs;
}
void pen_depth(float z, float depth) { P.z = z; P.depth = depth; }
float pen_z(void) { return P.z; }
float pen_thick(void) { return P.depth; }

/* local point -> output position (world units on top, pixels on the bottom) */
static inline void xf(float x, float y, float *ox, float *oy) {
  float gx = P.a * x + P.c * y + P.e, gy = P.b * x + P.d * y + P.f;
  if (is3d) { float k = (CAM_D - P.z) / CAM_D * .01f; *ox = (gx - VW / 2) * k; *oy = (VH / 2 - gy) * k; }
  else { *ox = gx; *oy = gy; }
}
static inline void vtx(float x, float y, float z, Col c) {
  if (B->n >= B->cap) return;
  Vtx *v = &B->v[B->n++]; v->x = x; v->y = y; v->z = z; v->r = c.r; v->g = c.g; v->b = c.b; v->a = 1;
}
static inline void tri(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2, float z2, Col c) {
  if (B->n + 3 > B->cap) return;
  vtx(x0, y0, z0, c); vtx(x1, y1, z1, c); vtx(x2, y2, z2, c);
}
/* side walls get light from the upper left; dark colors get a little lift so black blocks still read as 3D */
static Col shade(Col c, float nx, float ny) {
  const float Lx = -.45f, Ly = .89f;
  float s = maxf(0, nx * Lx + ny * Ly), lum = maxf(c.r, maxf(c.g, c.b)), lift = (.07f + .17f * s) * (1 - lum);
  float k = .45f + .38f * s;
  Col o = {clampf(c.r * k + lift, 0, 1), clampf(c.g * k + lift, 0, 1), clampf(c.b * k + lift, 0, 1)};
  return o;
}
/* the walls of an extruded loop (world-space front points), facing outward (sign = +1) or into a hole (-1) */
static void walls(const float *w, int n, float sign, Col c) {
  if (!is3d || P.depth <= 0) return;
  float zf = P.z, zb = P.z - P.depth, ar = poly_area(w, n) > 0 ? 1.f : -1.f;
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n; float dx = w[j * 2] - w[i * 2], dy = w[j * 2 + 1] - w[i * 2 + 1], L = sqrtf(dx * dx + dy * dy);
    if (L < 1e-6f) continue;
    float nx = dy / L * ar * sign, ny = -dx / L * ar * sign;
    Col s = shade(c, nx, ny);
    tri(w[i * 2], w[i * 2 + 1], zf, w[j * 2], w[j * 2 + 1], zf, w[j * 2], w[j * 2 + 1], zb, s);
    tri(w[i * 2], w[i * 2 + 1], zf, w[j * 2], w[j * 2 + 1], zb, w[i * 2], w[i * 2 + 1], zb, s);
  }
}
static float WB[2][2048];
static void fill_loop_tris(const float *pts, int n, const uint16_t *tris, int nt, Col c) {
  if (n > 1000) return;
  float *w = WB[0];
  for (int i = 0; i < n; i++) xf(pts[i * 2], pts[i * 2 + 1], &w[i * 2], &w[i * 2 + 1]);
  float z = is3d ? P.z : 0;
  for (int t = 0; t < nt; t++) { int i0 = tris[t * 3], i1 = tris[t * 3 + 1], i2 = tris[t * 3 + 2];
    tri(w[i0 * 2], w[i0 * 2 + 1], z, w[i1 * 2], w[i1 * 2 + 1], z, w[i2 * 2], w[i2 * 2 + 1], z, c); }
  walls(w, n, 1, c);
}
void fill_mesh(const Mesh *m, Col c) { fill_loop_tris(m->pt, m->n, m->tri, m->nt, c); }

/* a stroke centred on the outline: a ring with walls on both sides */
static void stroke_loop(const float *p, int n, float lw, Col c) {
  if (n > 1000 || n < 3) return;
  float sg = poly_area(p, n) > 0 ? 1.f : -1.f, *o = WB[0], *in = WB[1];
  for (int i = 0; i < n; i++) {
    int a = (i + n - 1) % n, b = (i + 1) % n;
    float e0x = p[i * 2] - p[a * 2], e0y = p[i * 2 + 1] - p[a * 2 + 1], e1x = p[b * 2] - p[i * 2], e1y = p[b * 2 + 1] - p[i * 2 + 1];
    float l0 = sqrtf(e0x * e0x + e0y * e0y) + 1e-9f, l1 = sqrtf(e1x * e1x + e1y * e1y) + 1e-9f;
    float n0x = e0y / l0 * sg, n0y = -e0x / l0 * sg, n1x = e1y / l1 * sg, n1y = -e1x / l1 * sg;   /* outward (y-down local space) */
    float mx = n0x + n1x, my = n0y + n1y, ml = sqrtf(mx * mx + my * my);
    if (ml < 1e-6f) { mx = n1x; my = n1y; ml = 1; }
    mx /= ml; my /= ml;
    float cosv = maxf(.5f, mx * n1x + my * n1y), h = lw * .5f / cosv;
    xf(p[i * 2] + mx * h, p[i * 2 + 1] + my * h, &o[i * 2], &o[i * 2 + 1]);
    xf(p[i * 2] - mx * h, p[i * 2 + 1] - my * h, &in[i * 2], &in[i * 2 + 1]);
  }
  float z = is3d ? P.z : 0;
  for (int i = 0; i < n; i++) { int j = (i + 1) % n;
    tri(o[i * 2], o[i * 2 + 1], z, o[j * 2], o[j * 2 + 1], z, in[j * 2], in[j * 2 + 1], z, c);
    tri(o[i * 2], o[i * 2 + 1], z, in[j * 2], in[j * 2 + 1], z, in[i * 2], in[i * 2 + 1], z, c); }
  walls(o, n, 1, c); walls(in, n, -1, c);
}
void stroke_mesh(const Mesh *m, float lw, Col c) { stroke_loop(m->pt, m->n, lw, c); }

void shape(const Mesh *m, float x, float y, float size, float rot, Col c, bool outline, float lw) {
  float k = size / maxf(m->w, m->h);
  pen_save(); pen_translate(x, y); pen_rotate(rot); pen_scale(k, k); pen_translate(-m->w / 2, -m->h / 2);
  if (outline) stroke_mesh(m, lw / k, c); else fill_mesh(m, c);
  pen_restore();
}

/* rounded rectangles and circles: convex, so a fan from the first point works */
static int rrect_pts(float *p, float x, float y, float w, float h, float r) {
  r = minf(r, minf(w, h) * .5f);
  if (r < .01f) { p[0] = x; p[1] = y; p[2] = x + w; p[3] = y; p[4] = x + w; p[5] = y + h; p[6] = x; p[7] = y + h; return 4; }
  const int S = 3; int n = 0;
  float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r};
  for (int k = 0; k < 4; k++) for (int s = 0; s <= S; s++) {
    float a = (float)M_PI * (-.5f + k * .5f) + (float)M_PI * .5f * s / S;
    p[n * 2] = cx[k] + cosf(a) * r; p[n * 2 + 1] = cy[k] + sinf(a) * r; n++;
  }
  return n;
}
static uint16_t FAN[3 * 256];
static void fan_fill(const float *p, int n, Col c) {
  for (int i = 1; i + 1 < n; i++) { FAN[(i - 1) * 3] = 0; FAN[(i - 1) * 3 + 1] = i; FAN[(i - 1) * 3 + 2] = i + 1; }
  fill_loop_tris(p, n, FAN, n - 2, c);
}
void fill_rrect(float x, float y, float w, float h, float r, Col c) { float p[64]; int n = rrect_pts(p, x, y, w, h, r); fan_fill(p, n, c); }
void fill_rect(float x, float y, float w, float h, Col c) { fill_rrect(x, y, w, h, 0, c); }
void stroke_rrect(float x, float y, float w, float h, float r, float lw, Col c) { float p[64]; int n = rrect_pts(p, x, y, w, h, r); stroke_loop(p, n, lw, c); }
void fill_poly(const float *pts, int n, Col c) { fan_fill(pts, n, c); }
void fill_circle(float x, float y, float r, Col c) {
  float p[64]; int n = 24; for (int i = 0; i < n; i++) { float a = (float)M_PI * 2 * i / n; p[i * 2] = x + cosf(a) * r; p[i * 2 + 1] = y + sinf(a) * r; }
  fan_fill(p, n, c);
}
void fill_tri3(float x0, float y0, float x1, float y1, float x2, float y2, Col c) { float p[6] = {x0, y0, x1, y1, x2, y2}; fan_fill(p, 3, c); }

/* ---------------- the 5x7 pixel font ---------------- */
static const char *FONT_SRC[][2] = {
  {"A","01110 10001 10001 11111 10001 10001 10001"},{"B","11110 10001 10001 11110 10001 10001 11110"},
  {"C","01110 10001 10000 10000 10000 10001 01110"},{"D","11110 10001 10001 10001 10001 10001 11110"},
  {"E","11111 10000 10000 11110 10000 10000 11111"},{"F","11111 10000 10000 11110 10000 10000 10000"},
  {"G","01110 10001 10000 10111 10001 10001 01111"},{"H","10001 10001 10001 11111 10001 10001 10001"},
  {"I","111 010 010 010 010 010 111"},{"J","00111 00010 00010 00010 00010 10010 01100"},
  {"K","10001 10010 10100 11000 10100 10010 10001"},{"L","10000 10000 10000 10000 10000 10000 11111"},
  {"M","10001 11011 10101 10101 10001 10001 10001"},{"N","10001 10001 11001 10101 10011 10001 10001"},
  {"O","01110 10001 10001 10001 10001 10001 01110"},{"P","11110 10001 10001 11110 10000 10000 10000"},
  {"Q","01110 10001 10001 10001 10101 10010 01101"},{"R","11110 10001 10001 11110 10100 10010 10001"},
  {"S","01111 10000 10000 01110 00001 00001 11110"},{"T","11111 00100 00100 00100 00100 00100 00100"},
  {"U","10001 10001 10001 10001 10001 10001 01110"},{"V","10001 10001 10001 10001 10001 01010 00100"},
  {"W","10001 10001 10001 10101 10101 10101 01010"},{"X","10001 10001 01010 00100 01010 10001 10001"},
  {"Y","10001 10001 01010 00100 00100 00100 00100"},{"Z","11111 00001 00010 00100 01000 10000 11111"},
  {"0","01110 10001 10011 10101 11001 10001 01110"},{"1","010 110 010 010 010 010 111"},
  {"2","01110 10001 00001 00010 00100 01000 11111"},{"3","11111 00010 00100 00010 00001 10001 01110"},
  {"4","00010 00110 01010 10010 11111 00010 00010"},{"5","11111 10000 11110 00001 00001 10001 01110"},
  {"6","00110 01000 10000 11110 10001 10001 01110"},{"7","11111 00001 00010 00100 01000 01000 01000"},
  {"8","01110 10001 10001 01110 10001 10001 01110"},{"9","01110 10001 10001 01111 00001 00010 01100"},
  {".","0 0 0 0 0 1 1"},{",","00 00 00 00 00 01 10"},{" ","000 000 000 000 000 000 000"},
  {"!","1 1 1 1 1 0 1"},{"?","01110 10001 00001 00010 00100 00000 00100"},{"'","1 1 0 0 0 0 0"},
  {"+","00000 00100 00100 11111 00100 00100 00000"},{"-","000 000 000 111 000 000 000"},
  {">","1000 1100 1110 1111 1110 1100 1000"},{"<","0001 0011 0111 1111 0111 0011 0001"},
  {"=","00000 00000 11111 00000 11111 00000 00000"},{"%","11001 11010 00010 00100 01000 01011 10011"},
  {"/","00001 00010 00010 00100 01000 01000 10000"},{":","0 1 0 0 0 1 0"},
  {"#","01010 11111 01010 01010 01010 11111 01010"},{"*","00000 10101 01110 11111 01110 10101 00000"},
  {"(","01 10 10 10 10 10 01"},{")","10 01 01 01 01 01 10"},
};
typedef struct { uint8_t w; uint8_t row[7]; } Glyph;
static Glyph GL[128];
static void font_init(void) {
  for (size_t i = 0; i < sizeof(FONT_SRC) / sizeof(FONT_SRC[0]); i++) {
    unsigned char ch = FONT_SRC[i][0][0]; const char *s = FONT_SRC[i][1]; Glyph *g = &GL[ch]; int r = 0, w = 0;
    memset(g, 0, sizeof *g);
    while (*s && r < 7) { if (*s == ' ') { g->w = w; w = 0; r++; s++; continue; } g->row[r] = (g->row[r] << 1) | (*s == '1'); w++; s++; }
    if (r < 7) g->w = w;
  }
}
static const Glyph *glyph(char ch) {
  unsigned char c = (unsigned char)ch; if (c >= 'a' && c <= 'z') c -= 32;
  if (c >= 128 || !GL[c].w) c = ' ';
  return &GL[c];
}
int text_width(const char *s) { int w = 0, n = 0; for (; *s; s++, n++) w += glyph(*s)->w; return n ? w + n - 1 : 0; }
void text_at(const char *s, float x, float y, float u, Col c) {
  float cx = x;
  for (; *s; s++) {
    const Glyph *g = glyph(*s);
    for (int r = 0; r < 7; r++) {             /* runs of lit pixels in a row become one block */
      int bits = g->row[r], col = 0;
      while (col < g->w) {
        if (bits & (1 << (g->w - 1 - col))) {
          int st = col; while (col < g->w && (bits & (1 << (g->w - 1 - col)))) col++;
          fill_rect(cx + st * u, y + r * u, (col - st) * u + u * .02f, u * 1.02f, c);
        } else col++;
      }
    }
    cx += (g->w + 1) * u;
  }
}
void text_c(const char *s, float x, float y, float u, Col c, const Col *bg) {
  float W = text_width(s) * u, H = 7 * u;
  if (bg) {
    fill_rect(x - W / 2 - 2 * u, y - H / 2 - 2 * u, W + 4 * u, H + 4 * u, *bg);
    float z = pen_z(), d = pen_thick(); pen_depth(z + .03f, d > 0 ? d * .5f : 0);
    text_at(s, x - W / 2, y - H / 2, u, c); pen_depth(z, d);
  } else text_at(s, x - W / 2, y - H / 2, u, c);
}

/* the brand smiley: a round face with X eyes and a smile with the tongue out */
void smiley(float x, float y, float d, Col face, Col ink, Col tongue) {
  float k = d / 1152.f;                       /* the logo is 1152 units across (circle r541 + stroke) */
  pen_save(); pen_translate(x, y); pen_scale(k, k); pen_translate(-960, -960);
  float z = pen_z(), th = pen_thick(), up = is3d ? .02f : 0;
  fill_circle(960, 960, 576, ink); pen_depth(z + up, th * .6f); fill_circle(960, 960, 506, face);
  pen_depth(z + up * 2, th * .4f);
  float eye[2][2] = {{714, 807}, {1206, 807}};
  for (int e = 0; e < 2; e++) {               /* X eyes: two bars each */
    for (int s = -1; s <= 1; s += 2) {
      pen_save(); pen_translate(eye[e][0], eye[e][1]); pen_rotate((float)M_PI / 4 * s); fill_rrect(-140, -34, 280, 68, 8, ink); pen_restore();
    }
  }
  float arc[64]; int n = 0;                   /* the smile: a thick half ring */
  for (int i = 0; i <= 14; i++) { float a = (float)M_PI * i / 14; arc[n * 2] = 960 + cosf(a) * 271; arc[n * 2 + 1] = 997 + sinf(a) * 271; n++; }
  for (int i = 14; i >= 0; i--) { float a = (float)M_PI * i / 14; arc[n * 2] = 960 + cosf(a) * 220; arc[n * 2 + 1] = 997 + sinf(a) * 220; n++; }
  for (int i = 0; i < 14; i++) {              /* draw it as quads so it stays convex piece by piece */
    float q[8] = {arc[i * 2], arc[i * 2 + 1], arc[i * 2 + 2], arc[i * 2 + 3], arc[(29 - i - 1) * 2], arc[(29 - i - 1) * 2 + 1], arc[(29 - i) * 2], arc[(29 - i) * 2 + 1]};
    fill_poly(q, 4, ink);
  }
  float tg[] = {765, 1136, 713.5f, 1189, 694, 1261, 759, 1326, 840, 1293, 896, 1234};
  fill_poly(tg, 6, ink);
  pen_depth(z + up * 3, th * .3f);
  float ti[] = {766, 1185, 746, 1206, 734, 1250, 768, 1284, 820, 1264, 842.5f, 1241};
  fill_poly(ti, 6, tongue);
  pen_depth(z, th); pen_restore();
}

void gfx_init(void) {
  mesh_from_path(&MESH_X, P_X, 100, 100);
  mesh_from_path(&MESH_TRI, P_TRI, 88, 100);
  mesh_from_path(&MESH_STAR, P_STAR, 100, 100);
  mesh_from_path(&MESH_BOLT, P_BOLT, 64, 100);
  font_init();
}
