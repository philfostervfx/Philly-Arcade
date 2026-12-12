/* Philly Arcade — browser build. The same game code as the 3DS, compiled to WebAssembly with Emscripten.
   Draws both screens with a small software rasterizer (at 2x for sharpness) into two canvases, and takes
   keyboard, gamepad and touch as 3DS input. Barebones on purpose: nothing that asks the browser for permission
   (no tilt, mic, camera or downloads). Saves go to the browser's localStorage. */
#include "../source/app.h"
#include "../source/core.h"
#include <emscripten.h>
#include <emscripten/html5.h>
#include <time.h>

#define SC 2   /* render scale */
int SHOT_DONE = 0;

/* ---------------- sound: the game hands over finished 16-bit samples; the page plays them with Web Audio ---------------- */
int16_t *plat_pcm_alloc(int n) { return malloc(sizeof(int16_t) * (n > 0 ? n : 1)); }
void plat_pcm_ready(int16_t *p, int n) { (void)p; (void)n; }
EM_JS(void, js_play, (const int16_t *p, int n, float v, int loop), { PA.play(HEAP16, p, n, v, loop); });
void plat_play(const int16_t *p, int n, float v) { if (p && n > 0) js_play(p, n, v, 0); }
void plat_music(const int16_t *p, int n, float v) { js_play(p, p ? n : 0, v, 1); }

/* ---------------- save, clock ---------------- */
EM_JS(int, js_save, (const char *t), { try { localStorage.setItem('philly-arcade-save', UTF8ToString(t)); return 1; } catch (e) { return 0; } });
EM_JS(char *, js_load, (void), { var s = null; try { s = localStorage.getItem('philly-arcade-save'); } catch (e) {} return s ? stringToNewUTF8(s) : 0; });
bool plat_save(const char *t) { return js_save(t) != 0; }
char *plat_load(void) { return js_load(); }
const char *plat_username(void) { return ""; }
EM_JS(int, js_day, (void), { var d = new Date(); return Math.floor((d.getTime() - d.getTimezoneOffset() * 60000) / 86400000); });
int plat_day(void) { return js_day(); }
void plat_clock(int *h, int *m) { time_t t = time(NULL); struct tm *lt = localtime(&t); *h = lt->tm_hour; *m = lt->tm_min; }

/* ---------------- rasterizer (flat-colored triangles, painter's order, same camera as the 3DS) ---------------- */
typedef struct { int w, h; uint32_t *px; } Img;
static inline uint32_t abgr(uint32_t rgbhex) { return 0xFF000000u | (rgbhex & 0xFF) << 16 | (rgbhex & 0xFF00) | (rgbhex >> 16 & 0xFF); }
static void clear(Img *m, uint32_t hex) { uint32_t c = abgr(hex); for (int i = 0; i < m->w * m->h; i++) m->px[i] = c; }
static void raster(Img *m, const float sx[3], const float sy[3], const Vtx *v) {
  float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sy[1] - sy[0]) * (sx[2] - sx[0]);
  if (fabsf(area) < 1e-9f) return;
  int x0 = (int)fmaxf(0, floorf(fminf(sx[0], fminf(sx[1], sx[2])))), x1 = (int)fminf(m->w - 1, ceilf(fmaxf(sx[0], fmaxf(sx[1], sx[2]))));
  int y0 = (int)fmaxf(0, floorf(fminf(sy[0], fminf(sy[1], sy[2])))), y1 = (int)fminf(m->h - 1, ceilf(fmaxf(sy[0], fmaxf(sy[1], sy[2]))));
  if (x0 > x1 || y0 > y1) return;
  uint32_t c = 0xFF000000u | (uint32_t)(clampf(v->b, 0, 1) * 255) << 16 | (uint32_t)(clampf(v->g, 0, 1) * 255) << 8 | (uint32_t)(clampf(v->r, 0, 1) * 255);
  float ia = 1 / area;
  /* edge functions, stepped incrementally along each row */
  float A0 = (sy[1] - sy[2]) * ia, B0 = (sx[2] - sx[1]) * ia, A1 = (sy[2] - sy[0]) * ia, B1 = (sx[0] - sx[2]) * ia;
  for (int y = y0; y <= y1; y++) {
    float px = x0 + .5f, py = y + .5f;
    float w0 = ((sx[1] - px) * (sy[2] - py) - (sy[1] - py) * (sx[2] - px)) * ia;
    float w1 = ((sx[2] - px) * (sy[0] - py) - (sy[2] - py) * (sx[0] - px)) * ia;
    uint32_t *row = m->px + y * m->w;
    for (int x = x0; x <= x1; x++, w0 += A0, w1 += A1) if (w0 >= 0 && w1 >= 0 && 1 - w0 - w1 >= 0) row[x] = c;
    (void)B0; (void)B1;
  }
}
static void render_top(Img *m, const Frame *f) {
  float fy = 1.f / .3f, asp = TOP_W / (float)TOP_H;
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
      sx[k] = (nx * .5f + .5f) * m->w; sy[k] = (.5f - ny * .5f) * m->h;
    }
    if (ok) raster(m, sx, sy, &f->top.v[t]);
  }
}
static void render_bot(Img *m, const Frame *f) {
  for (int t = 0; t + 2 < f->bot.n; t += 3) {
    float sx[3], sy[3];
    for (int k = 0; k < 3; k++) { sx[k] = f->bot.v[t + k].x * SC; sy[k] = f->bot.v[t + k].y * SC; }
    raster(m, sx, sy, &f->bot.v[t]);
  }
}

/* ---------------- input: the page keeps the state, C reads it each frame ---------------- */
/* layout of the shared block: [0] held keys, [1] touching, [2] tx, [3] ty, [8..9] right stick x1000 */
static int32_t IN[16];
EM_JS(void, js_init, (int32_t *block), { PA.init(block); });
EM_JS(void, js_poll, (void), { PA.poll(HEAP32); });
EM_JS(void, js_present, (const uint32_t *top, int tw, int th, const uint32_t *bot, int bw, int bh), { PA.present(HEAPU8, top, tw, th, bot, bw, bh); });

static Frame F; static Img TOPI, BOTI; static uint32_t prevHeld = 0; static bool prevTouch = false; static double lastT = 0;
static void loop(void) {
  double now = emscripten_get_now(); float dt = lastT ? (float)((now - lastT) / 1000.0) : 1 / 60.f; lastT = now;
  if (dt > 1 / 20.f) dt = 1 / 20.f; if (dt < 0) dt = 0;
  js_poll();
  Input in; memset(&in, 0, sizeof in);
  in.held = (uint32_t)IN[0]; in.down = in.held & ~prevHeld; in.up = prevHeld & ~in.held; prevHeld = in.held;
  in.touching = IN[1] != 0; in.touchDown = in.touching && !prevTouch; in.touchUp = !in.touching && prevTouch; prevTouch = in.touching;
  in.tx = IN[2]; in.ty = IN[3];
  in.cx = IN[8] / 1000.f; in.cy = IN[9] / 1000.f; in.slider = 0;
  F.top.n = F.bot.n = 0;
  app_frame(&in, dt, &F);
  clear(&TOPI, F.clearTop); clear(&BOTI, F.clearBot);
  render_top(&TOPI, &F); render_bot(&BOTI, &F);
  js_present(TOPI.px, TOPI.w, TOPI.h, BOTI.px, BOTI.w, BOTI.h);
}
int main(void) {
  static Vtx tv[200000], bv[100000];
  F.top.v = tv; F.top.cap = 200000; F.bot.v = bv; F.bot.cap = 100000;
  TOPI = (Img){TOP_W * SC, TOP_H * SC, malloc(TOP_W * SC * TOP_H * SC * 4)};
  BOTI = (Img){BOT_W * SC, BOT_H * SC, malloc(BOT_W * SC * BOT_H * SC * 4)};
  js_init(IN);
  app_init();
  emscripten_set_main_loop(loop, 0, 1);
  return 0;
}
