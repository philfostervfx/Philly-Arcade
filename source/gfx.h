/* Drawing: a small canvas-like "pen" that turns 2D brand shapes into solid 3D pieces (top screen)
   or flat shapes (bottom screen). Everything ends up as colored triangles in a Batch. */
#pragma once
#include "core.h"

#define FLAT_LOOK 1   /* 1: flat shapes on depth layers. 0: extruded blocks */

typedef struct { int n; float *pt; int nt; uint16_t *tri; float w, h; } Mesh;   /* outline (n points) + triangles; w/h = design size */
extern Mesh MESH_STAR, MESH_X, MESH_TRI, MESH_BOLT, MESH_HOURGLASS, MESH_DIAMOND;

void gfx_init(void);

/* where drawing goes. is3d: top screen (game units 1000 x 600, extruded); else bottom screen pixels (flat) */
void pen_begin(Batch *b, bool is3d);
void pen_save(void);
void pen_restore(void);
void pen_identity(void);
void pen_translate(float x, float y);
void pen_rotate(float r);
void pen_scale(float sx, float sy);
void pen_depth(float z, float depth);      /* front face z and thickness, in world units (z > 0 pops out of the screen) */
float pen_z(void);
float pen_thick(void);

void fill_mesh(const Mesh *m, Col c);
void stroke_mesh(const Mesh *m, float width, Col c);
/* brand shape centred on (x, y), size = its larger side, like the web games' shape() */
void shape(const Mesh *m, float x, float y, float size, float rot, Col c, bool outline, float lw);
void fill_rect(float x, float y, float w, float h, Col c);
void fill_rrect(float x, float y, float w, float h, float r, Col c);
void stroke_rrect(float x, float y, float w, float h, float r, float lw, Col c);
void fill_circle(float x, float y, float r, Col c);
void fill_poly(const float *pts, int n, Col c);   /* convex polygons only */
void fill_tri3(float x0, float y0, float x1, float y1, float x2, float y2, Col c);

/* 5x7 pixel font */
int text_width(const char *s);                     /* in font pixels */
/* draw text with its top-left at (x, y), u = size of one font pixel */
void text_at(const char *s, float x, float y, float u, Col c);
/* centred on (x, y); bg: optional box behind (pad 2 font pixels), pass NULL for none */
void text_c(const char *s, float x, float y, float u, Col c, const Col *bg);
/* the brand smiley (X eyes, tongue), centred, diameter d */
int glyph_bits(char ch, uint8_t rows[7]);   /* a font glyph's width and its 7 rows of bits */
void smiley(float x, float y, float d, Col face, Col ink, Col tongue);

/* colors from the active theme */
float lum(Col c); float contrast(Col a, Col b); Col on(Col fill); Col rd(Col fg, Col bg);
Col cBG(void); Col cINK(void); Col cPINK(void); Col cBLUE(void); Col cPAPER(void);
