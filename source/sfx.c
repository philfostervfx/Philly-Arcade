/* Sound effects made in code (like the web games): every effect is rendered once at start-up into a sample buffer. */
#include "sfx.h"

typedef struct { int16_t *pcm; int n; } Snd;
#define MAXV 13
static Snd S[SFX_COUNT][MAXV];
static int nvar[SFX_COUNT];
static float vol = .8f, mvol = .6f;
static Snd MUS, DRONE; static bool musOn = false; static int track = 0;

static float *acc; static int accN;
static void acc_begin(float secs) { accN = (int)(secs * AUDIO_RATE) + 8; acc = calloc(accN, sizeof(float)); }
enum { W_SQUARE, W_TRI, W_SAW };
static void tone(float f0, float f1, float dur, float v, int type, float delay) {
  int s0 = (int)(delay * AUDIO_RATE), n = (int)(dur * AUDIO_RATE); double ph = 0;
  if (f1 < 20) f1 = 20;
  for (int i = 0; i < n && s0 + i < accN; i++) {
    float t = (float)i / n, f = f0 * powf(f1 / f0, t), g = v * powf(.0001f / v, t);
    ph += f / AUDIO_RATE; ph -= floor(ph);
    float w = type == W_SQUARE ? (ph < .5 ? 1.f : -1.f) : type == W_TRI ? (float)(ph < .5 ? ph * 4 - 1 : 3 - ph * 4) : (float)(ph * 2 - 1);
    acc[s0 + i] += w * g;
  }
}
static void noise(float dur, float v, float delay) {
  int s0 = (int)(delay * AUDIO_RATE), n = (int)(dur * AUDIO_RATE); float lp = 0, a = 1 - expf(-2 * (float)M_PI * 1800 / AUDIO_RATE);
  for (int i = 0; i < n && s0 + i < accN; i++) {
    float k = 1 - (float)i / n, x = (frand() * 2 - 1) * k * k; lp += (x - lp) * a; acc[s0 + i] += lp * v * 1.6f;
  }
}
static Snd acc_end(void) {
  int n = accN; while (n > 1 && fabsf(acc[n - 1]) < 1e-5f) n--;
  Snd s = {plat_pcm_alloc(n), n};
  if (s.pcm) { for (int i = 0; i < n; i++) s.pcm[i] = (int16_t)(tanhf(acc[i] * 2.6f) * 30000); plat_pcm_ready(s.pcm, n); }
  free(acc); return s;
}
#define BEGIN(len) acc_begin(len)
#define END(id) S[id][nvar[id]++] = acc_end()

static void build_music(void) {
  /* a little chiptune loop for the menus: C - G - Am - F, arpeggios, bass and hats */
  const float bpm = 132, e = 60 / bpm / 2; const int roots[4] = {60, 55, 57, 53};
  const int third[4] = {4, 4, 3, 4};
  const int pat[16] = {0, 1, 2, 3, 2, 1, 2, 3, 0, 1, 2, 3, 4, 3, 2, 1};
  const int lead[32] = {76, -1, 79, -1, 81, 79, 76, -1, 74, -1, 74, 76, 79, -1, -1, -1, 72, -1, 76, -1, 77, 76, 72, -1, 74, -1, 72, 71, 72, -1, -1, -1};
  float total = e * 64; acc_begin(total + .05f);
  #define HZ(m) (440.f * powf(2.f, ((m) - 69) / 12.f))
  for (int ch = 0; ch < 4; ch++) for (int i = 0; i < 16; i++) {
    float t = (ch * 16 + i) * e; int r = roots[ch] + 12;
    int notes[5] = {r, r + third[ch], r + 7, r + 12, r + 12 + third[ch]};
    tone(HZ(notes[pat[i]]), HZ(notes[pat[i]]), e * .9f, .045f, W_SQUARE, t);
    if (i % 2 == 0) tone(HZ(roots[ch] - 12), HZ(roots[ch] - 12), e * 1.8f, .16f, W_TRI, t);
    if (i % 2 == 1) noise(.03f, .05f, t);
    if (i % 4 == 0) noise(.06f, .09f, t);
    int m = lead[(ch % 2) * 16 + i]; if (m > 0) tone(HZ(m), HZ(m), e * 1.6f, .05f, W_TRI, t);
  }
  accN = (int)(total * AUDIO_RATE);
  int16_t *p = plat_pcm_alloc(accN);
  if (p) { for (int i = 0; i < accN; i++) p[i] = (int16_t)(tanhf(acc[i] * 2.f) * 30000); plat_pcm_ready(p, accN); }
  free(acc); MUS.pcm = p; MUS.n = accN;
}

void sfx_init(void) {
  const float WF = .5f, WH = .1f, WC = .55f;
  for (int v = 0; v < 4; v++) { BEGIN(.12f); tone(380 + v * 20, 820, .09f, .07f, W_SQUARE, 0); END(SFX_FLAP); }
  BEGIN(.08f); tone(990, 990, .06f, .05f, W_SQUARE, 0); END(SFX_POINT);
  BEGIN(.3f); { float f[3] = {660, 880, 1320}; for (int i = 0; i < 3; i++) tone(f[i], f[i], .08f, .07f, W_SQUARE, i * .06f); } END(SFX_GRAB);
  BEGIN(.55f); noise(.35f, .35f, 0); tone(300, 50, .5f, .12f, W_SAW, 0); END(SFX_CRASH);
  BEGIN(.06f); tone(600, 600, .04f, .05f, W_TRI, 0); END(SFX_CLICK);
  BEGIN(WF + WH + WC + .05f); tone(220, 880, WF, .05f, W_SQUARE, 0); tone(880, 220, WC, .04f, W_SQUARE, WF + WH); END(SFX_REWIND);
  BEGIN(.07f); noise(.05f, .25f, 0); END(SFX_CUT);
  BEGIN(.45f); { float f[4] = {523, 659, 784, 1047}; for (int i = 0; i < 4; i++) tone(f[i], f[i], .1f, .06f, W_SQUARE, i * .07f); } END(SFX_MILE);
  BEGIN(.47f); tone(200, 1200, .45f, .07f, W_TRI, 0); END(SFX_FLIP_UP);
  BEGIN(.47f); tone(1200, 200, .45f, .07f, W_TRI, 0); END(SFX_FLIP_DOWN);
  BEGIN(.1f); tone(220, 110, .08f, .09f, W_SQUARE, 0); END(SFX_DROP);
  BEGIN(.14f); noise(.12f, .18f, 0); END(SFX_SLICE);
  for (int n = 0; n <= 12; n++) { float f = 660 * powf(2, n / 12.f); BEGIN(.14f); tone(f, f, .12f, .07f, W_SQUARE, 0); END(SFX_PERFECT); }
  BEGIN(.25f); { float f[4] = {784, 988, 1175, 1568}; for (int i = 0; i < 4; i++) tone(f[i], f[i], .07f, .06f, W_SQUARE, i * .045f); } END(SFX_BONUS);
  BEGIN(.16f); tone(880, 880, .08f, .06f, W_SQUARE, 0); tone(1320, 1320, .08f, .06f, W_SQUARE, .06f); END(SFX_GROW);
  for (int n = 0; n <= 8; n++) { float f = 500 + n * 90; BEGIN(.07f); tone(f, f, .05f, .05f, W_SQUARE, 0); END(SFX_OPEN); }
  BEGIN(.24f); tone(300, 1400, .22f, .05f, W_TRI, 0); END(SFX_SWEEP);
  BEGIN(.25f); { float f[4] = {784, 988, 1175, 1568}; for (int i = 0; i < 4; i++) tone(f[i], f[i], .07f, .06f, W_SQUARE, i * .045f); } END(SFX_STAR);
  BEGIN(.5f); { float f[5] = {523, 659, 784, 1047, 1319}; for (int i = 0; i < 5; i++) tone(f[i], f[i], .11f, .06f, W_SQUARE, i * .08f); } END(SFX_CLEAR);
  BEGIN(.08f); tone(700, 1000, .06f, .05f, W_SQUARE, 0); END(SFX_FLAG);
  BEGIN(.05f); tone(820, 820, .03f, .04f, W_SQUARE, 0); END(SFX_MOVE);
  BEGIN(.2f); tone(660, 660, .06f, .05f, W_SQUARE, 0); tone(990, 990, .08f, .05f, W_SQUARE, .06f); END(SFX_SELECT);
  BEGIN(.12f); tone(520, 300, .1f, .05f, W_SQUARE, 0); END(SFX_BACK);
  { float f[4] = {330, 392, 494, 587}; for (int i = 0; i < 4; i++) { BEGIN(.36f); tone(f[i], f[i], .32f, .07f, W_TRI, 0); tone(f[i] * 2, f[i] * 2, .2f, .025f, W_SQUARE, 0); END(SFX_TONE); } }
  BEGIN(.1f); tone(1400, 300, .08f, .04f, W_SQUARE, 0); END(SFX_SHOOT);
  for (int v = 0; v < 3; v++) { BEGIN(.3f); noise(.12f + v * .08f, .22f + v * .06f, 0); tone(200 - v * 50, 40, .2f + v * .05f, .06f, W_SAW, 0); END(SFX_BOOM); }
  BEGIN(.07f); tone(500, 500, .05f, .06f, W_SQUARE, 0); END(SFX_BOUNCE);
  for (int n = 0; n <= 8; n++) { float f = 600 * powf(2, n / 12.f); BEGIN(.1f); tone(f, f * 1.5f, .07f, .06f, W_SQUARE, 0); END(SFX_EAT); }
  for (int n = 0; n < 4; n++) { BEGIN(.4f); for (int i = 0; i <= n + 1; i++) tone(523 * powf(1.26f, i), 523 * powf(1.26f, i), .08f, .06f, W_SQUARE, i * .06f); END(SFX_LINE); }
  BEGIN(.12f); tone(300, 700, .1f, .05f, W_SQUARE, 0); END(SFX_JUMP);
  BEGIN(.04f); tone(900, 900, .025f, .03f, W_SQUARE, 0); END(SFX_BLIP);
  BEGIN(.08f); tone(140, 120, .06f, .05f, W_TRI, 0); END(SFX_BLIP);
  build_music();
  /* a slow low drone: two detuned tones, a rumble that swells and fades, loops cleanly */
  { float len = 8; acc_begin(len + .05f);
    int n = (int)(len * AUDIO_RATE); double p1 = 0, p2 = 0, p3 = 0; float lp = 0;
    for (int i = 0; i < n; i++) { float t = (float)i / AUDIO_RATE, sw = .5f - .5f * cosf(t / len * 2 * (float)M_PI);
      p1 += 55.0 / AUDIO_RATE; p2 += 55.6 / AUDIO_RATE; p3 += 82.4 / AUDIO_RATE;
      float a = (float)(fmod(p1, 1) < .5 ? fmod(p1, 1) * 4 - 1 : 3 - fmod(p1, 1) * 4), b = (float)(fmod(p2, 1) < .5 ? fmod(p2, 1) * 4 - 1 : 3 - fmod(p2, 1) * 4);
      float c = sinf((float)(p3 * 2 * M_PI)) * .3f * sw; lp += ((frand() * 2 - 1) - lp) * .01f;
      acc[i] = (a + b) * .09f + c * .1f + lp * .5f * sw; }
    accN = n; int16_t *p = plat_pcm_alloc(accN);
    if (p) { for (int i = 0; i < accN; i++) p[i] = (int16_t)(tanhf(acc[i] * 2.f) * 30000); plat_pcm_ready(p, accN); }
    free(acc); DRONE.pcm = p; DRONE.n = accN; }
}
extern bool DEMO;
void sfx_n(int id, int n) {
  if (DEMO) return;
  if (id < 0 || id >= SFX_COUNT || !nvar[id] || vol <= 0) return;
  if (n < 0) n = 0; if (n >= nvar[id]) n = nvar[id] - 1;
  Snd *s = &S[id][n]; if (s->pcm) plat_play(s->pcm, s->n, vol);
}
void sfx(int id) { sfx_n(id, id == SFX_FLAP ? irand(nvar[SFX_FLAP]) : 0); }
void sfx_volume(float v) { vol = v; }
void music(bool on) {
  if (on == musOn) return; musOn = on;
  Snd *m = track ? &DRONE : &MUS;
  plat_music(on && m->pcm && mvol > 0 ? m->pcm : NULL, m->n, mvol);
}
void music_volume(float v) { mvol = v; if (musOn) { musOn = false; music(true); } }
void music_track(int t) { if (t == track) return; track = t; if (musOn) { musOn = false; music(true); } }
