/* Philly Arcade — menus, settings, pause, camera and the frame loop around the three games. */
#include "app.h"
#include "game.h"

const GameDef *const GAMES[GAME_COUNT] = {&GAME_FLAPPY, &GAME_STACK, &GAME_SWEEP};

enum { ST_MENU, ST_GAME, ST_PAUSE, ST_SETTINGS, ST_ABOUT, ST_UNLOCKS, ST_TITLE, ST_AWARDS, ST_STATS };
static int state = ST_TITLE, menuSel = 0, lastGame = 0, gameId = 0, pauseSel = 0;
static float T = 0, carX = 0, stateT = 0;
static int setTab = 0, setRow = 0, setScroll = 0, setFrom = ST_MENU, confirmRow = -1; static float confirmT = 0;
static int snapshot[SET_COUNT];
static bool dirty = false;
/* camera */
static float baseRoll, basePitch, tiltYaw, tiltPitch, stickYaw, stickPitch; static bool tiltInit = false;

/* ---------------- shared pieces ---------------- */
static void backdrop_kind(int kind, float sx, float sy) {
  /* a very light texture far behind the game; it drifts slower than the play for a little parallax */
  if (kind == 3) return;
  static const float AMT[6] = {.03f, .07f, .045f, 0, .055f, .05f};
  Col bg = cBG(), ink = cINK(); float amt = AMT[kind];
  Col tint = {lerpf(bg.r, ink.r, amt), lerpf(bg.g, ink.g, amt), lerpf(bg.b, ink.b, amt)};
  pen_depth(Z_FAR, 0);
  const float C = 40, M = 120;
  float ox = -fmodf(sx, C), oy = fmodf(sy, C); if (oy > 0) oy -= C;
  if (kind == 0) {
    for (float x = ox - M; x < VW + M; x += C) for (float y = oy - M; y < VH + M; y += C) fill_rrect(x + 3, y + 3, C - 6, C - 6, 7, tint);
  } else if (kind == 1) {
    int r = 0; float D = 20, oxd = -fmodf(sx, D * 2);
    for (float y = oy - M; y < VH + M; y += D, r++) for (float x = oxd - M + (r % 2) * D; x < VW + M; x += D * 2) fill_rect(x - 3, y - 3, 6, 6, tint);
  } else if (kind == 2) {
    for (float x = ox - M; x < VW + M; x += C) fill_rect(x - 1, -M, 2, VH + 2 * M, tint);
    for (float y = oy - M; y < VH + M; y += C) fill_rect(-M, y - 1, VW + 2 * M, 2, tint);
  } else {
    /* scattered little stars or X's on an 80-unit grid, each nudged by a fixed hash */
    const float S = 80; float ox2 = -fmodf(sx, S), oy2 = fmodf(sy, S); if (oy2 > 0) oy2 -= S;
    int base = (int)floorf(sx / S), basey = (int)floorf(-sy / S);
    int i = 0;
    for (float x = ox2 - M; x < VW + M; x += S, i++) { int j = 0; for (float y = oy2 - M; y < VH + M; y += S, j++) {
      int hx = base + i, hy = basey + j; float h = sinf(hx * 12.9898f + hy * 78.233f) * 43758.55f; h -= floorf(h);
      float h2 = sinf(hx * 39.34f + hy * 11.13f) * 2381.9f; h2 -= floorf(h2);
      float px = x + 18 + h * 44, py = y + 18 + h2 * 44, sz = 9 + h * 6;
      if (kind == 4) shape(&MESH_STAR, px, py, sz, h2 * 6.28f, tint, false, 0); else shape(&MESH_X, px, py, sz * .8f, 0, tint, false, 0);
    } }
  }
}
void backdrop(float sx, float sy) { backdrop_kind(SET[S_BG], sx, sy); }
/* a little picture of each game; works on both screens */
void game_icon(int g, float x, float y, float size, float t, bool top) {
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
  Col ink = gameId == G_FLAPPY ? cBG() : cINK();   /* Flappy's score card has an ink bar up top */ stroke_rrect(286, 4, 30, 24, 5, 2, ink); fill_rect(295, 10, 4, 12, ink); fill_rect(303, 10, 4, 12, ink);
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
/* bottom screen: three game cards, then a 2 x 2 grid: SETTINGS, UNLOCKS, AWARDS, STATS. The smiley up top opens About. */
static const char *MENU_BTN[4] = {"SETTINGS", "UNLOCKS", "AWARDS", "STATS"};
static int unlockSel = 0, unlockTab = 0, awardSel = 0, awardScroll = 0, statTab = 0;
static char toast[48]; static float toastT = 0; static char toastQ[12][48]; static int toastN = 0;
static void toast_push(const char *s) { if (toastN < 12) snprintf(toastQ[toastN++], 48, "%s", s); }
static int next_unlocked(int kind, int cur, int dir) {
  int n = kind == UK_COLOR ? THEME_COUNT : kind == UK_BG ? SETDEF[S_BG].count : kind == UK_SHAPE ? SETDEF[S_SHAPE].count : kind == UK_TRAIL ? SETDEF[S_TRAIL].count : SETDEF[S_WIPE].count;
  for (int k = 1; k <= n; k++) { int v = ((cur + dir * k) % n + n) % n; if (is_unlocked(kind, v)) return v; }
  return cur;
}
static void menu_update(const Input *in, Frame *f) {
  int prev = menuSel;
  if (in->down & K_DOWN) menuSel = menuSel < 2 ? menuSel + 1 : menuSel == 2 ? 3 : menuSel < 5 ? menuSel + 2 : menuSel;
  if (in->down & K_UP) menuSel = menuSel >= 5 ? menuSel - 2 : menuSel >= 3 ? 2 : menuSel > 0 ? menuSel - 1 : 0;
  if (in->down & K_RIGHT) menuSel = menuSel < 3 ? (menuSel + 1) % 3 : (menuSel == 3 || menuSel == 5) ? menuSel + 1 : menuSel;
  if (in->down & K_LEFT) menuSel = menuSel < 3 ? (menuSel + 2) % 3 : (menuSel == 4 || menuSel == 6) ? menuSel - 1 : menuSel;
  if (menuSel != prev) sfx(SFX_MOVE);
  if (menuSel < 3) lastGame = menuSel;
  int act = -1;
  if (in->down & (K_A | K_START)) act = menuSel;
  for (int i = 0; i < 3; i++) if (hit(in, 8, 30 + i * 42, 304, 38)) act = i;
  for (int i = 0; i < 4; i++) if (hit(in, 8 + (i % 2) * 154, 160 + (i / 2) * 36, 150, 32)) act = 3 + i;
  if (hit(in, 0, 0, 30, 28) || (in->down & K_Y)) act = 7;
  if (in->down & K_SELECT) act = 8;
  if (act >= 0) {
    if (act <= 6) menuSel = act;
    if (act < 3) start_game(act);
    else if (act == 3) open_settings(0, ST_MENU);
    else if (act == 4) { unlockSel = 0; go(ST_UNLOCKS); sfx(SFX_SELECT); }
    else if (act == 5) { awardSel = 0; awardScroll = 0; go(ST_AWARDS); sfx(SFX_SELECT); }
    else if (act == 6) { statTab = lastGame + 1; go(ST_STATS); sfx(SFX_SELECT); }
    else if (act == 7) { go(ST_ABOUT); sfx(SFX_SELECT); }
    else f->quit = true;
  }
}
static void menu_top(void) {
  backdrop(T * 12, 0);
  Col ink = cINK();
  pen_depth(.15f, .26f); text_c("PHILLY ARCADE", VW / 2, 84, 9, ink, NULL);
  carX += (lastGame - carX) * minf(1, .016f * 10);
  for (int g = 0; g < GAME_COUNT; g++) {
    float off = g - carX, x = VW / 2 + off * 330, sel = maxf(0, 1 - fabsf(off));
    float size = 150 + 110 * sel, z = -.5f + .55f * sel;
    pen_depth(z, 0);
    game_icon(g, x, 300, size, T, true);
  }
  char b[40]; const GameDef *g = GAMES[lastGame];
  pen_depth(.1f, .18f); text_c(g->title, VW / 2, 470, 6, ink, NULL);
  snprintf(b, sizeof b, "BEST %d", BEST[lastGame]); pen_depth(.05f, .1f); text_c(b, VW / 2, 528, 3, ink, NULL);
  float n = fmodf(T * 1.5f, 1) < .5f ? 0 : 8; pen_depth(.1f, .2f);
  shape(&MESH_TRI, 70 - n, 300, 60, (float)M_PI, ink, false, 0);
  shape(&MESH_TRI, VW - 70 + n, 300, 60, 0, ink, false, 0);
}
static void menu_bottom(void) {
  Col ink = cINK(), bg = cBG(); char b[48];
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  smiley(15, 14, 22, rgb(C_YEL), rgb(C_INK), rgb(C_PINK));
  text_at("PHILLY ARCADE", 32, 7, 2, ink);
  text_c("SELECT: QUIT", 272, 14, 1, ink, NULL);
  for (int i = 0; i < 3; i++) {
    float y = 30 + i * 42; bool sel = menuSel == i;
    if (sel) fill_rrect(8, y, 304, 38, 8, ink); else stroke_rrect(9, y + 1, 302, 36, 8, 2, ink);
    if (sel) { const Theme *save = TH; static Theme inv; inv = *TH; inv.ink = TH->bg; inv.bg = TH->ink; TH = &inv; game_icon(i, 32, y + 19, 30, T, false); TH = save; }
    else game_icon(i, 32, y + 19, 30, T, false);
    text_at(GAMES[i]->title, 58, y + 7, 2, sel ? bg : ink);
    snprintf(b, sizeof b, "BEST %d    PLAYED %d", BEST[i], PLAYED[i]); text_at(b, 58, y + 26, 1, sel ? bg : ink);
    if (sel) { float n = fmodf(T * 1.5f, 1) < .5f ? 0 : 3; shape(&MESH_TRI, 292 + n, y + 19, 16, 0, bg, false, 0); }
  }
  for (int i = 0; i < 4; i++) {
    float x = 8 + (i % 2) * 154, y = 160 + (i / 2) * 36;
    button(x, y, 150, 32, MENU_BTN[i], menuSel == 3 + i, 2);
  }
}

/* ---------------- settings ---------------- */
#define ROWS_VIS 7
static int tab_rows(int t) { int n = SETTABS[t].last - SETTABS[t].first + 1; return t == 0 ? n + 2 : n; }   /* system tab: + two reset rows */
static int row_set(int t, int r) { int n = SETTABS[t].last - SETTABS[t].first + 1; return r < n ? SETTABS[t].first + r : -1; }
static void change(int s, int dir) {
  int c = SETDEF[s].count;
  int kind = s == S_THEME ? UK_COLOR : s == S_BG ? UK_BG : s == S_SHAPE ? UK_SHAPE : s == S_TRAIL ? UK_TRAIL : s == S_WIPE ? UK_WIPE : -1;
  if (kind >= 0) SET[s] = next_unlocked(kind, SET[s], dir); else SET[s] = (SET[s] + dir + c) % c; settings_apply(); dirty = true;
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
  backdrop(T * 12, 0);
  Col ink = cINK(), bg = cBG(); char b[64];
  pen_depth(.1f, .1f); text_c(SETTABS[setTab].name, VW / 2, 50, 4, ink, NULL);
  int s = row_set(setTab, setRow);
  const char *label = s >= 0 ? SETDEF[s].label : (setRow - (SETTABS[setTab].last - SETTABS[setTab].first + 1) == 0 ? "RESET BEST SCORES" : "RESET SETTINGS");
  const char *help = s >= 0 ? SETDEF[s].help : "PRESS A TWICE TO CONFIRM";
  pen_depth(.3f, .22f); text_c(label, VW / 2, 170, minf(8, (VW - 80) / (float)text_width(label)), ink, NULL);
  if (s >= 0) { snprintf(b, sizeof b, "< %s >", SETDEF[s].opts[SET[s]]); pen_depth(.6f, .2f); text_c(b, VW / 2, 300, minf(9, (VW - 120) / (float)text_width(b)), bg, &ink); }
  else if (confirmRow == setRow) { pen_depth(.6f, .2f); Col red = rgb(C_RED); text_c("PRESS A AGAIN", VW / 2, 300, 7, rgb(C_YEL), &red); }
  if (s == S_THEME || s == S_BG || s == S_SHAPE || s == S_TRAIL || s == S_WIPE) { char nb[48]; int kind = s == S_THEME ? UK_COLOR : s == S_BG ? UK_BG : s == S_SHAPE ? UK_SHAPE : s == S_TRAIL ? UK_TRAIL : UK_WIPE;
    int k = 0, n = SETDEF[s].count; for (int v = 0; v < n; v++) k += is_unlocked(kind, v);
    snprintf(nb, sizeof nb, "%d OF %d UNLOCKED. MORE IN UNLOCKS", k, n); pen_depth(.1f, 0); text_c(nb, VW / 2, 360, 3, ink, NULL); }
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
  backdrop(T * 12, 0);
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

/* ---------------- unlocks ---------------- */
static const char *UTAB[UK_KINDS] = {"COLORS", "BACKGROUNDS", "SHAPES", "BURSTS", "WIPES"};
static const char *UTAB_SHORT[UK_KINDS] = {"COLOR", "BG", "SHAPE", "BURST", "WIPE"};
static const int UK_SET[UK_KINDS] = {S_THEME, S_BG, S_SHAPE, S_TRAIL, S_WIPE};
static int unl_count(int kind) { int k = 0; for (int i = 0; i < UNLOCK_COUNT; i++) k += UNLOCKS[i].kind == kind; return k; }
static int unl_at(int kind, int col) { int k = 0; for (int i = 0; i < UNLOCK_COUNT; i++) if (UNLOCKS[i].kind == kind) { if (k == col) return i; k++; } return -1; }
static void lock_icon(float x, float y, float s, Col c) {
  stroke_rrect(x - s * .28f, y - s * .62f, s * .56f, s * .6f, s * .26f, s * .14f, c);
  fill_rrect(x - s * .42f, y - s * .2f, s * .84f, s * .62f, s * .12f, c);
}
static Sparks prevSp; static float prevT = 9;
static void unlocks_update(const Input *in) {
  int n = unl_count(unlockTab), prevTab = unlockTab, prevSel = unlockSel;
  if (in->down & (K_L | K_UP)) unlockTab = (unlockTab + UK_KINDS - 1) % UK_KINDS;
  if (in->down & (K_R | K_DOWN)) unlockTab = (unlockTab + 1) % UK_KINDS;
  for (int t = 0; t < UK_KINDS; t++) if (hit(in, 2 + t * 63, 31, 62, 22)) unlockTab = t;
  if (unlockTab != prevTab) { unlockSel = 0; n = unl_count(unlockTab); }
  if (in->down & K_LEFT) unlockSel = (unlockSel + n - 1) % n;
  if (in->down & K_RIGHT) unlockSel = (unlockSel + 1) % n;
  bool use = in->down & K_A;
  for (int c = 0; c < n; c++) if (hit(in, 9 + c * 51, 62, 46, 46)) { unlockSel = c; use = true; }
  if (unlockTab != prevTab || unlockSel != prevSel) { sfx(SFX_MOVE); prevT = 9; }
  if ((in->down & K_B) || hit(in, 236, 212, 80, 26)) { settings_save(); go(ST_MENU); sfx(SFX_BACK); return; }
  if (use) {
    int i = unl_at(unlockTab, unlockSel); const Unlock *u = &UNLOCKS[i];
    if (is_unlocked(u->kind, u->value)) { SET[UK_SET[u->kind]] = u->value; settings_apply(); dirty = true; sfx(SFX_SELECT); }
    else sfx(SFX_BACK);
  }
}
static void preview_scene(float t) {
  Col ink = cINK();
  pen_depth(Z_BACK, 0);
  for (int k = 0; k < 6; k++) { pixel_cube(640, 40 + k * 40 + 3, 34, 7, ink, false); pixel_cube(680, 40 + k * 40 + 3, 34, 7, ink, false); }
  for (int k = 0; k < 3; k++) { pixel_cube(640, 480 + k * 40 + 3, 34, 7, ink, false); pixel_cube(680, 480 + k * 40 + 3, 34, 7, ink, false); }
  pen_depth(Z_MID, 0); shape(&MESH_TRI, 860, 370, 44, 0, cPINK(), false, 0); shape(&MESH_X, 860, 250, 40, 0, ink, false, 0);
  (void)t;
}
static void player_icon(int sh, float x, float y, float s, float ang, Col c) {
  if (sh == 0) shape(&MESH_STAR, x, y, s, ang, c, false, 0);
  else if (sh == 4) { pen_save(); pen_translate(x, y); pen_rotate(ang); fill_rrect(-s * .3f, -s * .3f, s * .6f, s * .6f, s * .13f, c); pen_restore(); }
  else shape(sh == 1 ? &MESH_X : sh == 2 ? &MESH_TRI : &MESH_BOLT, x, y, s * (sh == 1 ? .8f : .9f), sh == 2 ? (ang == 0 ? 0 : -.25f + .2f * sinf(T * 3)) : ang, c, false, 0);
}
static void unlocks_top(void) {
  int i = unl_at(unlockTab, unlockSel); const Unlock *u = &UNLOCKS[i]; bool open = is_unlocked(u->kind, u->value);
  const Theme *keep = TH; int keepTrail = SET[S_TRAIL], keepWipe = SET[S_WIPE];
  if (u->kind == UK_COLOR) TH = &THEMES[u->value];
  if (u->kind == UK_TRAIL) SET[S_TRAIL] = u->value;
  if (u->kind == UK_WIPE) SET[S_WIPE] = u->value;
  pen_depth(Z_FAR - .3f, 0); fill_rect(-300, -300, VW + 600, VH + 600, cBG());
  backdrop_kind(u->kind == UK_BG ? u->value : SET[S_BG], T * 12, 0);
  Col ink = cINK(), bgc = cBG(); char b[64];
  preview_scene(T);
  float py = 330 + sinf(T * 3) * 16;
  pen_depth(Z_PLAYER, 0); player_icon(u->kind == UK_SHAPE ? u->value : SET[S_SHAPE], 420, py, u->kind == UK_SHAPE ? 110 : 70, T * 2, ink);
  if (u->kind == UK_TRAIL) {                 /* a burst every second */
    prevT += .016f; if (prevT > 1) { prevT = 0; sparks_clear(&prevSp); burst(&prevSp, 420, py, 22, 180, 380, .8f, 18); }
    sparks_step(&prevSp, .016f, 1); sparks_draw(&prevSp);
  }
  if (u->kind == UK_WIPE) {                  /* the wipe on a loop */
    prevT += .016f; if (prevT > 1.8f) prevT = 0;
    Wipe w = {prevT < 1.15f ? prevT : -1, true}; wipe_draw(&w, 40, 6, 7, 0, 0);
  }
  pen_depth(Z_POP, 0); text_c(unlock_name(i), 300, 120, minf(9, 520.f / text_width(unlock_name(i))), bgc, &ink);
  pen_depth(Z_MID, 0); text_c(UTAB[u->kind], 300, 200, 3, ink, NULL);
  if (!open) { pen_depth(Z_POP, 0); Col red = rgb(C_RED); lock_icon(300, 470, 70, ink); unlock_need(i, b, sizeof b); text_c(b, VW / 2, 560, minf(3.5f, (VW - 40) / (float)text_width(b)), rgb(C_YEL), &red); }
  TH = keep; SET[S_TRAIL] = keepTrail; SET[S_WIPE] = keepWipe;
}
static void unlock_tile(int i, float x, float y) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(), blue = cBLUE(); const Unlock *u = &UNLOCKS[i];
  Col tint = {lerpf(bg.r, ink.r, .35f), lerpf(bg.g, ink.g, .35f), lerpf(bg.b, ink.b, .35f)};
  if (!is_unlocked(u->kind, u->value)) { fill_rrect(x, y, 46, 46, 8, ink); lock_icon(x + 23, y + 26, 22, bg); return; }
  if (u->kind == UK_COLOR) {
    const Theme *t = &THEMES[u->value]; fill_rrect(x, y, 46, 46, 8, rgb(t->ink)); fill_rrect(x + 3, y + 3, 40, 40, 6, rgb(t->bg));
    shape(&MESH_STAR, x + 17, y + 21, 18, 0, rgb(t->ink), false, 0); fill_rrect(x + 29, y + 26, 10, 10, 3, rgb(t->pink)); return;
  }
  stroke_rrect(x + 1, y + 1, 44, 44, 8, 2, ink);
  float cx = x + 23, cy = y + 23;
  if (u->kind == UK_BG) switch (u->value) {
    case 0: for (int a = 0; a < 3; a++) for (int d = 0; d < 3; d++) fill_rrect(x + 6 + a * 12, y + 6 + d * 12, 10, 10, 3, tint); break;
    case 1: for (int a = 0; a < 5; a++) for (int d = 0; d < 5; d++) if ((a + d) % 2 == 0) fill_rect(x + 7 + a * 7, y + 7 + d * 7, 4, 4, tint); break;
    case 2: for (int a = 1; a < 4; a++) { fill_rect(x + a * 11.5f, y + 4, 1, 38, tint); fill_rect(x + 4, y + a * 11.5f, 38, 1, tint); } break;
    case 3: text_c("NONE", cx, cy, 1, tint, NULL); break;
    case 4: shape(&MESH_STAR, x + 14, y + 15, 10, .4f, tint, false, 0); shape(&MESH_STAR, x + 32, y + 22, 9, 1, tint, false, 0); shape(&MESH_STAR, x + 18, y + 34, 9, 2, tint, false, 0); break;
    default: shape(&MESH_X, x + 14, y + 14, 9, 0, tint, false, 0); shape(&MESH_X, x + 32, y + 20, 9, 0, tint, false, 0); shape(&MESH_X, x + 20, y + 33, 9, 0, tint, false, 0); break;
  } else if (u->kind == UK_SHAPE) player_icon(u->value, cx, cy, 30, 0, ink);
  else if (u->kind == UK_TRAIL) {
    const float P[4][3] = {{-9, -8, 14}, {9, -4, 11}, {-4, 10, 10}, {11, 11, 8}}; Col C[4] = {pink, blue, ink, pink};
    for (int k = 0; k < 4; k++) { Col c = u->value == 1 ? (k == 2 ? ink : pink) : C[k]; float px = cx + P[k][0], py = cy + P[k][1], s = P[k][2];
      switch (u->value) { case 2: shape(&MESH_X, px, py, s * .8f, 0, c, false, 0); break; case 3: fill_rrect(px - s * .35f, py - s * .35f, s * .7f, s * .7f, 2, c); break;
        case 4: shape(&MESH_TRI, px, py, s * .9f, k * 1.3f, c, false, 0); break; case 5: shape(&MESH_BOLT, px, py, s, 0, c, false, 0); break;
        default: shape(&MESH_STAR, px, py, s, k, c, false, 0); } }
  } else {
    for (int a = 0; a < 3; a++) for (int d = 0; d < 3; d++) { float px = x + 11 + a * 12, py = y + 11 + d * 12;
      switch (u->value) { case 1: shape(&MESH_TRI, px, py, 9, 0, ink, false, 0); break; case 2: if ((a + d) % 2 == 0) shape(&MESH_X, px, py, 9, 0, ink, false, 0); break;
        case 3: if (d == 0) fill_rect(x + 5, py - 4, 36, 8, ink); break; default: if (a + d < 3) fill_rrect(px - 5, py - 5, 10, 10, 3, ink); } }
  }
}
static void unlocks_bottom(void) {
  Col ink = cINK(), bg = cBG(); char b[64];
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  fill_rect(0, 0, BOT_W, 28, ink); text_at("UNLOCKS", 10, 7, 2, bg);
  snprintf(b, sizeof b, "%d OF %d", unlock_total(), UNLOCK_COUNT); text_at(b, 310 - text_width(b) * 2, 7, 2, bg);
  for (int t = 0; t < UK_KINDS; t++) { bool s = t == unlockTab; float x = 2 + t * 63;
    if (s) fill_rrect(x, 31, 62, 22, 5, ink); else stroke_rrect(x + 1, 32, 60, 20, 5, 1, ink);
    text_c(UTAB_SHORT[t], x + 31, 42, 1, s ? bg : ink, NULL); }
  int n = unl_count(unlockTab);
  for (int c = 0; c < n; c++) {
    int i = unl_at(unlockTab, c); const Unlock *u = &UNLOCKS[i]; float x = 9 + c * 51, y = 62;
    unlock_tile(i, x, y);
    if (unlockSel == c) stroke_rrect(x - 3, y - 3, 52, 52, 10, 3, cPINK());
    if (SET[UK_SET[u->kind]] == u->value) { fill_rrect(x + 26, y - 6, 22, 12, 4, ink); text_c("ON", x + 37, y, 1, bg, NULL); }
  }
  int i = unl_at(unlockTab, unlockSel); const Unlock *u = &UNLOCKS[i]; bool open = is_unlocked(u->kind, u->value);
  text_at(unlock_name(i), 10, 124, 3, ink);
  const char *need = open ? (SET[UK_SET[u->kind]] == u->value ? "IN USE" : "A OR TAP TO USE") : unlock_need(i, b, sizeof b);
  text_at(need, 10, 154, 1, ink);
  text_at(SETDEF[UK_SET[u->kind]].help, 10, 170, 1, ink);
  text_at("L/R: TYPE   D-PAD: CHOOSE   B: BACK", 10, 222, 1, ink);
  button(236, 212, 80, 26, "BACK", false, 2);
}

/* ---------------- title screen ---------------- */
/* the wordmark builds itself from rounded pixels, the smiley pops in, then PRESS START */
static float hsh(int a, int b) { float v = sinf(a * 127.1f + b * 311.7f) * 43758.5453f; return v - floorf(v); }
static void blocks(const char *s, float cx, float cy, float u, Col c, float reveal) {
  float x = cx - text_width(s) * u / 2, y0 = cy - 3.5f * u; int idx = 0;
  for (const char *p = s; *p; p++, idx++) {
    uint8_t r[7]; int w = glyph_bits(*p, r);
    for (int row = 0; row < 7; row++) for (int col = 0; col < w; col++) if (r[row] & (1 << (w - 1 - col))) {
      float o = (x + col * u - (cx - 500)) / 1000 * .7f + hsh(idx * 8 + col, row) * .3f;
      if (o > reveal) continue;
      fill_rrect(x + col * u + u * .07f, y0 + row * u + u * .07f, u * .86f, u * .86f, u * .2f, c);
    }
    x += (w + 1) * u;
  }
}
static void title_update(const Input *in) {
  if (stateT > .4f && ((in->down & (K_A | K_START | K_B | K_X | K_Y)) || in->touchDown)) { go(ST_MENU); sfx(SFX_SELECT); }
}
static void title_top(void) {
  Col ink = cINK(), pink = cPINK(), bg = cBG(); float t = stateT;
  backdrop(T * 12, 0);
  float rev = clampf(t / 1.0f, 0, 1) * 1.5f;
  pen_depth(Z_PLAYER, 0); blocks("PHILLY", 470, 170, 18, ink, rev); blocks("ARCADE", 470, 330, 18, ink, rev - .5f);
  if (t > 1.0f) { float k = t < 1.15f ? 1.15f : t < 1.3f ? 1.15f - (t - 1.15f) : 1; pen_depth(Z_POP, 0); smiley(875, 150, 150 * k, rgb(C_YEL), rgb(C_INK), rgb(C_PINK)); }
  if (t > 1.3f) {
    pen_depth(Z_MID, 0); shape(&MESH_STAR, 110, 470, 64, .4f + T * .5f, pink, false, 0); shape(&MESH_TRI, 880, 330, 50, 0, cBLUE(), false, 0); shape(&MESH_X, 890, 470, 42, 0, ink, false, 0);
    if (fmodf(t - 1.3f, 1.1f) < .8f) { pen_depth(Z_POP, 0); text_c("PRESS START", 500, 505, 6, bg, &ink); }
    pen_depth(Z_MID, 0); text_c("2026 PHILLY FOSTER", 500, 570, 2.4f, ink, NULL);
  }
}
static void title_bottom(void) {
  Col ink = cINK(), pink = cPINK(), bg = cBG(); float t = stateT;
  fill_rect(0, 0, BOT_W, BOT_H, bg);
  if (t < 1.3f) {
    Col dim = {lerpf(bg.r, ink.r, .08f), lerpf(bg.g, ink.g, .08f), lerpf(bg.b, ink.b, .08f)};
    for (int i = 0; i < 40; i++) if (hsh(i, 3) < t / 1.3f) fill_rrect(8 + (i % 10) * 31, 16 + (i / 10) * 55, 26, 26, 6, dim);
    return;
  }
  fill_rrect(30, 30, 260, 110, 20, ink); text_c("TOUCH", 160, 66, 5, bg, NULL); text_c("TO START", 160, 108, 4, pink, NULL);
  for (int g = 0; g < 3; g++) { float x = 70 + g * 90; stroke_rrect(x - 34, 152, 68, 56, 10, 2, ink); game_icon(g, x, 180, 44, T, false); }
  text_c("PHILLYFOSTER.COM", 160, 226, 1, ink, NULL);
}

/* ---------------- awards (achievements) ---------------- */
#define AW_VIS 5
static const Mesh *ach_icon(int i) { static const Mesh *const M[4] = {&MESH_STAR, &MESH_X, &MESH_TRI, &MESH_BOLT}; return M[i % 4]; }
static void awards_update(const Input *in) {
  int prev = awardSel;
  if (in->down & K_DOWN) awardSel = (awardSel + 1) % ACH_COUNT;
  if (in->down & K_UP) awardSel = (awardSel + ACH_COUNT - 1) % ACH_COUNT;
  for (int v = 0; v < AW_VIS; v++) if (hit(in, 0, 32 + v * 36, BOT_W, 34)) awardSel = awardScroll + v;
  if (awardSel != prev) sfx(SFX_MOVE);
  if (awardSel < awardScroll) awardScroll = awardSel;
  if (awardSel >= awardScroll + AW_VIS) awardScroll = awardSel - AW_VIS + 1;
  if ((in->down & (K_B | K_START)) || hit(in, 236, 212, 80, 26)) { go(ST_MENU); sfx(SFX_BACK); }
}
static void awards_top(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(); int i = awardSel; bool done = ach_done(i);
  backdrop(T * 12, 0);
  pen_depth(Z_MID, 0); fill_rrect(330, 60, 340, 340, 60, ink); fill_rrect(350, 80, 300, 300, 46, done ? bg : rgb(0x3a3a3a));
  pen_depth(Z_PLAYER, 0); shape(ach_icon(i), 500, 230, 170, i % 4 == 0 ? T * .6f : 0, done ? (i % 3 == 0 ? pink : ink) : bg, false, 0);
  if (done) { pen_depth(Z_POP, 0); fill_rrect(560, 50, 120, 60, 18, pink); pen_depth(Z_POP + .05f, 0); text_c("DONE", 620, 80, 5, bg, NULL); }
  pen_depth(Z_MID, 0); text_c(ACH[i].name, 500, 460, minf(8, 900.f / text_width(ACH[i].name)), ink, NULL);
  text_c(ACH[i].desc, 500, 515, minf(3.5f, 940.f / text_width(ACH[i].desc)), ink, NULL);
  const char *rw = ach_reward(i); char b[64];
  if (rw) { snprintf(b, sizeof b, "REWARD: %s", rw); float w = text_width(b) * 2.5f + 40; fill_rrect(500 - w / 2, 545, w, 36, 10, ink); pen_depth(Z_MID + .05f, 0); text_c(b, 500, 563, 2.5f, pink, NULL); }
}
static void awards_bottom(void) {
  Col ink = cINK(), bg = cBG(), pink = cPINK(); char b[32];
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 28, ink); text_at("AWARDS", 10, 7, 2, bg);
  snprintf(b, sizeof b, "%d OF %d", ach_total(), ACH_COUNT); text_at(b, 310 - text_width(b) * 2, 7, 2, bg);
  for (int v = 0; v < AW_VIS; v++) {
    int i = awardScroll + v; if (i >= ACH_COUNT) break;
    float y = 32 + v * 36; bool sel = i == awardSel, done = ach_done(i); Col tc = sel ? bg : ink;
    if (sel) fill_rrect(4, y, 312, 34, 6, ink);
    fill_rrect(10, y + 3, 28, 28, 7, done ? pink : (sel ? bg : ink));
    shape(ach_icon(i), 24, y + 17, 16, 0, done ? bg : (sel ? ink : bg), false, 0);
    text_at(ACH[i].name, 46, y + 5, 2, tc); text_at(ACH[i].desc, 46, y + 23, 1, tc);
    if (done) shape(&MESH_TRI, 298, y + 17, 12, 0, sel ? pink : ink, false, 0);
    else { int have = ach_value(i), need = ACH[i].need; if (have > need) have = need; float w = 56;
      stroke_rrect(252, y + 15, w, 9, 3, 1, tc); fill_rrect(254, y + 17, (w - 4) * have / need, 5, 2, tc);
      snprintf(b, sizeof b, "%d/%d", have, need); text_at(b, 252, y + 5, 1, tc); }
  }
  if (ACH_COUNT > AW_VIS) { float h = 178.f * AW_VIS / ACH_COUNT, y = 32 + 178.f * awardScroll / ACH_COUNT; fill_rrect(BOT_W - 3, y, 2, h, 1, ink); }
  text_at("D-PAD: SCROLL   B: BACK", 10, 222, 1, ink); button(236, 212, 80, 26, "BACK", false, 2);
}

/* ---------------- stats ---------------- */
static void stats_update(const Input *in) {
  if (in->down & (K_L | K_LEFT)) { statTab = (statTab + 3) % 4; sfx(SFX_MOVE); }
  if (in->down & (K_R | K_RIGHT)) { statTab = (statTab + 1) % 4; sfx(SFX_MOVE); }
  for (int t = 0; t < 4; t++) if (hit(in, 4 + t * 79, 32, 75, 22)) { statTab = t; sfx(SFX_MOVE); }
  if ((in->down & (K_B | K_START)) || hit(in, 236, 212, 80, 26)) { go(ST_MENU); sfx(SFX_BACK); }
}
static void stats_top(void) {
  Col ink = cINK(), pink = cPINK(); char b[48];
  backdrop(T * 12, 0);
  int g = statTab == 0 ? lastGame : statTab - 1, h[20], n = hist_get(g, h), mx = 1, best = -1;
  for (int i = 0; i < n; i++) { if (h[i] > mx) mx = h[i]; if (best < 0 || h[i] > h[best]) best = i; }
  pen_depth(Z_MID, 0); text_at("LAST 20 RUNS", 80, 40, 4, ink); text_at(GAMES[g]->title, 920 - text_width(GAMES[g]->title) * 4, 40, 4, ink);
  if (!n) { text_c("NO RUNS YET", 500, 300, 6, ink, NULL); return; }
  for (int i = 0; i < n; i++) { int cells = (int)ceilf(h[i] * 11.f / mx); if (h[i] > 0 && cells < 1) cells = 1;
    for (int k = 0; k < cells; k++) fill_rrect(84 + i * 42, 528 - k * 36, 34, 32, 7, i == best ? pink : ink); }
  pen_depth(Z_PLAYER, 0); snprintf(b, sizeof b, "BEST %d", BEST[g]); text_c(b, 500, 92, 3, pink, NULL);
}
static void stats_bottom(void) {
  Col ink = cINK(), bg = cBG(); char v[16]; static const char *TABS[4] = {"ALL", "FLAPPY", "STACK", "SWEEP"};
  fill_rect(0, 0, BOT_W, BOT_H, bg); fill_rect(0, 0, BOT_W, 28, ink); text_at("STATS", 10, 7, 2, bg);
  for (int t = 0; t < 4; t++) { bool s = t == statTab; float x = 4 + t * 79; if (s) fill_rrect(x, 32, 75, 22, 5, ink); else stroke_rrect(x + 1, 33, 73, 20, 5, 2, ink); text_c(TABS[t], x + 37, 43, 2, s ? bg : ink, NULL); }
  const char *L[8]; int V[8], n = 0; int tot = PLAYED[0] + PLAYED[1] + PLAYED[2];
  #define ROW(l, val) do { L[n] = l; V[n] = val; n++; } while (0)
  if (statTab == 0) { ROW("TIME PLAYED", -1); ROW("GAMES", tot); ROW("AWARDS", ach_total()); ROW("UNLOCKS", unlock_total()); ROW("BEST FLAPPY", BEST[0]); ROW("BEST STACK", BEST[1]); ROW("BEST SWEEPER", BEST[2]); }
  else if (statTab == 1) { ROW("RUNS", PLAYED[0]); ROW("FLAPS", STAT[STT_FLAPS]); ROW("COLUMNS PASSED", STAT[STT_COLS]); ROW("POWER-UPS", STAT[STT_POWER]); ROW("CLOSE CALLS", STAT[STT_CLOSE]); ROW("FLIPS SURVIVED", STAT[STT_FLIPS]); ROW("BEST", BEST[0]); }
  else if (statTab == 2) { ROW("RUNS", PLAYED[1]); ROW("DROPS", STAT[STT_DROPS]); ROW("PERFECT DROPS", STAT[STT_PERFECT]); ROW("BEST COMBO", STAT[STT_COMBO]); ROW("HIGHEST LEVEL", STAT[STT_STACK_LEVEL]); ROW("BEST", BEST[1]); }
  else { ROW("GAMES", PLAYED[2]); ROW("SQUARES OPENED", STAT[STT_OPENED]); ROW("STARS FOUND", STAT[STT_STARS]); ROW("BOARDS CLEARED", STAT[STT_BOARDS]); ROW("NO-FLAG CLEARS", STAT[STT_NOFLAG]); ROW("HIGHEST LEVEL", STAT[STT_SWEEP_LEVEL]); ROW("BEST", BEST[2]); }
  Col zebra = {lerpf(bg.r, ink.r, .1f), lerpf(bg.g, ink.g, .1f), lerpf(bg.b, ink.b, .1f)};
  for (int i = 0; i < n; i++) { float y = 60 + i * 21; if (i % 2 == 0) fill_rrect(4, y - 2, 312, 20, 4, zebra);
    if (V[i] < 0) { int s = STAT[STT_TIME]; if (s >= 3600) snprintf(v, sizeof v, "%dH %dM", s / 3600, s / 60 % 60); else snprintf(v, sizeof v, "%dM %dS", s / 60, s % 60); }
    else snprintf(v, sizeof v, "%d", V[i]);
    text_at(L[i], 10, y + 4, 1, ink); text_at(v, 308 - text_width(v) * 2, y, 2, ink); }
  text_at("L/R: GAME   B: BACK", 10, 222, 1, ink); button(236, 212, 80, 26, "BACK", false, 2);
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
    ty = clampf((roll - baseRoll) * .12f, -.035f, .035f) * sg; tp = clampf(dp * .08f, -.025f, .025f) * sg;   /* about 2 degrees max */
  }
  tiltYaw += (ty - tiltYaw) * minf(1, dt * 3); tiltPitch += (tp - tiltPitch) * minf(1, dt * 3);
  float sy = SET[S_CSTICK] ? in->cx * .05f : 0, spi = SET[S_CSTICK] ? -in->cy * .035f : 0;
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
  if (in.down & (K_ZL | K_ZR)) { SET[S_THEME] = next_unlocked(0, SET[S_THEME], in.down & K_ZR ? 1 : -1); settings_apply(); dirty = true; sfx(SFX_CLICK); }
  camera(&in, dt, f);
  { static float acc = 0; acc += dt; if (acc >= 1) { int w = (int)acc; STAT[STT_TIME] += w; acc -= w; } }
  { int a; while ((a = ach_check()) >= 0) { char b[48]; snprintf(b, sizeof b, "AWARD: %s", ACH[a].name); toast_push(b); } }      /* awards first: they can unlock things */
  { int u; static const char *KN[UK_KINDS] = {"COLOR", "BACKGROUND", "SHAPE", "BURSTS", "WIPE"};
    while ((u = unlock_check()) >= 0) { char b[48]; snprintf(b, sizeof b, "UNLOCKED %s: %s", KN[UNLOCKS[u].kind], unlock_name(u)); toast_push(b); } }
  if (toastT > 0) toastT -= dt;
  if (toastT <= 0 && toastN > 0 && state != ST_TITLE) { snprintf(toast, sizeof toast, "%s", toastQ[0]); memmove(toastQ, toastQ + 1, sizeof toastQ[0] * --toastN); toastT = 2.6f; sfx(SFX_CLEAR); }
  f->shx = f->shy = 0;
  switch (state) {
    case ST_MENU: menu_update(&in, f); break;
    case ST_UNLOCKS: unlocks_update(&in); break;
    case ST_TITLE: title_update(&in); break;
    case ST_AWARDS: awards_update(&in); break;
    case ST_STATS: stats_update(&in); break;
    case ST_ABOUT: if ((in.down & (K_B | K_A | K_START)) || hit(&in, 236, 208, 80, 28)) { go(ST_MENU); sfx(SFX_BACK); } break;
    case ST_SETTINGS: settings_update(&in); break;
    case ST_PAUSE: pause_update(&in); break;
    case ST_GAME: {
      const GameDef *g = GAMES[gameId];
      if ((in.down & K_START) || hit(&in, 280, 0, 40, 32)) { if (in.touchDown) in.touchDown = false; pauseSel = 0; go(ST_PAUSE); sfx(SFX_CLICK); break; }
      if ((in.down & (K_L | K_R)) && gameId != G_SWEEP) { SET[S_THEME] = next_unlocked(0, SET[S_THEME], in.down & K_R ? 1 : -1); settings_apply(); dirty = true; }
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
    case ST_UNLOCKS: unlocks_top(); break;
    case ST_TITLE: title_top(); break;
    case ST_AWARDS: awards_top(); break;
    case ST_STATS: stats_top(); break;
    case ST_GAME: GAMES[gameId]->draw_top(); break;
    case ST_PAUSE: { GAMES[gameId]->draw_top(); Col ink = cINK(); pen_depth(Z_POP + .3f, .2f);
      if (fmodf(T, 1.2f) < .9f) text_c("PAUSED", VW / 2, VH / 2, 12, cBG(), &ink); break; }
  }
  if (toastT > 0) { Col ink = cINK(), pk = cPINK(); pen_depth(Z_WIPE + .05f, 0); float y = toastT > 2.4f ? VH + 40 - (2.6f - toastT) * 500 : VH - 50;
    fill_rect(0, y - 34, VW, 68, ink); pen_depth(Z_WIPE + .1f, 0); text_c(toast, VW / 2, y, minf(5, (VW - 60) / (float)text_width(toast)), pk, NULL); }
  pen_begin(&f->bot, false);
  switch (state) {
    case ST_MENU: menu_bottom(); break;
    case ST_SETTINGS: settings_bottom(); break;
    case ST_ABOUT: about_bottom(); break;
    case ST_UNLOCKS: unlocks_bottom(); break;
    case ST_TITLE: title_bottom(); break;
    case ST_AWARDS: awards_bottom(); break;
    case ST_STATS: stats_bottom(); break;
    case ST_GAME: GAMES[gameId]->draw_bottom(); pause_button(); break;
    case ST_PAUSE: pause_bottom(); break;
  }
}
