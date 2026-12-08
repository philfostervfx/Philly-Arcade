#pragma once
#include "core.h"

enum {
  SFX_FLAP, SFX_POINT, SFX_GRAB, SFX_CRASH, SFX_CLICK, SFX_REWIND, SFX_CUT, SFX_MILE, SFX_FLIP_UP, SFX_FLIP_DOWN,
  SFX_DROP, SFX_SLICE, SFX_PERFECT, SFX_BONUS, SFX_GROW,
  SFX_OPEN, SFX_SWEEP, SFX_STAR, SFX_CLEAR, SFX_FLAG,
  SFX_MOVE, SFX_SELECT, SFX_BACK,
  SFX_TONE, SFX_SHOOT, SFX_BOOM, SFX_BOUNCE, SFX_EAT, SFX_LINE, SFX_JUMP, SFX_BLIP,
  SFX_COUNT
};
void sfx_init(void);
void sfx(int id);                 /* play */
void sfx_n(int id, int n);        /* variant (perfect streak, sweeper number) */
void sfx_volume(float v);         /* 0..1 */
void music(bool on);
void music_volume(float v);
void music_track(int t);          /* 0 = the menu tune, 1 = a low drone */
