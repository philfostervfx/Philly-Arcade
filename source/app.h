#pragma once
#include "core.h"

typedef struct {
  Batch top, bot;              /* storage is set up by the platform; app_frame fills them */
  uint32_t clearTop, clearBot; /* background colors 0xRRGGBB */
  float yaw, pitch;            /* camera look angles (radians) */
  float shx, shy;              /* screen shake offset (world units) */
  float depth;                 /* stereo strength: 0 = flat ... 1.5 = high (times the 3D slider) */
  bool quit;
  bool shot;                   /* save a screenshot of the top screen after this frame */
  int layout;                  /* browser build: how to show this frame (LAYOUT_ONE / LAYOUT_SPLIT); the 3DS ignores it */
} Frame;
enum { LAYOUT_DUAL, LAYOUT_ONE, LAYOUT_SPLIT };
extern bool ONE;               /* browser build: this frame is one screen; touch is in 1000 x 600 game units and the bottom batch is an overlay */
extern int SHOT_DONE;          /* set by the platform: the screenshot number saved, or -1 if it failed */

void app_init(void);
void app_frame(const Input *in, float dt, Frame *f);
void app_exit(void);           /* saves */
