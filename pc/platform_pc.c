/* PC test harness: runs the real game code with scripted input and renders frames with a small software
   rasterizer using the same camera math as the 3DS build. Writes PPM images. Not part of the 3DS build. */
#include "../source/app.h"
#include "../source/core.h"
#ifdef WEB_ONE
#include "../web/compose.h"
#define Img PCImg
#endif

int16_t *plat_pcm_alloc(int n) { return malloc(sizeof(int16_t) * (n > 0 ? n : 1)); }
void plat_pcm_ready(int16_t *p, int n) { (void)p; (void)n; }
static int plays = 0;
void plat_play(const int16_t *p, int n, float v) { (void)p; (void)n; (void)v; plays++; }
void plat_music(const int16_t *p, int n, float v) { (void)p; (void)n; (void)v; }
static char saveBuf[16384] = "";
bool plat_save(const char *t) { snprintf(saveBuf, sizeof saveBuf, "%s", t); return true; }
char *plat_load(void) { return saveBuf[0] ? strdup(saveBuf) : NULL; }
int SHOT_DONE = 0;
const char *plat_username(void) { return getenv("PCNAME") ? getenv("PCNAME") : "PHIL"; }
#include <time.h>
int plat_day(void) { return getenv("PCDAY") ? atoi(getenv("PCDAY")) : (int)(time(NULL) / 86400); }
void plat_clock(int *h, int *m) { if (getenv("PCHOUR")) { *h = atoi(getenv("PCHOUR")); *m = 43; return; } time_t t = time(NULL); struct tm *lt = localtime(&t); *h = lt->tm_hour; *m = lt->tm_min; }

typedef struct { int w, h; uint8_t *rgb; float *z; } Img;
static Img img_new(int w, int h, uint32_t clr) {
  Img m = {w, h, malloc(w * h * 3), malloc(sizeof(float) * w * h)};
  for (int i = 0; i < w * h; i++) { m.rgb[i * 3] = clr >> 16; m.rgb[i * 3 + 1] = clr >> 8; m.rgb[i * 3 + 2] = clr; m.z[i] = -1e30f; }
  return m;
}
static void raster(Img *m, float sx[3], float sy[3], float sz[3], const Vtx *v, bool ztest) {
  float minx = fminf(sx[0], fminf(sx[1], sx[2])), maxx = fmaxf(sx[0], fmaxf(sx[1], sx[2]));
  float miny = fminf(sy[0], fminf(sy[1], sy[2])), maxy = fmaxf(sy[0], fmaxf(sy[1], sy[2]));
  int x0 = (int)fmaxf(0, floorf(minx)), x1 = (int)fminf(m->w - 1, ceilf(maxx)), y0 = (int)fmaxf(0, floorf(miny)), y1 = (int)fminf(m->h - 1, ceilf(maxy));
  float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sy[1] - sy[0]) * (sx[2] - sx[0]);
  if (fabsf(area) < 1e-9f) return;
  uint8_t r = (uint8_t)(clampf(v->r, 0, 1) * 255), g = (uint8_t)(clampf(v->g, 0, 1) * 255), b = (uint8_t)(clampf(v->b, 0, 1) * 255);
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    float px = x + .5f, py = y + .5f;
    float w0 = ((sx[1] - px) * (sy[2] - py) - (sy[1] - py) * (sx[2] - px)) / area;
    float w1 = ((sx[2] - px) * (sy[0] - py) - (sy[2] - py) * (sx[0] - px)) / area;
    float w2 = 1 - w0 - w1;
    if (w0 < 0 || w1 < 0 || w2 < 0) continue;
    int i = y * m->w + x;
    if (ztest) { float z = w0 * sz[0] + w1 * sz[1] + w2 * sz[2]; if (z < m->z[i] - 1e-5f) continue; m->z[i] = z; }
    m->rgb[i * 3] = r; m->rgb[i * 3 + 1] = g; m->rgb[i * 3 + 2] = b;
  }
}
/* the same camera as the 3DS build: view = T(shake) * T(0,0,-D) * Rx(pitch) * Ry(yaw); perspective with the screen plane at z = 0 filling the view */
static void render_top(Img *m, const Frame *f, float eye) {
  float fy = 1.f / .3f;   /* cot(fovy/2), tan(fovy/2) = 3/10 */
  float cyw = cosf(f->yaw), syw = sinf(f->yaw), cp = cosf(f->pitch), spi = sinf(f->pitch);
  for (int t = 0; t + 2 < f->top.n; t += 3) {
    float sx[3], sy[3], sz[3]; bool ok = true;
    for (int k = 0; k < 3; k++) {
      const Vtx *v = &f->top.v[t + k];
      float x = v->x * cyw + v->z * syw, z = -v->x * syw + v->z * cyw, y = v->y;      /* Ry */
      float y2 = y * cp - z * spi, z2 = y * spi + z * cp;                              /* Rx */
      x += f->shx - eye; y2 += f->shy; z2 -= CAM_D;
      if (z2 > -.05f) { ok = false; break; }
      float w = -z2, nx = (x + eye * (w / CAM_D) * 0 ) * fy / (TOP_W / (float)TOP_H) / w, ny = y2 * fy / w;
      nx += eye * fy / (TOP_W / (float)TOP_H) / CAM_D;     /* off-axis: zero parallax at the screen plane */
      sx[k] = (nx * .5f + .5f) * m->w; sy[k] = (.5f - ny * .5f) * m->h; sz[k] = -w;
    }
    if (ok) raster(m, sx, sy, sz, &f->top.v[t], false);
  }
}
static void render_bot(Img *m, const Frame *f) {
  for (int t = 0; t + 2 < f->bot.n; t += 3) {
    float sx[3], sy[3], sz[3] = {0, 0, 0};
    for (int k = 0; k < 3; k++) { sx[k] = f->bot.v[t + k].x; sy[k] = f->bot.v[t + k].y; }
    raster(m, sx, sy, sz, &f->bot.v[t], false);
  }
}
static void save_ppm(const char *path, const Img *a) {
  FILE *fp = fopen(path, "wb"); if (!fp) return;
  fprintf(fp, "P6\n%d %d\n255\n", a->w, a->h); fwrite(a->rgb, 1, a->w * a->h * 3, fp); fclose(fp);
}

/* scripted input: a list of (frame, keys, touch) events */
typedef struct { int frame; uint32_t keys; int tx, ty; } Ev;
int main(int argc, char **argv) {
  const char *out = argc > 1 ? argv[1] : "out";
  const char *script = argc > 2 ? argv[2] : "menu";
  int frames = argc > 3 ? atoi(argv[3]) : 120;
  /* snapshot frames from argv[4...] */
  Frame f; memset(&f, 0, sizeof f); static Vtx tv[200000], bv[100000];
  f.top.v = tv; f.top.cap = 200000; f.bot.v = bv; f.bot.cap = 100000;
  if (getenv("PCSAVE")) { const char *e = getenv("PCSAVE"); int k = 0; for (; *e && k < 16000; e++) saveBuf[k++] = *e == ',' ? '\n' : *e; saveBuf[k] = 0; }
#ifdef PC_AUTOPILOT
  { extern char TEST_PICKS[64]; if (getenv("PCPICK")) snprintf(TEST_PICKS, 64, "%s", getenv("PCPICK")); }
#endif
  app_init();
  Ev evs[4096]; int ne = 0;
  FILE *sf = fopen(script, "r");
  if (sf) { char line[256]; while (fgets(line, sizeof line, sf) && ne < 4096) { Ev e = {0}; char k[64] = ""; int n = sscanf(line, "%d %63s %d %d", &e.frame, k, &e.tx, &e.ty);
      if (n < 2) continue; for (char *c = k; *c; c++) switch (*c) { case 'A': e.keys |= K_A; break; case 'B': e.keys |= K_B; break; case 'X': e.keys |= K_X; break; case 'Y': e.keys |= K_Y; break;
        case 'L': e.keys |= K_L; break; case 'R': e.keys |= K_R; break; case 'S': e.keys |= K_START; break; case 's': e.keys |= K_SELECT; break; case 'u': e.keys |= K_UP; break;
        case 'd': e.keys |= K_DOWN; break; case 'l': e.keys |= K_LEFT; break; case 'r': e.keys |= K_RIGHT; break; case 'z': e.keys |= K_ZR; break; case 'T': e.keys |= 1u << 31; break; }
      evs[ne++] = e; } fclose(sf); }
  int maxTop = 0, maxBot = 0;
  for (int fr = 0; fr < frames; fr++) {
    Input in; memset(&in, 0, sizeof in); in.hasAccel = true; in.ax = sinf(fr * .02f) * .15f; in.ay = -.7f; in.az = -.7f; in.slider = 1;
    for (int i = 0; i < ne; i++) if (evs[i].frame == fr) { in.down |= evs[i].keys & ~(1u << 31); if (evs[i].keys & (1u << 31)) { in.touchDown = in.touching = true; in.tx = evs[i].tx; in.ty = evs[i].ty; } }
    f.top.n = f.bot.n = 0;
    app_frame(&in, 1 / 60.f, &f);
    if (f.top.n > maxTop) maxTop = f.top.n; if (f.bot.n > maxBot) maxBot = f.bot.n;
    if (f.quit) { printf("quit at %d\n", fr); break; }
#ifdef WEB_ONE
    for (int a = 4; a < argc; a++) if (atoi(argv[a]) == fr) {   /* the browser's one-screen frame, as one image */
      static uint32_t px[CW * CH]; struct { int w, h; uint32_t *px; } m0 = {CW, CH, px}; compose((void *)&m0, &f);
      char p[256]; snprintf(p, sizeof p, "%s_%04d_one.ppm", out, fr); FILE *fp = fopen(p, "wb");
      if (fp) { fprintf(fp, "P6\n%d %d\n255\n", CW, CH); for (int i = 0; i < CW * CH; i++) { uint8_t c[3] = {px[i] & 255, px[i] >> 8 & 255, px[i] >> 16 & 255}; fwrite(c, 1, 3, fp); } fclose(fp); }
    }
    continue;
#endif
    for (int a = 4; a < argc; a++) if (atoi(argv[a]) == fr) {
      char p[256]; Img top = img_new(TOP_W, TOP_H, f.clearTop), bot = img_new(BOT_W, BOT_H, f.clearBot);
      render_top(&top, &f, 0); render_bot(&bot, &f);
      snprintf(p, sizeof p, "%s_%04d_top.ppm", out, fr); save_ppm(p, &top);
      snprintf(p, sizeof p, "%s_%04d_bot.ppm", out, fr); save_ppm(p, &bot);
      if (getenv("STEREO")) { Img l = img_new(TOP_W, TOP_H, f.clearTop), r = img_new(TOP_W, TOP_H, f.clearTop);
        render_top(&l, &f, -.6f); render_top(&r, &f, .6f);
        snprintf(p, sizeof p, "%s_%04d_L.ppm", out, fr); save_ppm(p, &l); snprintf(p, sizeof p, "%s_%04d_R.ppm", out, fr); save_ppm(p, &r); }
      free(top.rgb); free(top.z); free(bot.rgb); free(bot.z);
    }
  }
  printf("max verts top %d bottom %d, sounds %d\n", maxTop, maxBot, plays);
  return 0;
}
