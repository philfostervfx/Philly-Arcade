/* Philly Arcade — browser build. The same game code as the 3DS, compiled to WebAssembly with Emscripten.
   Draws ONE screen (1200 x 720) with a small software rasterizer: redesigned screens fill it, the rest show
   side by side until they're redesigned (see compose.h). Takes
   keyboard, gamepad and touch as 3DS input. Barebones on purpose: nothing that asks the browser for permission
   (no tilt, mic, camera or downloads). Saves go to the browser's localStorage. */
#include "../source/app.h"
#include "../source/core.h"
#include <emscripten.h>
#include <emscripten/html5.h>
#include <time.h>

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

#include "compose.h"

/* ---------------- input: the page keeps the state, C reads it each frame ---------------- */
/* layout of the shared block: [0] held keys, [1] touching, [2] u, [3] v (where on the canvas, x 10000), [8..9] right stick x1000 */
static int32_t IN[16];
EM_JS(void, js_init, (int32_t *block), { PA.init(block); });
EM_JS(void, js_poll, (void), { PA.poll(HEAP32); });
EM_JS(void, js_present, (const uint32_t *px, int w, int h), { PA.present(HEAPU8, px, w, h); });

static Frame F; static Img IMG; static uint32_t prevHeld = 0; static bool prevTouch = false; static double lastT = 0;
static void loop(void) {
  double now = emscripten_get_now(); float dt = lastT ? (float)((now - lastT) / 1000.0) : 1 / 60.f; lastT = now;
  if (dt > 1 / 20.f) dt = 1 / 20.f; if (dt < 0) dt = 0;
  js_poll();
  Input in; memset(&in, 0, sizeof in);
  in.held = (uint32_t)IN[0]; in.down = in.held & ~prevHeld; in.up = prevHeld & ~in.held; prevHeld = in.held;
  bool t = IN[1] && map_touch(F.layout, IN[2] / 10000.f, IN[3] / 10000.f, &in.tx, &in.ty);
  in.touching = t; in.touchDown = t && !prevTouch; in.touchUp = !t && prevTouch; prevTouch = t;
  in.cx = IN[8] / 1000.f; in.cy = IN[9] / 1000.f; in.slider = 0;
  F.top.n = F.bot.n = 0;
  app_frame(&in, dt, &F);
  compose(&IMG, &F);
  js_present(IMG.px, IMG.w, IMG.h);
}
int main(void) {
  static Vtx tv[200000], bv[100000];
  F.top.v = tv; F.top.cap = 200000; F.bot.v = bv; F.bot.cap = 100000;
  IMG = (Img){CW, CH, malloc(CW * CH * 4)};
  F.layout = LAYOUT_ONE;
  js_init(IN);
  app_init();
  emscripten_set_main_loop(loop, 0, 1);
  return 0;
}
