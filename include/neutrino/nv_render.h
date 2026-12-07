#ifndef NV_RENDER_H
#define NV_RENDER_H

#include "nv_core.h"

typedef struct nv_font nv_font;

typedef enum nv_text_align {
    NV_TEXT_LEFT = 0,
    NV_TEXT_CENTER = 1,
    NV_TEXT_RIGHT = 2
} nv_text_align;

typedef struct nv_canvas {
    uint32_t *pixels;
    int width;
    int height;
    int stride;
    nv_rect clip;
    bool own_pixels;
    uint32_t *damage;
    int damage_count;
} nv_canvas;

nv_canvas *nv_canvas_create(int width, int height);
void nv_canvas_destroy(nv_canvas *canvas);
void nv_canvas_resize(nv_canvas *canvas, int width, int height);
void nv_canvas_set_clip(nv_canvas *canvas, nv_rect clip);
void nv_canvas_reset_clip(nv_canvas *canvas);
nv_rect nv_canvas_clip(const nv_canvas *canvas);

void nv_canvas_clear(nv_canvas *canvas, nv_color color);
void nv_canvas_fill_rect(nv_canvas *canvas, nv_rect rect, nv_color color);
void nv_canvas_fill_round_rect(nv_canvas *canvas, nv_rect rect, float radius, nv_color color);
void nv_canvas_stroke_rect(nv_canvas *canvas, nv_rect rect, float thickness, nv_color color);
void nv_canvas_stroke_round_rect(nv_canvas *canvas, nv_rect rect, float radius, float thickness, nv_color color);
void nv_canvas_draw_line(nv_canvas *canvas, float x0, float y0, float x1, float y1, float thickness, nv_color color);
void nv_canvas_fill_circle(nv_canvas *canvas, float cx, float cy, float radius, nv_color color);
void nv_canvas_stroke_circle(nv_canvas *canvas, float cx, float cy, float radius, float thickness, nv_color color);
void nv_canvas_draw_image(nv_canvas *canvas, int x, int y, const uint32_t *src, int src_w, int src_h, int src_stride, float alpha);
void nv_canvas_fill_vertical_gradient(nv_canvas *canvas, nv_rect rect, nv_color top, nv_color bottom);
void nv_canvas_fill_horizontal_gradient(nv_canvas *canvas, nv_rect rect, nv_color left, nv_color right);
void nv_canvas_draw_shadow(nv_canvas *canvas, nv_rect rect, float radius, float spread, nv_color tint, float alpha);
void nv_canvas_draw_progress_arc(nv_canvas *canvas, float cx, float cy, float radius, float thickness, float progress, nv_color track, nv_color fill);
void nv_canvas_draw_sparkline(nv_canvas *canvas, nv_rect box, const float *values, int count, float min_value, float max_value, nv_color line, nv_color fill_area);
void nv_canvas_draw_dashed_line(nv_canvas *canvas, float x0, float y0, float x1, float y1, float thickness, float dash, float gap, nv_color color);

nv_font *nv_font_load(const char *path, float pixel_size);
nv_font *nv_font_default(float pixel_size);
void nv_font_destroy(nv_font *font);
float nv_font_size(const nv_font *font);
float nv_font_line_height(const nv_font *font);
float nv_font_ascent(const nv_font *font);
float nv_font_descent(const nv_font *font);
float nv_text_width(const nv_font *font, const char *text);
int nv_text_glyphs(const nv_font *font, const char *text, int *out_widths, int max_glyphs);

void nv_canvas_draw_text(nv_canvas *canvas, const nv_font *font, float x, float y, const char *text, nv_color color);
void nv_canvas_draw_text_aligned(nv_canvas *canvas, const nv_font *font, nv_rect box, const char *text, nv_text_align align, nv_color color);
void nv_canvas_draw_text_wrapped(nv_canvas *canvas, const nv_font *font, nv_rect box, const char *text, nv_color color, int *out_height);

#endif
