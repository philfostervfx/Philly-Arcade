/* Philly Arcade — menus, settings, pause, camera and the frame loop around the three games. */
#include "app.h"
#include "game.h"

const GameDef *const GAMES[GAME_COUNT] = {&GAME_FLAPPY, &GAME_STACK, &GAME_SWEEP};

enum { ST_MENU, ST_GAME, ST_PAUSE, ST_SETTINGS, ST_ABOUT };
static int state = ST_MENU, menuSel = 0, lastGame = 0, gameId = 0, pauseSel = 0;
static float T = 0, carX = 0, stateT = 0;
static int setTab = 0, setRow = 0, setScroll = 0, setFrom = ST_MENU, confirmRow = -1; static float confirmT = 0;
static int snapshot[SET_COUNT];
static bool dirty = false;
/* camera */
static float baseRoll, basePitch, tiltYaw, tiltPitch, stickYaw, stickPitch; static bool tiltInit = false;

/* ---------------- shared pieces ---------------- */
void backdrop(float t, float scroll) {
  Col bg = cBG(), ink = cINK(), tint = {lerpf(bg.r, ink.r, .08f), lerpf(bg.g, ink.g, .08f), lerpf(bg.b, ink.b, .08f)};
  static const struct { float x, y, s; int kind; float layer; } F[] = {
    {80, 120, 120, 0, 1}, {300, 470, 90, 1, 0}, {520, 160, 140, 2, 1}, {760, 420, 110, 0, 0}, {980, 110, 100, 3, 1},
    {1180, 470, 130, 1, 1}, {1400, 230, 90, 2, 0}, {170, 330, 70, 3, 0}, {640, 560, 80, 1, 1}, {1300, 40, 70, 0, 0},
    {880, 270, 60, 4, 1}, {420, 60, 60, 4, 0}, {1080, 340, 70, 4, 0},
  };
  const float WRAP = 1600;
  for (size_t i = 0; i < sizeof F / sizeof F[0]; i++) {
    float z = F[i].layer ? -7.f : -3.5f, par = F[i].layer ? .12f : .3f;
    float x = fmodf(F[i].x - scroll * par, WRAP); if (x < -200) x += WRAP; x -= 300;
    float y = F[i].y + sinf(t * .6f + i) * 6;
    pen_depth(z, .2f);
    switch (F[i].kind) {
      case 0: shape(&MESH_X, x, y, F[i].s, 0, tint, false, 0); break;                                 /* X's only slide */
      case 1: shape(&MESH_STAR, x, y, F[i].s, t * .25f + i, tint, false, 0); break;
      case 2: shape(&MESH_TRI, x, y, F[i].s, (float)M_PI, tint, false, 0); break;                      /* points the way it moves */
      case 3: shape(&MESH_BOLT, x, y, F[i].s, 0, tint, false, 0); break;
      default: fill_rrect(x - F[i].s / 2, y - F[i].s / 2, F[i].s, F[i].s, F[i].s * .18f, tint); break;
    }
  }
}
/* a little picture of each game; works on both screens */
static void game_icon(int g, float x, float y, float size, float t, bool top) {
  Col ink = cINK(); float k = size / 100;
  float z = pen_z(), d = pen_thick();
  if (g == G_FLAPPY) {
    float c = 17 * k;                             /* two columns of pixels with a gap, the star in between */
    for (int s = -1; s <= 1; s += 2) {
      float cx = x + s * 42 * k - c / 2, gap = s < 0 ? -12 * k : 10 * k;
      for (float cy = y - 52 * k; cy + c <= y + gap - 22 * k + .5f; cy += c) pixel_cube(cx, cy + 1.5f * k, c - 3 * k, 3 * k, ink, false);
      for (float cy = y + 52 * k - c; cy >= y + gap + 22 * k - .5f; cy -= c) pixel_cube(cx, cy + 1.5f * k, c - 3 * k, 3 * k, ink, false);
    }
    if (top) pen_depth(z + .15f, d * .7f);
    shape(&MESH_STAR, x, y - 2 * k, 40 * k, t * 1.6f, ink, false, 0);
  } else if (g == G_STACK) {
    static const int W[4] = {5, 4, 4, 3}, X0[4] = {0, 1, 0, 1};
    float c = 16 * k;
    for (int r = 0; r < 4; r++) for (int i = 0; i < W[r]; i++) {
      Col col = r == 2 ? cPINK() : ink;
      pixel_cube(x - 2.5f * c + (X0[r] + i) * c + 1.5f * k, y + 1.5f * c - r * c - c / 2 + 1.5f * k, c - 3 * k, 3 * k, col, false);
    }
    float sl = sinf(t * 2) * .5f + .5f;     /* the moving block */
    pixel_cube(x - 2.5f * c + sl * 2 * c + 1.5f * k, y - 2.5f * c - c / 2 + 1.5f * k, 3 * c - 3 * k, 3 * k, ink, false);
  } else {
    float c = 28 * k;
    for (int r = 0; r < 3; r++) for (int i = 0; i < 3; i++) {
      float cx = x + (i - 1) * c, cy = y + (r - 1) * c; int id = r * 3 + i;
      if (id == 0 || id == 4 || id == 8) { char b[2] = {(char)('1' + (id == 4)), 0}; if (top) pen_depth(z, d * .4f); text_c(b, cx, cy, c / 11, id == 4 ? cPINK() : ink, NULL); pen_depth(z, d); }
      else { fill_rrect(cx - c * .42f, cy - c * .42f, c * .84f, c * .84f, c * .14f, ink);
        if (id == 5) { if (top) pen_depth(z + .03f, .05f); shape(&MESH_X, cx, cy, c * .55f, 0, rgb(C_BLUE), false, 0); pen_depth(z, d); } }
    }
  }
}
static bool hit(const Input *in, float x, float y, float w, float h) { return in->touchDown && in->tx >= x && in->tx < x + w && in->ty >= y && in->ty < y + h; }
static void button(float x, float y, float w, float h, const char *label, bool sel, float u) {
  Col ink = cINK(), bg = cBG();
  if (sel) fill_rrect(x, y, w, h, 6, ink); else stroke_rrect(x + 1, y + 1, w - 2, h - 2, 6, 2, ink);
  text_c(label, x + w / 2, y + h / 2, u, sel ? bg : ink, NULL);
}
static void pause_button(void) {
  Col ink = cINK(); stroke_rrect(286, 4, 30, 24, 5, 2, ink); fill_rect(295, 10, 4, 12, ink); fill_rect(303, 10, 4, 12, ink);
}

/* ---------------- state changes ---------------- */
static void go(int s) { state = s; stateT = 0; }
static void start_game(int g) {
  gameId = lastGame = g; GAMES[g]->start(); go(ST_GAME); music(false); sfx(SFX_SELECT); settings_save();
}
static void open_settings(int tab, int from) {
  setTab = tab; setRow = 0; setScroll = 0; setFrom = from; confirmRow = -1; memcpy(snapshot, SET, sizeof SET); go(ST_SETTINGS); sfx(SFX_SELECT);
}
static void close_settings(void) {
  settings_save(); sfx(SFX_BACK);
  if (setFrom == ST_PAUSE) {
    const SetTab *tb = &SETTABS[gameId + 1]; bool changed = false;
    for (int i = tb->first; i <= tb->last; i++) if (SET[i] != snapshot[i]) changed = true;
    if (changed) { GAMES[gameId]->start(); go(ST_GAME); } else go(ST_PAUSE);
  } else go(ST_MENU);
}

/* ---------------- main menu ---------------- */
static const char *MENU_BTN[3] = {"SETTINGS", "ABOUT", "QUIT"};
static void menu_update(const Input *in, Frame *f) {
  int prev = menuSel;
  if (in->down & K_DOWN) menuSel = menuSel < 2 ? menuSel + 1 : menuSel < 3 ? 3 : menuSel;
  if (in->down & K_UP) menuSel = menuSel >= 3 ? 2 : menuSel > 0 ? menuSel - 1 : 0;
  if (in->down & K_RIGHT) menuSel = menuSel < 3 ? (menuSel + 1) % 3 : menuSel < 5 ? menuSel + 1 : 5;
  if (in->down & K_LEFT) menuSel = menuSel < 3 ? (menuSel + 2) % 3 : menuSel > 3 ? menuSel - 1 : 3;
  if (menuSel != prev) sfx(SFX_MOVE);
  if (menuSel < 3) lastGame = menuSel;
  int act = -1;
  if (in->down & (K_A | K_START)) act = menuSel;
  for (int i = 0; i < 3; i++) if (hit(in, 8, 30 + i * 48, 304, 44)) act = i;
  for (int i = 0; i < 3; i++) if (hit(in, 8 + i * 104, 178, 96, 30)) act = 3 + i;
  if (in->down & K_SELECT) act = 5;
  if (act >= 0) {
    menuSel = act;
    if (act < 3) start_game(act);
    else if (act == 3) open_settings(0, ST_MENU);
    else if (act == 4) { go(ST_ABOUT); sfx(SFX_SELECT); }
    else f->quit = true;
  }
}
static void menu_top(void) {
  backdrop(T, T * 40);
  Col ink = cINK();
  pen_depth(.4f, .26f); text_c("PHILLY ARCADE", VW / 2, 84, 9, ink, NULL);
  carX += (lastGame - carX) * minf(1, .016f * 10);
  for (int g = 0; g < GAME_COUNT; g++) {
    float off = g - carX, x = VW / 2 + off * 330, sel = maxf(0, 1 - fabsf(off));
    float size = 150 + 110 * sel, z = -1.6f + 1.9f * sel;
    pen_depth(z, .34f * (size / 260));
    game_icon(g, x, 300, size, T, true);
  }
  char b[40]; const GameDef *g = GAMES[lastGame];
  pen_depth(.25f, .18f); text_c(g->title, VW / 2, 470, 6, ink, NULL);
  snprintf(b, sizeof b, "BEST %d", BEST[lastGame]); pen_depth(.1f, .1f); text_c(b, VW / 2, 528, 3, ink, NULL);
  /* arrows: play triangles pointing (and nudging) the way they go */
  float n = fmodf(T * 1.5f, 1) < .5f ? 0 : 8; pen_depth(.2f, .2f);
  shape(&MESH_TRI, 70 - n, 300, 60, (float)M_PI, ink, false, 0);
  shape(&MESH_TRI, VW - 70 + n, 300, 60, 0, ink, false, 0);
}
static void menu_bottom(void) {
  Col ink = cINK(), bg = cBG(); char b[48];
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  smiley(16, 14, 22, rgb(C_YEL), rgb(C_INK), rgb(C_PINK));
  text_at("PHILLY ARCADE", 32, 7, 2, ink);
  text_c("ZL/ZR: COLOR", 272, 14, 1, ink, NULL);
  for (int i = 0; i < 3; i++) {
    float y = 30 + i * 48; bool sel = menuSel == i;
    if (sel) fill_rrect(8, y, 304, 44, 8, ink); else stroke_rrect(9, y + 1, 302, 42, 8, 2, ink);
    if (sel) { /* icon in the card's colors */ const Theme *save = TH; static Theme inv; inv = *TH; inv.ink = TH->bg; inv.bg = TH->ink; TH = &inv; game_icon(i, 34, y + 22, 34, T, false); TH = save; }
    else game_icon(i, 34, y + 22, 34, T, false);
    text_at(GAMES[i]->title, 62, y + 9, 2, sel ? bg : ink);
    snprintf(b, sizeof b, "BEST %d    PLAYED %d", BEST[i], PLAYED[i]); text_at(b, 62, y + 29, 1, sel ? bg : ink);
    if (sel) { float n = fmodf(T * 1.5f, 1) < .5f ? 0 : 3; shape(&MESH_TRI, 292 + n, y + 22, 16, 0, bg, false, 0); }
  }
  for (int i = 0; i < 3; i++) button(8 + i * 104, 178, 96, 30, MENU_BTN[i], menuSel == 3 + i, 2);
  text_c("D-PAD: CHOOSE    A: PLAY    SELECT: QUIT", BOT_W / 2, 226, 1, ink, NULL);
}

/* ---------------- settings ---------------- */
#define ROWS_VIS 7
static int tab_rows(int t) { int n = SETTABS[t].last - SETTABS[t].first + 1; return t == 0 ? n + 2 : n; }   /* system tab: + two reset rows */
static int row_set(int t, int r) { int n = SETTABS[t].last - SETTABS[t].first + 1; return r < n ? SETTABS[t].first + r : -1; }
static void change(int s, int dir) {
  int c = SETDEF[s].count; SET[s] = (SET[s] + dir + c) % c; settings_apply(); dirty = true;
  if (s == S_MUSIC) { music(false); music(SET[S_MUSIC] > 0); }
  sfx(SFX_MOVE);
}
static void do_action(int t, int r) {
  int a = r - (SETTABS[t].last - SETTABS[t].first + 1);
  if (confirmRow != r) { confirmRow = r; confirmT = 3; sfx(SFX_CLICK); return; }
  if (a == 0) { for (int g = 0; g < GAME_COUNT; g++) BEST[g] = PLAYED[g] = 0; }
  else { int keepTheme = SET[S_THEME]; settings_defaults(); SET[S_THEME] = keepTheme; settings_apply(); music(false); music(true); }
  settings_save(); confirmRow = -1; sfx(SFX_CLEAR);
}
static void settings_update(const Input *in) {
  int n = tab_rows(setTab);
  if (confirmT > 0) { confirmT -= .016f; if (confirmT <= 0) confirmRow = -1; }
  if (in->down & (K_L | K_R)) { setTab = (setTab + (in->down & K_R ? 1 : 3)) % 4; setRow = 0; setScroll = 0; confirmRow = -1; sfx(SFX_MOVE); return; }
  if (in->down & K_DOWN) { setRow = (setRow + 1) % n; sfx(SFX_MOVE); }
  if (in->down & K_UP) { setRow = (setRow + n - 1) % n; sfx(SFX_MOVE); }
  int s = row_set(setTab, setRow);
  if (s >= 0 && (in->down & K_RIGHT)) change(s, 1);
  if (s >= 0 && (in->down & K_LEFT)) change(s, -1);
  if (in->down & K_A) { if (s >= 0) change(s, 1); else do_action(setTab, setRow); }
  if (in->down & (K_B | K_START)) { close_settings(); return; }
  if (in->touchDown) {
    for (int t = 0; t < 4; t++) if (hit(in, t * 80, 0, 80, 26)) { setTab = t; setRow = 0; setScroll = 0; confirmRow = -1; sfx(SFX_MOVE); return; }
    if (hit(in, 236, 212, 80, 26)) { close_settings(); return; }
    for (int v = 0; v < ROWS_VIS; v++) {
      int r = setScroll + v; if (r >= n) break;
      if (hit(in, 0, 30 + v * 25, BOT_W, 25)) {
        setRow = r; int ss = row_set(setTab, r);
        if (ss >= 0) { if (in->tx >= 180) change(ss, in->tx < 246 ? -1 : 1); else sfx(SFX_MOVE); }
        else do_action(setTab, r);
      }
    }
  }
  if (setRow < setScroll) setScroll = setRow;
  if (setRow >= setScroll + ROWS_VIS) setScroll = setRow - ROWS_VIS + 1;
}
static void settings_top(const Input *in) {
  backdrop(T, T * 30);
  Col ink = cINK(), bg = cBG(); char b[64];
  pen_depth(.1f, .1f); text_c(SETTABS[setTab].name, VW / 2, 50, 4, ink, NULL);
  int s = row_set(setTab, setRow);
  const char *label = s >= 0 ? SETDEF[s].label : (setRow - (SETTABS[setTab].last - SETTABS[setTab].first + 1) == 0 ? "RESET BEST SCORES" : "RESET SETTINGS");
  const char *help = s >= 0 ? SETDEF[s].help : "PRESS A TWICE TO CONFIRM";
  pen_depth(.3f, .22f); text_c(label, VW / 2, 170, minf(8, (VW - 80) / (float)text_width(label)), ink, NULL);
  if (s >= 0) { snprintf(b, sizeof b, "< %s >", SETDEF[s].opts[SET[s]]); pen_depth(.6f, .2f); text_c(b, VW / 2, 300, minf(9, (VW - 120) / (float)text_width(b)), bg, &ink); }
  else if (confirmRow == setRow) { pen_depth(.6f, .2f); Col red = rgb(C_RED); text_c("PRESS A AGAIN", VW / 2, 300, 7, rgb(C_YEL), &red); }
  pen_depth(.1f, .08f); text_c(help, VW / 2, 410, minf(3.5f, (VW - 60) / (float)text_width(help)), ink, NULL);
  /* depth demo: brand shapes floating at different depths */
  float depth = SET[S_3D] / 2.f;
  for (int i = 0; i < 5; i++) {
    float x = 180 + i * 160, y = 520 + sinf(T * 2 + i) * 8, z = (i - 2) * .5f * (s == S_3D ? 1.5f : .6f);
    pen_depth(z, .3f);
    const Mesh *m = i == 0 ? &MESH_STAR : i == 1 ? &MESH_X : i == 2 ? &MESH_TRI : i == 3 ? &MESH_BOLT : &MESH_STAR;
    Col c = i == 2 ? cPINK() : i == 4 ? cBLUE() : ink;
    shape(m, x, y, 80, i == 0 || i == 4 ? T + i : 0, c, false, 0);
  }
  if (s == S_3D && in->slider <= 0.01f && depth > 0) { pen_depth(.2f, .1f); text_c("RAISE THE 3D SLIDER", VW / 2, 590 - 20, 3, ink, NULL); }
}
static void settings_bottom(void) {
  Col ink = cINK(), bg = cBG(); char b[40];
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  for (int t = 0; t < 4; t++) {
    bool on = t == setTab; if (on) fill_rrect(t * 80 + 2, 2, 76, 24, 5, ink); else stroke_rrect(t * 80 + 3, 3, 74, 22, 5, 2, ink);
    text_c(SETTABS[t].name, t * 80 + 40, 14, minf(2, 68.f / text_width(SETTABS[t].name)), on ? bg : ink, NULL);
  }
  int n = tab_rows(setTab);
  for (int v = 0; v < ROWS_VIS; v++) {
    int r = setScroll + v; if (r >= n) break;
    float y = 30 + v * 25; bool sel = r == setRow; int s = row_set(setTab, r);
    if (sel) fill_rrect(2, y, BOT_W - 4, 24, 5, ink);
    Col tc = sel ? bg : ink;
    const char *label = s >= 0 ? SETDEF[s].label : (r - (SETTABS[setTab].last - SETTABS[setTab].first + 1) == 0 ? "RESET BEST SCORES" : "RESET SETTINGS");
    text_at(label, 8, y + 5, 2, tc);
    if (s >= 0) {
      const char *val = SETDEF[s].opts[SET[s]];
      shape(&MESH_TRI, 190, y + 12, 12, (float)M_PI, tc, false, 0); shape(&MESH_TRI, 302, y + 12, 12, 0, tc, false, 0);
      text_c(val, 246, y + 12, minf(2, 96.f / text_width(val)), tc, NULL);
    } else if (confirmRow == r) text_c("AGAIN!", 280, y + 12, 1, tc, NULL);
  }
  if (n > ROWS_VIS) { float h = 175.f * ROWS_VIS / n, y = 30 + 175.f * setScroll / n; fill_rrect(BOT_W - 4, y, 3, h, 1, ink); }
  snprintf(b, sizeof b, "L/R: TAB   D-PAD: CHANGE"); text_at(b, 8, 222, 1, ink);
  button(236, 212, 80, 26, "BACK", false, 2);
}

/* ---------------- pause ---------------- */
static const char *PAUSE_ITEMS[4] = {"RESUME", "RESTART", "SETTINGS", "QUIT TO MENU"};
static void pause_update(const Input *in) {
  int act = -1;
  if (in->down & K_DOWN) { pauseSel = (pauseSel + 1) % 4; sfx(SFX_MOVE); }
  if (in->down & K_UP) { pauseSel = (pauseSel + 3) % 4; sfx(SFX_MOVE); }
  if (in->down & K_A) act = pauseSel;
  if (in->down & (K_B | K_START)) act = 0;
  for (int i = 0; i < 4; i++) if (hit(in, 30, 40 + i * 44, 260, 38)) act = i;
  if (act == 0) { go(ST_GAME); sfx(SFX_CLICK); }
  else if (act == 1) { GAMES[gameId]->start(); go(ST_GAME); sfx(SFX_SELECT); }
  else if (act == 2) open_settings(gameId + 1, ST_PAUSE);
  else if (act == 3) { settings_save(); go(ST_MENU); menuSel = gameId; music(SET[S_MUSIC] > 0); sfx(SFX_BACK); }
}
static void pause_bottom(void) {
  Col ink = cINK(); fill_rect(0, 0, BOT_W, BOT_H, cBG());
  text_at("PAUSED", 10, 11, 2, ink); text_at(GAMES[gameId]->title, 310 - text_width(GAMES[gameId]->title) * 1.f, 14, 1, ink);
  for (int i = 0; i < 4; i++) button(30, 40 + i * 44, 260, 38, PAUSE_ITEMS[i], pauseSel == i, 2);
  text_c("B OR START: RESUME", BOT_W / 2, 226, 1, ink, NULL);
}

/* ---------------- about ---------------- */
static void about_top(void) {
  backdrop(T, T * 30);
  pen_depth(.4f, .3f); smiley(VW / 2, 230, 300, rgb(C_YEL), rgb(C_INK), rgb(C_PINK));
  Col ink = cINK();
  pen_depth(.2f, .15f); text_c("PHILLY ARCADE", VW / 2, 450, 7, ink, NULL);
  pen_depth(.05f, .08f); text_c("BY PHILLY FOSTER - PHILLYFOSTER.COM", VW / 2, 530, 3, ink, NULL);
}
static void about_bottom(void) {
  Col ink = cINK(); char b[64]; fill_rect(0, 0, BOT_W, BOT_H, cBG());
  text_at("ABOUT", 10, 10, 2, ink);
  const char *L[] = {"FLAPPY PHILLY: A, B, X, UP OR TAP TO FLAP", "PHILLY STACK: A, B, X, DOWN OR TAP TO DROP", "PHILLY SWEEPER: TAP A SQUARE, OR D-PAD + A",
                     "  Y OR X MARKS AN X. HOLD L OR R + TAP TO MARK", "START: PAUSE     ZL/ZR: CHANGE COLOR", "TILT THE 3DS OR USE THE C-STICK TO LOOK AROUND",
                     "RAISE THE 3D SLIDER FOR DEPTH"};
  for (int i = 0; i < 7; i++) text_at(L[i], 10, 36 + i * 14, 1, ink);
  int tot = 0; for (int g = 0; g < GAME_COUNT; g++) tot += PLAYED[g];
  snprintf(b, sizeof b, "GAMES PLAYED: %d", tot); text_at(b, 10, 146, 2, ink);
  for (int g = 0; g < GAME_COUNT; g++) { snprintf(b, sizeof b, "%s  BEST %d", GAMES[g]->title, BEST[g]); text_at(b, 10, 168 + g * 12, 1, ink); }
  button(236, 208, 80, 28, "BACK", false, 2);
}

/* ---------------- camera ---------------- */
static void camera(const Input *in, float dt, Frame *f) {
  float ty = 0, tp = 0;
  if (SET[S_TILT] && in->hasAccel) {
    float roll = in->ax, pit = atan2f(in->ay, in->az);
    if (!tiltInit) { baseRoll = roll; basePitch = pit; tiltInit = true; }
    float follow = minf(1, dt * .5f); baseRoll += (roll - baseRoll) * follow; basePitch += (pit - basePitch) * follow;   /* slowly re-centres */
    float dp = pit - basePitch; if (dp > (float)M_PI) dp -= 2 * (float)M_PI; if (dp < -(float)M_PI) dp += 2 * (float)M_PI;
    float sg = SET[S_TILT] == 2 ? -1.f : 1.f;
    ty = clampf((roll - baseRoll) * 1.1f, -.3f, .3f) * sg; tp = clampf(dp * .7f, -.22f, .22f) * sg;
  }
  tiltYaw += (ty - tiltYaw) * minf(1, dt * 8); tiltPitch += (tp - tiltPitch) * minf(1, dt * 8);
  float sy = SET[S_CSTICK] ? in->cx * .35f : 0, spi = SET[S_CSTICK] ? -in->cy * .25f : 0;
  stickYaw += (sy - stickYaw) * minf(1, dt * 6); stickPitch += (spi - stickPitch) * minf(1, dt * 6);
  f->yaw = tiltYaw + stickYaw; f->pitch = tiltPitch + stickPitch;
}

/* ---------------- frame ---------------- */
void app_init(void) {
  gfx_init(); sfx_init(); settings_load(); settings_apply();
  rng_state ^= (uint32_t)(BEST[0] * 2654435761u + PLAYED[1] * 40503u + 12345);
  music(SET[S_MUSIC] > 0);
}
void app_exit(void) { settings_save(); }
void app_frame(const Input *in0, float dt, Frame *f) {
  Input in = *in0; T += dt; stateT += dt; f->quit = false;
  if (in.down & (K_ZL | K_ZR)) { SET[S_THEME] = (SET[S_THEME] + (in.down & K_ZR ? 1 : THEME_COUNT - 1)) % THEME_COUNT; settings_apply(); dirty = true; sfx(SFX_CLICK); }
  camera(&in, dt, f);
  f->shx = f->shy = 0;
  switch (state) {
    case ST_MENU: menu_update(&in, f); break;
    case ST_ABOUT: if ((in.down & (K_B | K_A | K_START)) || hit(&in, 236, 208, 80, 28)) { go(ST_MENU); sfx(SFX_BACK); } break;
    case ST_SETTINGS: settings_update(&in); break;
    case ST_PAUSE: pause_update(&in); break;
    case ST_GAME: {
      const GameDef *g = GAMES[gameId];
      if ((in.down & K_START) || hit(&in, 280, 0, 40, 32)) { if (in.touchDown) in.touchDown = false; pauseSel = 0; go(ST_PAUSE); sfx(SFX_CLICK); break; }
      if ((in.down & (K_L | K_R)) && gameId != G_SWEEP) { SET[S_THEME] = (SET[S_THEME] + (in.down & K_R ? 1 : THEME_COUNT - 1)) % THEME_COUNT; settings_apply(); dirty = true; }
      if (in.down & K_SELECT) { settings_save(); go(ST_MENU); menuSel = gameId; music(SET[S_MUSIC] > 0); sfx(SFX_BACK); break; }
      g->update(&in, dt);
      if (SET[S_SHAKE]) { float s = g->shake(); if (s > 0) { f->shx = (frand() - .5f) * s * .01f; f->shy = (frand() - .5f) * s * .01f; } }
      break;
    }
  }
  if (state == ST_GAME || state == ST_PAUSE) { float y = 0, p = 0; if (GAMES[gameId]->camera) GAMES[gameId]->camera(T, &y, &p); f->yaw += y; f->pitch += p; }
  if (dirty && state != ST_SETTINGS) { settings_save(); dirty = false; }

  /* draw */
  f->clearTop = f->clearBot = TH->bg;
  f->depth = SET[S_3D] * .5f;
  pen_begin(&f->top, true);
  switch (state) {
    case ST_MENU: menu_top(); break;
    case ST_SETTINGS: settings_top(&in); break;
    case ST_ABOUT: about_top(); break;
    case ST_GAME: GAMES[gameId]->draw_top(); break;
    case ST_PAUSE: { GAMES[gameId]->draw_top(); Col ink = cINK(); pen_depth(Z_POP + .3f, .2f);
      if (fmodf(T, 1.2f) < .9f) text_c("PAUSED", VW / 2, VH / 2, 12, cBG(), &ink); break; }
  }
  pen_begin(&f->bot, false);
  switch (state) {
    case ST_MENU: menu_bottom(); break;
    case ST_SETTINGS: settings_bottom(); break;
    case ST_ABOUT: about_bottom(); break;
    case ST_GAME: GAMES[gameId]->draw_bottom(); pause_button(); break;
    case ST_PAUSE: pause_bottom(); break;
  }
}
