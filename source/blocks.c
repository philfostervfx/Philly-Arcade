/* Philly Blocks: falling blocks on the pixel grid. Clear lines.
   Modes: MARATHON (until you top out), ULTRA (2 minutes), 40 LINES (clear 40; faster = more points). */
#include "game.h"

#define BW 10
#define BH 20
#define CS 28.f
#define OX (VW / 2 - BW * CS / 2)
#define OY 20.f
#define ULTRA_TIME 120.f
#define LOCK .5f
#define DAS .17f
#define ARR .05f

enum { M_READY, M_PLAY, M_CLEAR, M_OVER };
/* the seven pieces, 4 rotations each, as 4x4 bitmasks (row-major, top row = high bits) */
static const uint16_t PIECE[7][4] = {
  {0x0F00, 0x2222, 0x00F0, 0x4444},   /* I */
  {0x6600, 0x6600, 0x6600, 0x6600},   /* O */
  {0x4E00, 0x4640, 0x0E40, 0x4C40},   /* T */
  {0x6C00, 0x4620, 0x06C0, 0x8C40},   /* S */
  {0xC600, 0x2640, 0x0C60, 0x4C80},   /* Z */
  {0x8E00, 0x6440, 0x0E20, 0x44C0},   /* J */
  {0x2E00, 0x4460, 0x0E80, 0xC440},   /* L */
};
static struct {
  int mode; uint8_t g[BH][BW]; int p, r, x, y, next[3], hold; bool held; int bag[7], bagN;
  float fall, lock, das, t, dead, shake, clearT, left, flash; int lockMoves, dasDir;
  int lines, level, score, clearing[4], nclear; const char *msg;
} st;
static Sparks SP; static Pops PO;

static Col pcol(int k) { switch (k) { case 0: case 5: return cBLUE(); case 2: case 6: return cPINK(); default: return cINK(); } }
static bool cell(int p, int r, int cx, int cy) { return PIECE[p][r] >> (15 - (cy * 4 + cx)) & 1; }
static bool fits(int p, int r, int x, int y) {
  for (int cy = 0; cy < 4; cy++) for (int cx = 0; cx < 4; cx++) if (cell(p, r, cx, cy)) {
    int gx = x + cx, gy = y + cy; if (gx < 0 || gx >= BW || gy >= BH) return false; if (gy >= 0 && st.g[gy][gx]) return false; }
  return true;
}
static int draw_bag(void) {
  if (!st.bagN) { for (int i = 0; i < 7; i++) st.bag[i] = i; for (int i = 6; i > 0; i--) { int j = irand(i + 1), t = st.bag[i]; st.bag[i] = st.bag[j]; st.bag[j] = t; } st.bagN = 7; }
  return st.bag[--st.bagN];
}
static void finish(const char *msg) {
  st.mode = M_OVER; st.dead = 0; st.msg = msg; best_submit(G_BLOCKS, st.score); hist_push(G_BLOCKS, st.score); settings_save();
}
static void spawn_piece(int p) {
  st.p = p; st.r = 0; st.x = 3; st.y = -1; st.lock = 0; st.lockMoves = 0; st.fall = 0;
  if (!fits(st.p, st.r, st.x, st.y)) { sfx(SFX_CRASH); st.shake = SHAKE_MAX; finish("TOPPED OUT."); }
}
static void next_piece(void) { int p = st.next[0]; st.next[0] = st.next[1]; st.next[1] = st.next[2]; st.next[2] = draw_bag(); st.held = false; spawn_piece(p); }
static void start(void) {
  memset(&st, 0, sizeof st); st.mode = M_READY; st.hold = -1; st.level = 1; st.left = ULTRA_TIME;
  for (int i = 0; i < 3; i++) st.next[i] = draw_bag(); next_piece(); st.mode = M_READY;
  sparks_clear(&SP); pops_clear(&PO);
}
static int ghost_y(void) { int y = st.y; while (fits(st.p, st.r, st.x, y + 1)) y++; return y; }
static void lock_piece(void) {
  for (int cy = 0; cy < 4; cy++) for (int cx = 0; cx < 4; cx++) if (cell(st.p, st.r, cx, cy)) {
    int gy = st.y + cy; if (gy < 0) { sfx(SFX_CRASH); finish("TOPPED OUT."); return; } st.g[gy][st.x + cx] = st.p + 1; }
  sfx(SFX_DROP);
  st.nclear = 0;
  for (int y = 0; y < BH; y++) { bool full = true; for (int x = 0; x < BW; x++) if (!st.g[y][x]) full = false; if (full) st.clearing[st.nclear++] = y; }
  if (st.nclear) {
    static const int PT[5] = {0, 100, 300, 500, 800}; static const char *NM[5] = {"", "SINGLE", "DOUBLE", "TRIPLE", "FOUR LINES!"};
    int pts = PT[st.nclear] * st.level; st.score += pts; st.lines += st.nclear; stat_add(STT_LINES, st.nclear); if (st.nclear == 4) { stat_max(STT_QUADS, 1); st.shake = 8; }
    char b[32]; snprintf(b, sizeof b, "%s +%d", NM[st.nclear], pts); Col ink = cINK(); pops_add(&PO, b, VW / 2, OY + st.clearing[0] * CS - 30, st.nclear == 4 ? rgb(C_YEL) : cBG(), &ink, 5, 0);
    for (int i = 0; i < st.nclear; i++) burst(&SP, VW / 2, OY + st.clearing[i] * CS + CS / 2, 8, 160, 380, .5f, 14);
    sfx_n(SFX_LINE, st.nclear - 1); st.mode = M_CLEAR; st.clearT = .28f;
    int lv = st.lines / 10 + 1; if (lv > st.level) { st.level = lv; stat_max(STT_BLOCK_LEVEL, lv); char l[16]; snprintf(l, sizeof l, "LEVEL %d", lv); pops_add(&PO, l, VW / 2, VH / 2, rgb(C_YEL), &ink, 7, .3f); sfx(SFX_MILE); }
    best_submit(G_BLOCKS, st.score);
    if (MODE == 2 && st.lines >= 40) { int bonus = (int)maxf(0, 30000 - st.t * 100); st.score += bonus; static char m[32]; snprintf(m, sizeof m, "40 LINES IN %d:%02d", (int)st.t / 60, (int)st.t % 60); sfx(SFX_CLEAR); finish(m); }
    return;
  }
  next_piece();
}
static void remove_lines(void) {
  for (int i = 0; i < st.nclear; i++) { int y = st.clearing[i]; memmove(st.g[1], st.g[0], sizeof(st.g[0]) * y); memset(st.g[0], 0, sizeof st.g[0]); }
  st.nclear = 0; st.mode = M_PLAY; next_piece();
}
static bool try_move(int dx, int dy) { if (fits(st.p, st.r, st.x + dx, st.y + dy)) { st.x += dx; st.y += dy; if (dx && st.lockMoves < 15) { st.lock = 0; st.lockMoves++; } return true; } return false; }
static void rotate(int dir) {
  int r = (st.r + dir + 4) % 4; static const int K[5][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {2, 0}};
  for (int k = 0; k < 5; k++) { int dx = k == 4 && dir < 0 ? -2 : K[k][0]; if (fits(st.p, r, st.x + dx, st.y + K[k][1])) { st.r = r; st.x += dx; st.y += K[k][1]; if (st.lockMoves < 15) { st.lock = 0; st.lockMoves++; } sfx(SFX_CLICK); return; } }
}
static void update(const Input *in, float dt) {
  if (st.shake > 0) st.shake = maxf(0, st.shake - dt * 40);
  if (st.flash > 0) st.flash -= dt;
  sparks_step(&SP, dt, 1); pops_step(&PO, dt, 0);
  if (st.mode == M_OVER) { st.dead += dt; return; }
  if (st.mode == M_READY) { if (in->down & (K_A | K_B | K_LEFT | K_RIGHT | K_DOWN | K_UP | K_X)) { st.mode = M_PLAY; PLAYED[G_BLOCKS]++; } else return; }
  st.t += dt;
  if (MODE == 1) { st.left -= dt; if (st.left <= 0) { st.left = 0; sfx(SFX_CLEAR); finish("TIME!"); return; } }
  if (st.mode == M_CLEAR) { st.clearT -= dt; if (st.clearT <= 0) remove_lines(); return; }
  if (in->down & K_A) rotate(1);
  if (in->down & K_B) rotate(-1);
  if ((in->down & (K_X | K_Y)) && !st.held) { int h = st.hold; st.hold = st.p; st.held = true; sfx(SFX_FLAG); if (h < 0) next_piece(); else spawn_piece(h); st.held = true; return; }
  /* left/right with auto-repeat */
  int dir = (in->held & K_RIGHT) ? 1 : (in->held & K_LEFT) ? -1 : 0;
  if (in->down & K_LEFT) { try_move(-1, 0); st.das = 0; st.dasDir = -1; sfx(SFX_MOVE); }
  else if (in->down & K_RIGHT) { try_move(1, 0); st.das = 0; st.dasDir = 1; sfx(SFX_MOVE); }
  else if (dir && dir == st.dasDir) { st.das += dt; while (st.das > DAS) { try_move(dir, 0); st.das -= ARR; } }
  if (in->down & K_UP) { int d = ghost_y() - st.y; st.score += d * 2; st.y += d; st.shake = 3; burst(&SP, OX + (st.x + 2) * CS, OY + (st.y + 3) * CS, 6, 100, 200, .3f, 12); lock_piece(); return; }
  float g = maxf(.04f, .8f - (st.level - 1) * .075f) * (my_perk(1) ? 1.25f : 1);
  if (in->held & K_DOWN) g = minf(g, .04f);
  st.fall += dt;
  while (st.fall >= g) { st.fall -= g; if (try_move(0, 1)) { if (in->held & K_DOWN) st.score++; } else break; }
  if (!fits(st.p, st.r, st.x, st.y + 1)) { st.lock += dt; if (st.lock >= (my_perk(2) ? .85f : LOCK)) lock_piece(); } else st.lock = 0;
  LIVE[G_BLOCKS] = st.score;
}
static void mini(int p, float x, float y, float s) {
  if (p < 0) return; Col c = pcol(p); int x0 = 4, x1 = -1, y0 = 4, y1 = -1;
  for (int cy = 0; cy < 4; cy++) for (int cx = 0; cx < 4; cx++) if (cell(p, 0, cx, cy)) { if (cx < x0) x0 = cx; if (cx > x1) x1 = cx; if (cy < y0) y0 = cy; if (cy > y1) y1 = cy; }
  float w = (x1 - x0 + 1) * s, h = (y1 - y0 + 1) * s;
  for (int cy = 0; cy < 4; cy++) for (int cx = 0; cx < 4; cx++) if (cell(p, 0, cx, cy)) fill_rrect(x - w / 2 + (cx - x0) * s + 2, y - h / 2 + (cy - y0) * s + 2, s - 4, s - 4, s * .22f, c);
}
static void draw_top(void) {
  Col ink = cINK(), bg = cBG(); char b[24]; bool lost = st.mode == M_OVER;
  backdrop(0, 0);
  pen_depth(Z_BACK, 0); fill_rect(OX - 6, OY - 6, BW * CS + 12, BH * CS + 12, tint(.12f)); fill_rect(OX, OY, BW * CS, BH * CS, bg);
  for (int y = 0; y < BH; y++) {
    bool clr = false; for (int i = 0; i < st.nclear; i++) if (st.clearing[i] == y) clr = true;
    for (int x = 0; x < BW; x++) if (st.g[y][x]) { float px = OX + x * CS, py = OY + y * CS;
      bool out = lost && st.dead * 900 > (BH - y) * CS;
      if (clr && fmodf(st.clearT * 20, 2) < 1) { pen_depth(Z_MID, 0); fill_rrect(px + 2, py + 2, CS - 4, CS - 4, 6, cPAPER()); }
      else pixel_cube(px + 2, py + 2, CS - 4, 6, pcol(st.g[y][x] - 1), out); }
  }
  if (st.mode == M_PLAY || st.mode == M_READY) {
    int gy = ghost_y(); Col c = pcol(st.p);
    for (int cy = 0; cy < 4; cy++) for (int cx = 0; cx < 4; cx++) if (cell(st.p, st.r, cx, cy)) {
      float px = OX + (st.x + cx) * CS; pen_depth(Z_BACK + .02f, 0);
      if (gy + cy >= 0) stroke_rrect(px + 3, OY + (gy + cy) * CS + 3, CS - 6, CS - 6, 6, 2, tint(.5f));
      if (st.y + cy >= 0) { pen_depth(Z_PLAYER, 0); fill_rrect(px + 2, OY + (st.y + cy) * CS + 2, CS - 4, CS - 4, 6, c); } }
  }
  /* panels: hold on the left, next on the right */
  pen_depth(Z_MID, 0);
  text_c("HOLD", OX - 120, 50, 4, ink, NULL); stroke_rrect(OX - 190, 74, 140, 90, 16, 3, ink); mini(st.hold, OX - 120, 119, 26);
  text_c("NEXT", OX + BW * CS + 120, 50, 4, ink, NULL); for (int i = 0; i < 3; i++) mini(st.next[i], OX + BW * CS + 120, 110 + i * 80, i ? 20 : 26);
  text_c("LINES", OX - 120, 240, 4, ink, NULL); snprintf(b, sizeof b, "%d", st.lines); text_c(b, OX - 120, 300, 8, ink, NULL);
  text_c("LEVEL", OX - 120, 380, 4, ink, NULL); snprintf(b, sizeof b, "%d", st.level); text_c(b, OX - 120, 440, 8, ink, NULL);
  if (MODE == 1) { snprintf(b, sizeof b, "%d:%02d", (int)st.left / 60, (int)ceilf(st.left) % 60); text_c(b, OX + BW * CS + 120, 420, 7, ink, NULL); }
  if (MODE == 2) { snprintf(b, sizeof b, "%d LEFT", st.lines >= 40 ? 0 : 40 - st.lines); text_c(b, OX + BW * CS + 120, 420, 5, ink, NULL); }
  sparks_draw(&SP); pops_draw(&PO);
  if (st.mode == M_READY) { pen_depth(Z_POP, 0); text_c("PRESS A", VW / 2, VH / 2, 5, bg, &ink); }
}
static void draw_bottom(void) {
  char b[40]; const char *status = b;
  if (st.mode == M_READY) status = "READY";
  else if (st.mode == M_OVER) status = st.msg;
  else snprintf(b, sizeof b, "LEVEL %d   %d LINES", st.level, st.lines);
  score_card("PHILLY BLOCKS", st.score, BEST[G_BLOCKS], status, "LEFT/RIGHT  A/B: TURN  UP: DROP  X: HOLD");
}
static float shake(void) { return st.shake; }
static bool running(void) { return st.mode == M_PLAY || st.mode == M_CLEAR; }
static int score_(void) { return st.score; }
static bool over_(void) { return st.mode == M_OVER; }
const GameDef GAME_BLOCKS = {"PHILLY BLOCKS", G_BLOCKS, start, update, draw_top, draw_bottom, shake, NULL, running, score_, over_};
