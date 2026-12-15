/* Philly Arcade — 3DS platform layer: GPU (citro3d) with stereoscopic 3D, both screens, touch, buttons,
   C-stick, accelerometer tilt, DSP sound and SD card saves. Everything else lives in the portable game code. */
#ifdef __3DS__
#include <3ds.h>
#include <citro3d.h>
#include <sys/stat.h>
#include <time.h>
#include "app.h"
#include "vshader_shbin.h"

#define DISPLAY_TRANSFER_FLAGS \
  (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | \
   GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | \
   GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

#define TOP_CAP 140000
#define BOT_CAP 30000
#define SAVE_DIR "sdmc:/3ds/PhillyArcade"
#define SAVE_PATH SAVE_DIR "/save.ini"

static DVLB_s *vshader_dvlb;
static shaderProgram_s program;
static int uLoc_projection, uLoc_modelView;
static Vtx *vbuf[2];

/* ---------------- sound ---------------- */
static bool audioOk = false;
static ndspWaveBuf wbuf[16];
static int nextCh = 1;
int16_t *plat_pcm_alloc(int n) { return n > 0 ? (int16_t *)linearAlloc(sizeof(int16_t) * n) : NULL; }
void plat_pcm_ready(int16_t *p, int n) { if (p) DSP_FlushDataCache(p, sizeof(int16_t) * n); }
static void set_vol(int ch, float v) { float mix[12]; memset(mix, 0, sizeof mix); mix[0] = mix[1] = v; ndspChnSetMix(ch, mix); }
void plat_play(const int16_t *pcm, int n, float vol) {
  if (!audioOk || !pcm || n <= 0) return;
  int ch = nextCh; nextCh = nextCh >= 15 ? 1 : nextCh + 1;
  ndspChnWaveBufClear(ch); set_vol(ch, vol);
  memset(&wbuf[ch], 0, sizeof wbuf[ch]);
  wbuf[ch].data_vaddr = pcm; wbuf[ch].nsamples = n; wbuf[ch].looping = false;
  ndspChnWaveBufAdd(ch, &wbuf[ch]);
}
void plat_music(const int16_t *pcm, int n, float vol) {
  if (!audioOk) return;
  ndspChnWaveBufClear(0);
  if (!pcm || n <= 0 || vol <= 0) return;
  set_vol(0, vol);
  memset(&wbuf[0], 0, sizeof wbuf[0]);
  wbuf[0].data_vaddr = pcm; wbuf[0].nsamples = n; wbuf[0].looping = true;
  ndspChnWaveBufAdd(0, &wbuf[0]);
}
static void audio_init(void) {
  audioOk = R_SUCCEEDED(ndspInit());      /* needs the DSP firmware dump (run DSP1 once) */
  if (!audioOk) return;
  ndspSetOutputMode(NDSP_OUTPUT_STEREO);
  for (int ch = 0; ch < 16; ch++) {
    ndspChnReset(ch); ndspChnSetInterp(ch, NDSP_INTERP_LINEAR); ndspChnSetRate(ch, AUDIO_RATE);
    ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16); set_vol(ch, 1);
  }
}

/* ---------------- screenshots: ZL saves the top screen to the SD card ---------------- */
int SHOT_DONE = 0;
static void save_shot(void) {
  mkdir("sdmc:/3ds", 0777); mkdir(SAVE_DIR, 0777); char dir[96]; snprintf(dir, sizeof dir, "%s/screenshots", SAVE_DIR); mkdir(dir, 0777);
  int n = 1; char path[128]; for (; n < 1000; n++) { snprintf(path, sizeof path, "%s/shot_%03d.bmp", dir, n); FILE *t = fopen(path, "rb"); if (!t) break; fclose(t); }
  u16 fw, fh; u8 *fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, &fw, &fh); int bpp = gspGetBytesPerPixel(gfxGetScreenFormat(GFX_TOP));
  FILE *f = fopen(path, "wb"); if (!f || !fb) { if (f) fclose(f); SHOT_DONE = -1; return; }
  int W = 400, H = 240, row = W * 3, size = 54 + row * H;
  u8 hd[54] = {'B', 'M'}; *(u32 *)(hd + 2) = size; *(u32 *)(hd + 10) = 54; *(u32 *)(hd + 14) = 40; *(s32 *)(hd + 18) = W; *(s32 *)(hd + 22) = H; *(u16 *)(hd + 26) = 1; *(u16 *)(hd + 28) = 24; *(u32 *)(hd + 34) = row * H;
  fwrite(hd, 1, 54, f);
  static u8 line[400 * 3];
  for (int y = H - 1; y >= 0; y--) {          /* BMP rows go bottom to top; the framebuffer is stored in columns, bottom to top */
    for (int x = 0; x < W; x++) { const u8 *p = fb + (x * 240 + (239 - y)) * bpp; line[x * 3] = p[bpp == 4 ? 1 : 0]; line[x * 3 + 1] = p[bpp == 4 ? 2 : 1]; line[x * 3 + 2] = p[bpp == 4 ? 3 : 2]; }
    fwrite(line, 1, row, f); }
  fclose(f); SHOT_DONE = n;
}

/* ---------------- saves ---------------- */
bool plat_save(const char *text) {
  mkdir("sdmc:/3ds", 0777); mkdir(SAVE_DIR, 0777);
  FILE *f = fopen(SAVE_PATH, "w"); if (!f) return false;
  fputs(text, f); fclose(f); return true;
}
const char *plat_username(void) {
  static char name[16]; static bool done = false;
  if (done) return name; done = true;
  u16 buf[16] = {0};
  if (R_SUCCEEDED(cfguInit())) { CFGU_GetConfigInfoBlk2(0x1C, 0x000A0000, (u8 *)buf); cfguExit(); }
  int n = 0;
  for (int i = 0; i < 10 && buf[i] && n < 12; i++) { u16 c = buf[i];
    if (c >= 'a' && c <= 'z') c -= 32;
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ') name[n++] = (char)c; }
  while (n > 0 && name[n - 1] == ' ') n--;
  name[n] = 0; return name;
}
int plat_day(void) { return (int)(time(NULL) / 86400); }
void plat_clock(int *h, int *m) { time_t t = time(NULL); struct tm *lt = localtime(&t); *h = lt ? lt->tm_hour : 12; *m = lt ? lt->tm_min : 0; }
char *plat_load(void) {
  FILE *f = fopen(SAVE_PATH, "r"); if (!f) return NULL;
  /* read the whole file, however big it has grown (2.0 saves are bigger: skill trees, high score tables) */
  fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET); if (sz < 0) sz = 0; if (sz > 1 << 20) sz = 1 << 20;
  char *buf = malloc((size_t)sz + 1); if (!buf) { fclose(f); return NULL; }
  size_t n = fread(buf, 1, (size_t)sz, f); fclose(f); buf[n] = 0; return buf;
}

/* ---------------- main ---------------- */
int main(int argc, char **argv) {
  (void)argc; (void)argv;
  gfxInitDefault();
  gfxSet3D(true);
  osSetSpeedupEnable(true);               /* New 3DS: 804 MHz + L2 cache */
  C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 4);

  C3D_RenderTarget *left = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
  C3D_RenderTarget *right = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
  C3D_RenderTarget *bottom = C3D_RenderTargetCreate(240, 320, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
  C3D_RenderTargetSetOutput(left, GFX_TOP, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);
  C3D_RenderTargetSetOutput(right, GFX_TOP, GFX_RIGHT, DISPLAY_TRANSFER_FLAGS);
  C3D_RenderTargetSetOutput(bottom, GFX_BOTTOM, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

  vshader_dvlb = DVLB_ParseFile((u32 *)vshader_shbin, vshader_shbin_size);
  shaderProgramInit(&program);
  shaderProgramSetVsh(&program, &vshader_dvlb->DVLE[0]);
  C3D_BindProgram(&program);
  uLoc_projection = shaderInstanceGetUniformLocation(program.vertexShader, "projection");
  uLoc_modelView = shaderInstanceGetUniformLocation(program.vertexShader, "modelView");

  C3D_AttrInfo *attr = C3D_GetAttrInfo();
  AttrInfo_Init(attr);
  AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);   /* v0 = position */
  AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 4);   /* v1 = color */

  C3D_TexEnv *env = C3D_GetTexEnv(0);
  C3D_TexEnvInit(env);
  C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
  C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
  C3D_CullFace(GPU_CULL_NONE);

  vbuf[0] = linearAlloc(sizeof(Vtx) * (TOP_CAP + BOT_CAP));
  vbuf[1] = linearAlloc(sizeof(Vtx) * (TOP_CAP + BOT_CAP));

  HIDUSER_EnableAccelerometer();
  audio_init();
  app_init();

  C3D_Mtx projBot, ident;
  Mtx_OrthoTilt(&projBot, 0.0f, 320.0f, 240.0f, 0.0f, -1.0f, 1.0f, true);
  Mtx_Identity(&ident);
  const float fovy = 2.f * atanf(.3f);         /* the screen plane (z = 0) exactly fills the view */

  u64 lastMs = osGetTime(); int cur = 0;
  float sax = 0, say = -1, saz = 0; bool accelSeen = false;
  while (aptMainLoop()) {
    hidScanInput();
    u32 kd = hidKeysDown(), kh = hidKeysHeld(), ku = hidKeysUp();
    Input in; memset(&in, 0, sizeof in);
    #define MAP(k3, kk) do { if (kd & (k3)) in.down |= (kk); if (kh & (k3)) in.held |= (kk); if (ku & (k3)) in.up |= (kk); } while (0)
    MAP(KEY_A, K_A); MAP(KEY_B, K_B); MAP(KEY_X, K_X); MAP(KEY_Y, K_Y); MAP(KEY_L, K_L); MAP(KEY_R, K_R);
    MAP(KEY_ZL, K_ZL); MAP(KEY_ZR, K_ZR); MAP(KEY_START, K_START); MAP(KEY_SELECT, K_SELECT);
    MAP(KEY_UP, K_UP); MAP(KEY_DOWN, K_DOWN); MAP(KEY_LEFT, K_LEFT); MAP(KEY_RIGHT, K_RIGHT);
    if (kh & KEY_TOUCH) { touchPosition tp; hidTouchRead(&tp); in.tx = tp.px; in.ty = tp.py; in.touching = true; }
    in.touchDown = (kd & KEY_TOUCH) != 0; in.touchUp = (ku & KEY_TOUCH) != 0;
    circlePosition cs; hidCstickRead(&cs);
    in.cx = clampf(cs.dx / 150.f, -1, 1); in.cy = clampf(cs.dy / 150.f, -1, 1);
    if (fabsf(in.cx) < .12f) in.cx = 0; if (fabsf(in.cy) < .12f) in.cy = 0;
    accelVector av; hidAccelRead(&av);
    float L = sqrtf((float)av.x * av.x + (float)av.y * av.y + (float)av.z * av.z);
    if (L > 50) { float k = .25f; sax += (av.x / L - sax) * k; say += (av.y / L - say) * k; saz += (av.z / L - saz) * k; accelSeen = true; }
    in.ax = sax; in.ay = say; in.az = saz; in.hasAccel = accelSeen;
    in.slider = osGet3DSliderState();

    u64 now = osGetTime(); float dt = (now - lastMs) / 1000.f; lastMs = now;
    if (dt > .033f) dt = .033f; if (dt <= 0) dt = 1 / 60.f;

    Frame f; memset(&f, 0, sizeof f);
    f.top.v = vbuf[cur]; f.top.cap = TOP_CAP; f.bot.v = vbuf[cur] + TOP_CAP; f.bot.cap = BOT_CAP;
    app_frame(&in, dt, &f);
    if (f.quit) break;
    if (f.top.n) GSPGPU_FlushDataCache(f.top.v, sizeof(Vtx) * f.top.n);
    if (f.bot.n) GSPGPU_FlushDataCache(f.bot.v, sizeof(Vtx) * f.bot.n);

    float iod = f.depth * in.slider * .5f;
    C3D_Mtx view; Mtx_Identity(&view);
    Mtx_Translate(&view, f.shx, f.shy, -CAM_D, true);
    Mtx_RotateX(&view, f.pitch, true);
    Mtx_RotateY(&view, f.yaw, true);

    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C3D_BufInfo *bi = C3D_GetBufInfo(); BufInfo_Init(bi); BufInfo_Add(bi, vbuf[cur], sizeof(Vtx), 2, 0x10);

    u32 ct = (f.clearTop << 8) | 0xFF, cb = (f.clearBot << 8) | 0xFF;
    /* no depth test: shapes are drawn back to front, like the bottom screen. Depth only places them for the 3D effect.
       (With a depth test, two shapes at the same depth, like text on a button, fought each other and showed as noise.) */
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    for (int eye = 0; eye < (iod > 0.001f ? 2 : 1); eye++) {
      C3D_RenderTarget *t = eye ? right : left;
      C3D_RenderTargetClear(t, C3D_CLEAR_ALL, ct, 0);
      C3D_FrameDrawOn(t);
      C3D_Mtx proj; Mtx_PerspStereoTilt(&proj, fovy, C3D_AspectRatioTop, 5.f, 20.f, eye ? iod : -iod, CAM_D, false);   /* near/far hug the scene: the GPU's 24-bit depth needs it, or layered shapes shimmer */
      C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_projection, &proj);
      C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_modelView, &view);
      if (f.top.n >= 3) C3D_DrawArrays(GPU_TRIANGLES, 0, f.top.n - f.top.n % 3);
    }
    C3D_RenderTargetClear(bottom, C3D_CLEAR_ALL, cb, 0);
    C3D_FrameDrawOn(bottom);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_projection, &projBot);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_modelView, &ident);
    if (f.bot.n >= 3) C3D_DrawArrays(GPU_TRIANGLES, TOP_CAP, f.bot.n - f.bot.n % 3);
    C3D_FrameEnd(0);
    if (f.shot) save_shot();
    cur ^= 1;
  }

  app_exit();
  if (audioOk) ndspExit();
  linearFree(vbuf[0]); linearFree(vbuf[1]);
  shaderProgramFree(&program);
  DVLB_Free(vshader_dvlb);
  C3D_RenderTargetDelete(left); C3D_RenderTargetDelete(right); C3D_RenderTargetDelete(bottom);
  C3D_Fini();
  gfxExit();
  return 0;
}
#endif
