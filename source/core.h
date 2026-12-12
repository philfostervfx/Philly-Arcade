/* Philly Arcade — shared types for every part of the app.
   Everything in source/ except platform_3ds.c is plain C, so the same game code also runs in the PC test harness. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---------- vertices and batches ---------- */
typedef struct { float x, y, z, r, g, b, a; } Vtx;          /* one vertex: position + color (matches the shader inputs) */
typedef struct { Vtx *v; int n, cap; } Batch;
typedef struct { float r, g, b; } Col;

static inline Col rgb(uint32_t hex) { Col c = {((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f}; return c; }
static inline uint32_t col_hex(Col c) { return ((uint32_t)(c.r * 255 + .5f) << 16) | ((uint32_t)(c.g * 255 + .5f) << 8) | (uint32_t)(c.b * 255 + .5f); }

/* ---------- brand colors and themes ---------- */
#define C_YEL   0xFFF000
#define C_PINK  0xFF0098
#define C_BLUE  0x00C9FF
#define C_INK   0x000000
#define C_RED   0xFF0033
#define C_GREEN 0x00A650
#define C_WHITE 0xFFFFFF

typedef struct { const char *name; uint32_t bg, ink, pink, blue, paper; } Theme;
extern const Theme THEMES[];
extern const int THEME_COUNT;
extern const Theme *TH;                 /* the active theme */

/* ---------- input ---------- */
enum {
  K_A = 1 << 0, K_B = 1 << 1, K_X = 1 << 2, K_Y = 1 << 3, K_L = 1 << 4, K_R = 1 << 5, K_ZL = 1 << 6, K_ZR = 1 << 7,
  K_START = 1 << 8, K_SELECT = 1 << 9, K_UP = 1 << 10, K_DOWN = 1 << 11, K_LEFT = 1 << 12, K_RIGHT = 1 << 13,
};
typedef struct {
  uint32_t down, held, up;             /* buttons pressed this frame / held / released */
  bool touching, touchDown, touchUp;   /* bottom screen */
  int tx, ty;                          /* touch position in bottom-screen pixels (320 x 240) */
  float cx, cy;                        /* C-stick, -1..1 (New 3DS) */
  float ax, ay, az; bool hasAccel;     /* accelerometer, normalized */
  float slider;                        /* 3D slider 0..1 */
} Input;

/* ---------- random ---------- */
extern uint32_t rng_state;
static inline uint32_t rnd_u32(void) { uint32_t x = rng_state; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return rng_state = x; }
static inline float frand(void) { return (rnd_u32() >> 8) * (1.f / 16777216.f); }   /* 0 <= r < 1 */
static inline int irand(int n) { return n > 0 ? (int)(frand() * n) : 0; }

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

/* ---------- screens ---------- */
#define TOP_W 400
#define TOP_H 240
#define BOT_W 320
#define BOT_H 240
#define VH 600.f            /* the top screen is always 600 game units tall, like the web games */
#define VW 1000.f           /* ... and 1000 wide (400 x 240 screen) */
#define CAM_D 10.f          /* camera distance from the screen plane, in world units (1 world unit = 100 game units) */

/* ---------- things the platform layer provides ---------- */
int16_t *plat_pcm_alloc(int samples);                 /* memory the sound chip can read */
void plat_pcm_ready(int16_t *pcm, int samples);       /* flush after writing */
void plat_play(const int16_t *pcm, int samples, float vol);
void plat_music(const int16_t *pcm, int samples, float vol);   /* loops; NULL stops */
bool plat_save(const char *text);
char *plat_load(void);                                /* malloc'd, or NULL */
const char *plat_username(void);                      /* the system's user name in capitals, or "" */
void plat_clock(int *hour, int *minute);              /* local time, 24-hour */
int plat_day(void);                                   /* days since 1970, local */
#define AUDIO_RATE 22050
