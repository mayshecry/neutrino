#include "neutrino/nv_render.h"
#include "neutrino/nv_config.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#if NV_ENABLE_TTF
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#endif

#include "font8x8_clean.h"

struct nv_font {
    float pixel_size;
    float line_height;
    float ascent;
    float descent;
    float scale;
    int atlas_w;
    int atlas_h;
    uint8_t *atlas;
    int *glyph_x;
    int *glyph_y;
    int *glyph_w;
    int *glyph_h;
    int *glyph_yoff;
    float *glyph_advance;
    int glyph_count;
    int atlas_pen_x;
    int atlas_pen_y;
    int atlas_row_h;
    bool is_ttf;
#if NV_ENABLE_TTF
    stbtt_fontinfo ttf;
    unsigned char *ttf_data;
    size_t ttf_size;
#endif
};

static uint32_t blend_pixel(uint32_t dst, uint32_t src, float alpha) {
    uint32_t a = (uint32_t)(alpha * 255.0f + 0.5f);
    if (a == 0) return dst;
    if (a >= 255) return src;
    uint32_t ia = 255 - a;
    uint32_t dr = (dst >> 16) & 0xFF;
    uint32_t dg = (dst >> 8) & 0xFF;
    uint32_t db = dst & 0xFF;
    uint32_t sr = (src >> 16) & 0xFF;
    uint32_t sg = (src >> 8) & 0xFF;
    uint32_t sb = src & 0xFF;
    uint32_t rr = (sr * a + dr * ia) / 255;
    uint32_t rg = (sg * a + dg * ia) / 255;
    uint32_t rb = (sb * a + db * ia) / 255;
    uint32_t ra = a + ((dst >> 24) & 0xFF) * ia / 255;
    return (ra << 24) | (rr << 16) | (rg << 8) | rb;
}

static inline void put_pixel(nv_canvas *c, int x, int y, uint32_t color, float alpha) {
    if (x < 0 || y < 0 || x >= c->width || y >= c->height) return;
    nv_rect clip = c->clip;
    if (x < (int)clip.x || y < (int)clip.y ||
        x >= (int)(clip.x + clip.w) || y >= (int)(clip.y + clip.h)) return;
    uint32_t *p = c->pixels + (size_t)y * (size_t)c->stride + (size_t)x;
    *p = blend_pixel(*p, color, alpha);
}

static inline void put_pixel_opaque(nv_canvas *c, int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= c->width || y >= c->height) return;
    nv_rect clip = c->clip;
    if (x < (int)clip.x || y < (int)clip.y ||
        x >= (int)(clip.x + clip.w) || y >= (int)(clip.y + clip.h)) return;
    c->pixels[(size_t)y * (size_t)c->stride + (size_t)x] = color;
}

nv_canvas *nv_canvas_create(int width, int height) {
    nv_canvas *c = (nv_canvas *)nv_calloc(1, sizeof(nv_canvas));
    if (!c) return NULL;
    c->width = width;
    c->height = height;
    c->stride = width;
    c->pixels = (uint32_t *)nv_calloc((size_t)width * (size_t)height, sizeof(uint32_t));
    c->own_pixels = true;
    c->clip = nv_rect_make(0, 0, (float)width, (float)height);
    return c;
}

void nv_canvas_destroy(nv_canvas *c) {
    if (!c) return;
    if (c->own_pixels && c->pixels) {
        nv_free(c->pixels, (size_t)c->stride * (size_t)c->height * sizeof(uint32_t));
    }
    nv_free(c, sizeof(nv_canvas));
}

void nv_canvas_resize(nv_canvas *c, int width, int height) {
    if (width <= 0 || height <= 0) return;
    uint32_t *pixels = (uint32_t *)nv_calloc((size_t)width * (size_t)height, sizeof(uint32_t));
    if (!pixels) return;
    if (c->own_pixels && c->pixels) {
        nv_free(c->pixels, (size_t)c->stride * (size_t)c->height * sizeof(uint32_t));
    }
    c->pixels = pixels;
    c->width = width;
    c->height = height;
    c->stride = width;
    c->own_pixels = true;
    c->clip = nv_rect_make(0, 0, (float)width, (float)height);
}

void nv_canvas_set_clip(nv_canvas *c, nv_rect clip) {
    c->clip = nv_rect_intersect(clip, nv_rect_make(0, 0, (float)c->width, (float)c->height));
}

void nv_canvas_reset_clip(nv_canvas *c) {
    c->clip = nv_rect_make(0, 0, (float)c->width, (float)c->height);
}

nv_rect nv_canvas_clip(const nv_canvas *c) {
    return c->clip;
}

void nv_canvas_clear(nv_canvas *c, nv_color color) {
    int y, x;
    nv_canvas_reset_clip(c);
    for (y = 0; y < c->height; y++) {
        uint32_t *row = c->pixels + (size_t)y * (size_t)c->stride;
        for (x = 0; x < c->width; x++) {
            row[x] = color;
        }
    }
}

void nv_canvas_fill_rect(nv_canvas *c, nv_rect r, nv_color color) {
    int x0 = (int)floorf(r.x);
    int y0 = (int)floorf(r.y);
    int x1 = (int)ceilf(r.x + r.w);
    int y1 = (int)ceilf(r.y + r.h);
    int x, y;
    float a = NV_COLOR_A(color) / 255.0f;
    if (a <= 0.0f) return;
    nv_rect clipped = nv_rect_intersect(r, c->clip);
    if (nv_rect_empty(clipped)) return;
    x0 = (int)floorf(clipped.x);
    y0 = (int)floorf(clipped.y);
    x1 = (int)ceilf(clipped.x + clipped.w);
    y1 = (int)ceilf(clipped.y + clipped.h);
    if (a >= 1.0f) {
        for (y = y0; y < y1; y++) {
            uint32_t *row = c->pixels + (size_t)y * (size_t)c->stride;
            for (x = x0; x < x1; x++) {
                row[x] = color;
            }
        }
    } else {
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                put_pixel(c, x, y, color, a);
            }
        }
    }
}

static float rounded_rect_sdf(float px, float py, nv_rect r, float radius) {
    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f;
    float hx = r.w * 0.5f - radius;
    float hy = r.h * 0.5f - radius;
    float dx = fabsf(px - cx) - hx;
    float dy = fabsf(py - cy) - hy;
    float ox = dx > 0.0f ? dx : 0.0f;
    float oy = dy > 0.0f ? dy : 0.0f;
    float outside = sqrtf(ox * ox + oy * oy);
    float inside = dx < 0.0f && dy < 0.0f ? (dx > dy ? dx : dy) : 0.0f;
    return outside + inside - radius;
}

void nv_canvas_fill_round_rect(nv_canvas *c, nv_rect r, float radius, nv_color color) {
    if (radius <= 0.5f) {
        nv_canvas_fill_rect(c, r, color);
        return;
    }
    int x0 = (int)floorf(r.x) - 1;
    int y0 = (int)floorf(r.y) - 1;
    int x1 = (int)ceilf(r.x + r.w) + 1;
    int y1 = (int)ceilf(r.y + r.h) + 1;
    int x, y;
    float a = NV_COLOR_A(color) / 255.0f;
    if (a <= 0.0f) return;
    nv_rect clipped = nv_rect_intersect(r, c->clip);
    if (nv_rect_empty(clipped)) return;
    if (x0 < (int)clipped.x) x0 = (int)clipped.x;
    if (y0 < (int)clipped.y) y0 = (int)clipped.y;
    if (x1 > (int)(clipped.x + clipped.w)) x1 = (int)(clipped.x + clipped.w);
    if (y1 > (int)(clipped.y + clipped.h)) y1 = (int)(clipped.y + clipped.h);
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float d = rounded_rect_sdf((float)x + 0.5f, (float)y + 0.5f, r, radius);
            float cov = 0.5f - d;
            if (cov <= 0.0f) continue;
            if (cov > 1.0f) cov = 1.0f;
            put_pixel(c, x, y, color, a * cov);
        }
    }
}

void nv_canvas_stroke_rect(nv_canvas *c, nv_rect r, float thickness, nv_color color) {
    float t = thickness;
    nv_canvas_fill_rect(c, nv_rect_make(r.x, r.y, r.w, t), color);
    nv_canvas_fill_rect(c, nv_rect_make(r.x, r.y + r.h - t, r.w, t), color);
    nv_canvas_fill_rect(c, nv_rect_make(r.x, r.y + t, t, r.h - t * 2.0f), color);
    nv_canvas_fill_rect(c, nv_rect_make(r.x + r.w - t, r.y + t, t, r.h - t * 2.0f), color);
}

void nv_canvas_stroke_round_rect(nv_canvas *c, nv_rect r, float radius, float thickness, nv_color color) {
    if (radius <= 0.5f) {
        nv_canvas_stroke_rect(c, r, thickness, color);
        return;
    }
    int x0 = (int)floorf(r.x) - 1;
    int y0 = (int)floorf(r.y) - 1;
    int x1 = (int)ceilf(r.x + r.w) + 1;
    int y1 = (int)ceilf(r.y + r.h) + 1;
    int x, y;
    float a = NV_COLOR_A(color) / 255.0f;
    if (a <= 0.0f) return;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float d = rounded_rect_sdf((float)x + 0.5f, (float)y + 0.5f, r, radius);
            float dist = fabsf(d) - thickness * 0.5f;
            float cov = 0.5f - dist;
            if (cov <= 0.0f) continue;
            if (cov > 1.0f) cov = 1.0f;
            put_pixel(c, x, y, color, a * cov);
        }
    }
}

void nv_canvas_draw_line(nv_canvas *c, float x0, float y0, float x1, float y1, float thickness, nv_color color) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float nx = -dy / len * thickness * 0.5f;
    float ny = dx / len * thickness * 0.5f;
    nv_rect bounds = nv_rect_make(
        (x0 + x1) * 0.5f - fabsf(nx) - thickness,
        (y0 + y1) * 0.5f - fabsf(ny) - thickness,
        fabsf(x1 - x0) + fabsf(nx) * 2.0f + thickness * 2.0f,
        fabsf(y1 - y0) + fabsf(ny) * 2.0f + thickness * 2.0f);
    nv_rect clipped = nv_rect_intersect(bounds, c->clip);
    if (nv_rect_empty(clipped)) return;

    float area_x0 = x0 + nx;
    float area_y0 = y0 + ny;
    float area_x1 = x1 + nx;
    float area_y1 = y1 + ny;
    float area_x2 = x1 - nx;
    float area_y2 = y1 - ny;
    float area_x3 = x0 - nx;
    float area_y3 = y0 - ny;

    int px0 = (int)floorf(clipped.x);
    int py0 = (int)floorf(clipped.y);
    int px1 = (int)ceilf(clipped.x + clipped.w);
    int py1 = (int)ceilf(clipped.y + clipped.h);

    float ux = dx / (len * len);
    float uy = dy / (len * len);
    float alpha = NV_COLOR_A(color) / 255.0f;
    int py, px;

    for (py = py0; py < py1; py++) {
        for (px = px0; px < px1; px++) {
            float qx = (float)px + 0.5f - area_x0;
            float qy = (float)py + 0.5f - area_y0;
            float t = qx * ux + qy * uy;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            float projx = area_x0 + t * dx;
            float projy = area_y0 + t * dy;
            float ddx = (float)px + 0.5f - projx;
            float ddy = (float)py + 0.5f - projy;
            float dist2 = ddx * ddx + ddy * ddy;
            float half = thickness * 0.5f;
            float dist = sqrtf(dist2);
            float cov = half + 0.5f - dist;
            if (cov <= 0.0f) continue;
            if (cov > 1.0f) cov = 1.0f;
            put_pixel(c, px, py, color, alpha * cov);
        }
    }
    (void)area_x1; (void)area_y1; (void)area_x2; (void)area_y2; (void)area_x3; (void)area_y3;
}

void nv_canvas_fill_circle(nv_canvas *c, float cx, float cy, float radius, nv_color color) {
    int x0 = (int)floorf(cx - radius) - 1;
    int y0 = (int)floorf(cy - radius) - 1;
    int x1 = (int)ceilf(cx + radius) + 1;
    int y1 = (int)ceilf(cy + radius) + 1;
    int x, y;
    float a = NV_COLOR_A(color) / 255.0f;
    if (a <= 0.0f) return;
    nv_rect clipped = nv_rect_intersect(nv_rect_make(cx - radius, cy - radius, radius * 2, radius * 2), c->clip);
    if (nv_rect_empty(clipped)) return;
    if (x0 < (int)clipped.x) x0 = (int)clipped.x;
    if (y0 < (int)clipped.y) y0 = (int)clipped.y;
    if (x1 > (int)(clipped.x + clipped.w)) x1 = (int)(clipped.x + clipped.w);
    if (y1 > (int)(clipped.y + clipped.h)) y1 = (int)(clipped.y + clipped.h);
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float dx = (float)x + 0.5f - cx;
            float dy = (float)y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy);
            float cov = radius + 0.5f - d;
            if (cov <= 0.0f) continue;
            if (cov > 1.0f) cov = 1.0f;
            put_pixel(c, x, y, color, a * cov);
        }
    }
}

void nv_canvas_stroke_circle(nv_canvas *c, float cx, float cy, float radius, float thickness, nv_color color) {
    float a = NV_COLOR_A(color) / 255.0f;
    int x0 = (int)floorf(cx - radius - thickness) - 1;
    int y0 = (int)floorf(cy - radius - thickness) - 1;
    int x1 = (int)ceilf(cx + radius + thickness) + 1;
    int y1 = (int)ceilf(cy + radius + thickness) + 1;
    int x, y;
    if (a <= 0.0f) return;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float dx = (float)x + 0.5f - cx;
            float dy = (float)y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy);
            float dist = fabsf(d - radius) - thickness * 0.5f;
            float cov = 0.5f - dist;
            if (cov <= 0.0f) continue;
            if (cov > 1.0f) cov = 1.0f;
            put_pixel(c, x, y, color, a * cov);
        }
    }
}

void nv_canvas_fill_vertical_gradient(nv_canvas *c, nv_rect r, nv_color top, nv_color bottom) {
    int x0 = (int)floorf(r.x);
    int y0 = (int)floorf(r.y);
    int x1 = (int)ceilf(r.x + r.w);
    int y1 = (int)ceilf(r.y + r.h);
    int x, y;
    float h = r.h > 1.0f ? r.h : 1.0f;
    uint32_t tr = NV_COLOR_R(top), tg = NV_COLOR_G(top), tb = NV_COLOR_B(top), ta = NV_COLOR_A(top);
    uint32_t br = NV_COLOR_R(bottom), bg = NV_COLOR_G(bottom), bb = NV_COLOR_B(bottom), ba = NV_COLOR_A(bottom);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > c->width) x1 = c->width;
    if (y1 > c->height) y1 = c->height;
    for (y = y0; y < y1; y++) {
        float t = ((float)y - r.y) / h;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        uint32_t rr = (uint32_t)((float)tr + ((float)br - (float)tr) * t);
        uint32_t rg = (uint32_t)((float)tg + ((float)bg - (float)tg) * t);
        uint32_t rb = (uint32_t)((float)tb + ((float)bb - (float)tb) * t);
        uint32_t ra = (uint32_t)((float)ta + ((float)ba - (float)ta) * t);
        uint32_t col = (ra << 24) | (rr << 16) | (rg << 8) | rb;
        for (x = x0; x < x1; x++) {
            put_pixel(c, x, y, col, 1.0f);
        }
    }
}

void nv_canvas_fill_horizontal_gradient(nv_canvas *c, nv_rect r, nv_color left, nv_color right) {
    int x0 = (int)floorf(r.x);
    int y0 = (int)floorf(r.y);
    int x1 = (int)ceilf(r.x + r.w);
    int y1 = (int)ceilf(r.y + r.h);
    int x, y;
    float w = r.w > 1.0f ? r.w : 1.0f;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > c->width) x1 = c->width;
    if (y1 > c->height) y1 = c->height;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float t = ((float)x - r.x) / w;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            uint32_t rr = (uint32_t)((float)NV_COLOR_R(left) + ((float)NV_COLOR_R(right) - (float)NV_COLOR_R(left)) * t);
            uint32_t rg = (uint32_t)((float)NV_COLOR_G(left) + ((float)NV_COLOR_G(right) - (float)NV_COLOR_G(left)) * t);
            uint32_t rb = (uint32_t)((float)NV_COLOR_B(left) + ((float)NV_COLOR_B(right) - (float)NV_COLOR_B(left)) * t);
            uint32_t ra = (uint32_t)((float)NV_COLOR_A(left) + ((float)NV_COLOR_A(right) - (float)NV_COLOR_A(left)) * t);
            uint32_t col = (ra << 24) | (rr << 16) | (rg << 8) | rb;
            put_pixel(c, x, y, col, 1.0f);
        }
    }
}

void nv_canvas_draw_shadow(nv_canvas *c, nv_rect r, float radius, float spread, nv_color tint, float alpha) {
    if (alpha <= 0.0f) return;
    if (alpha > 1.0f) alpha = 1.0f;
    float a = NV_COLOR_A(tint) / 255.0f * alpha;
    if (a <= 0.0f) return;
    nv_rect bounds = nv_rect_make(r.x - spread, r.y - spread, r.w + spread * 2.0f, r.h + spread * 2.0f);
    int x0 = (int)floorf(bounds.x);
    int y0 = (int)floorf(bounds.y);
    int x1 = (int)ceilf(bounds.x + bounds.w);
    int y1 = (int)ceilf(bounds.y + bounds.h);
    int x, y;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > c->width) x1 = c->width;
    if (y1 > c->height) y1 = c->height;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float px = (float)x + 0.5f;
            float py = (float)y + 0.5f;
            float inner = rounded_rect_sdf(px, py, r, radius);
            float outer = rounded_rect_sdf(px, py, bounds, radius + spread);
            if (outer > 0.0f) continue;
            float edge = inner + spread;
            float t = edge / (spread + 1.0f);
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            float fade = (1.0f - t) * (1.0f - t);
            float cov = 0.0f;
            if (inner < 0.0f) cov = 1.0f;
            else cov = fade;
            if (cov <= 0.0f) continue;
            put_pixel(c, x, y, tint, a * cov);
        }
    }
}

void nv_canvas_draw_progress_arc(nv_canvas *c, float cx, float cy, float radius, float thickness, float progress, nv_color track, nv_color fill) {
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;
    nv_canvas_stroke_circle(c, cx, cy, radius, thickness, track);
    if (progress <= 0.001f) return;
    float start = -3.14159265f * 0.5f;
    float end = start + 3.14159265f * 2.0f * progress;
    float a = NV_COLOR_A(fill) / 255.0f;
    float half = thickness * 0.5f;
    int x0 = (int)floorf(cx - radius - thickness);
    int y0 = (int)floorf(cy - radius - thickness);
    int x1 = (int)ceilf(cx + radius + thickness);
    int y1 = (int)ceilf(cy + radius + thickness);
    int x, y;
    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x++) {
            float px = (float)x + 0.5f - cx;
            float py = (float)y + 0.5f - cy;
            float ang = atan2f(py, px);
            if (ang < start) ang += 6.2831853f;
            if (ang > end) continue;
            float d = sqrtf(px * px + py * py);
            float dist = fabsf(d - radius) - half;
            float cov = 0.5f - dist;
            if (cov <= 0.0f) continue;
            if (cov > 1.0f) cov = 1.0f;
            put_pixel(c, x, y, fill, a * cov);
        }
    }
}

void nv_canvas_draw_sparkline(nv_canvas *c, nv_rect box, const float *values, int count, float min_value, float max_value, nv_color line, nv_color fill_area) {
    if (count < 2 || box.w < 2.0f || box.h < 2.0f) return;
    float range = max_value - min_value;
    if (range < 0.0001f) range = 1.0f;
    float prev_x = box.x;
    float prev_t = (values[0] - min_value) / range;
    if (prev_t < 0.0f) prev_t = 0.0f;
    if (prev_t > 1.0f) prev_t = 1.0f;
    float prev_y = box.y + box.h - prev_t * box.h;
    int i;
    if (fill_area != 0) {
        float base_y = box.y + box.h;
        for (i = 1; i < count; i++) {
            float t = (float)i / (float)(count - 1);
            float x = box.x + t * box.w;
            float v = (values[i] - min_value) / range;
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            float y = box.y + box.h - v * box.h;
            float x0 = prev_x, y0 = prev_y, x1 = x, y1 = y;
            if (x1 < x0) { float tx = x0; x0 = x1; x1 = tx; float ty = y0; y0 = y1; y1 = ty; }
            int sx = (int)floorf(x0);
            int sx1 = (int)ceilf(x1);
            int xx;
            for (xx = sx; xx <= sx1; xx++) {
                if (xx < (int)box.x || xx >= (int)(box.x + box.w)) continue;
                float u = x1 > x0 ? ((float)xx + 0.5f - x0) / (x1 - x0) : 0.0f;
                if (u < 0.0f) u = 0.0f;
                if (u > 1.0f) u = 1.0f;
                float y_at = y0 + (y1 - y0) * u;
                int yy;
                int y_from = (int)floorf(y_at);
                int y_to = (int)ceilf(base_y);
                for (yy = y_from; yy < y_to; yy++) {
                    if (yy < (int)box.y || yy >= (int)(box.y + box.h)) continue;
                    put_pixel(c, xx, yy, fill_area, 0.28f);
                }
            }
            prev_x = x;
            prev_y = y;
        }
    }
    prev_x = box.x;
    prev_t = (values[0] - min_value) / range;
    if (prev_t < 0.0f) prev_t = 0.0f;
    if (prev_t > 1.0f) prev_t = 1.0f;
    prev_y = box.y + box.h - prev_t * box.h;
    for (i = 1; i < count; i++) {
        float t = (float)i / (float)(count - 1);
        float x = box.x + t * box.w;
        float v = (values[i] - min_value) / range;
        if (v < 0.0f) v = 0.0f;
        if (v > 1.0f) v = 1.0f;
        float y = box.y + box.h - v * box.h;
        nv_canvas_draw_line(c, prev_x, prev_y, x, y, 2.0f, line);
        prev_x = x;
        prev_y = y;
    }
}

void nv_canvas_draw_dashed_line(nv_canvas *c, float x0, float y0, float x1, float y1, float thickness, float dash, float gap, nv_color color) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) return;
    float ux = dx / len;
    float uy = dy / len;
    float pos = 0.0f;
    bool drawing = true;
    float period = dash + gap;
    if (period < 1.0f) period = 1.0f;
    while (pos < len) {
        float seg = drawing ? dash : gap;
        float end = pos + seg;
        if (end > len) end = len;
        if (drawing) {
            float ax = x0 + ux * pos;
            float ay = y0 + uy * pos;
            float bx = x0 + ux * end;
            float by = y0 + uy * end;
            nv_canvas_draw_line(c, ax, ay, bx, by, thickness, color);
        }
        pos = end;
        drawing = !drawing;
    }
}

void nv_canvas_draw_image(nv_canvas *c, int x, int y, const uint32_t *src, int src_w, int src_h, int src_stride, float alpha) {
    int sy, sx;
    if (alpha <= 0.0f) return;
    if (alpha > 1.0f) alpha = 1.0f;
    for (sy = 0; sy < src_h; sy++) {
        int dy = y + sy;
        if (dy < 0 || dy >= c->height) continue;
        if (dy < (int)c->clip.y || dy >= (int)(c->clip.y + c->clip.h)) continue;
        const uint32_t *row = src + (size_t)sy * (size_t)src_stride;
        for (sx = 0; sx < src_w; sx++) {
            int dx = x + sx;
            if (dx < 0 || dx >= c->width) continue;
            if (dx < (int)c->clip.x || dx >= (int)(c->clip.x + c->clip.w)) continue;
            uint32_t sp = row[sx];
            float sa = NV_COLOR_A(sp) / 255.0f * alpha;
            if (sa <= 0.0f) continue;
            uint32_t *dp = c->pixels + (size_t)dy * (size_t)c->stride + (size_t)dx;
            *dp = blend_pixel(*dp, sp, sa);
        }
    }
}

static int atlas_alloc_glyph(nv_font *font, int w, int h) {
    int pad = 1;
    if (font->atlas_pen_x + w + pad > font->atlas_w) {
        font->atlas_pen_x = pad;
        font->atlas_pen_y += font->atlas_row_h + pad;
        font->atlas_row_h = 0;
    }
    if (font->atlas_pen_y + h + pad > font->atlas_h) {
        return -1;
    }
    int x = font->atlas_pen_x;
    int y = font->atlas_pen_y;
    font->atlas_pen_x += w + pad;
    if (h > font->atlas_row_h) font->atlas_row_h = h;
    return y * font->atlas_w + x;
}

static void font_rasterize_ttf(nv_font *font, int codepoint) {
#if NV_ENABLE_TTF
    if (!font->is_ttf) return;
    if (codepoint < 0 || codepoint >= font->glyph_count) return;
    if (font->glyph_w[codepoint] != -1) return;
    int w = 0, h = 0;
    int g = stbtt_FindGlyphIndex(&font->ttf, codepoint);
    if (g == 0 && codepoint != 0) {
        font->glyph_w[codepoint] = 0;
        font->glyph_h[codepoint] = 0;
        font->glyph_advance[codepoint] = font->pixel_size * 0.5f;
        return;
    }
    unsigned char *bitmap = stbtt_GetGlyphBitmap(&font->ttf, font->scale, font->scale, g, &w, &h, NULL, NULL);
    if (w <= 0 || h <= 0) {
        font->glyph_w[codepoint] = 0;
        font->glyph_h[codepoint] = 0;
        int adv = 0;
        stbtt_GetGlyphHMetrics(&font->ttf, g, &adv, NULL);
        font->glyph_advance[codepoint] = adv * font->scale;
        if (bitmap) free(bitmap);
        return;
    }
    int slot = atlas_alloc_glyph(font, w, h);
    if (slot < 0) {
        memset(font->atlas, 0, (size_t)font->atlas_w * (size_t)font->atlas_h);
        font->atlas_pen_x = 1;
        font->atlas_pen_y = 1;
        font->atlas_row_h = 0;
        int i;
        for (i = 0; i < font->glyph_count; i++) {
            font->glyph_w[i] = -1;
        }
        slot = atlas_alloc_glyph(font, w, h);
        if (slot < 0) {
            free(bitmap);
            return;
        }
    }
    int gx = slot % font->atlas_w;
    int gy = slot / font->atlas_w;
    int y;
    for (y = 0; y < h; y++) {
        memcpy(font->atlas + (size_t)(gy + y) * (size_t)font->atlas_w + gx, bitmap + (size_t)y * (size_t)w, (size_t)w);
    }
    font->glyph_x[codepoint] = gx;
    font->glyph_y[codepoint] = gy;
    font->glyph_w[codepoint] = w;
    font->glyph_h[codepoint] = h;
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&font->ttf, g, &adv, &lsb);
    font->glyph_advance[codepoint] = adv * font->scale;
    int xoff = 0, yoff = 0, x2 = 0, y2 = 0;
    stbtt_GetGlyphBitmapBox(&font->ttf, g, font->scale, font->scale, &xoff, &yoff, &x2, &y2);
    font->glyph_yoff[codepoint] = yoff;
    free(bitmap);
#else
    (void)font;
    (void)codepoint;
#endif
}

static void font_rasterize_bitmap(nv_font *font, int codepoint) {
    if (codepoint < 0 || codepoint >= font->glyph_count) return;
    if (font->glyph_w[codepoint] != -1) return;
    int cp = codepoint;
    if (cp < 0 || cp > 127) cp = '?';
    const uint8_t *glyph = font8x8_basic[cp];
    int scale = (int)(font->pixel_size / 8.0f + 0.5f);
    if (scale < 1) scale = 1;
    int w = 8 * scale;
    int h = 8 * scale;
    int slot = atlas_alloc_glyph(font, w, h);
    if (slot < 0) {
        font->glyph_w[codepoint] = 0;
        font->glyph_h[codepoint] = 0;
        font->glyph_advance[codepoint] = w;
        return;
    }
    int gx = slot % font->atlas_w;
    int gy = slot / font->atlas_w;
    int y, x;
    font->glyph_yoff[codepoint] = 0;
    for (y = 0; y < h; y++) {
        int row = glyph[y / scale];
        for (x = 0; x < w; x++) {
            int bit = (row >> (x / scale)) & 1;
            font->atlas[(size_t)(gy + y) * (size_t)font->atlas_w + gx + x] = bit ? 255 : 0;
        }
    }
    font->glyph_x[codepoint] = gx;
    font->glyph_y[codepoint] = gy;
    font->glyph_w[codepoint] = w;
    font->glyph_h[codepoint] = h;
    font->glyph_advance[codepoint] = (float)w + scale;
}

static nv_font *font_alloc(int glyph_count) {
    nv_font *font = (nv_font *)nv_calloc(1, sizeof(nv_font));
    if (!font) return NULL;
    font->glyph_count = glyph_count;
    font->glyph_x = (int *)nv_calloc((size_t)glyph_count, sizeof(int));
    font->glyph_y = (int *)nv_calloc((size_t)glyph_count, sizeof(int));
    font->glyph_w = (int *)nv_calloc((size_t)glyph_count, sizeof(int));
    font->glyph_h = (int *)nv_calloc((size_t)glyph_count, sizeof(int));
    font->glyph_yoff = (int *)nv_calloc((size_t)glyph_count, sizeof(int));
    font->glyph_advance = (float *)nv_calloc((size_t)glyph_count, sizeof(float));
    font->atlas_w = 1024;
    font->atlas_h = 1024;
    font->atlas = (uint8_t *)nv_calloc((size_t)font->atlas_w * (size_t)font->atlas_h, 1);
    font->atlas_pen_x = 1;
    font->atlas_pen_y = 1;
    font->atlas_row_h = 0;
    int i;
    for (i = 0; i < glyph_count; i++) {
        font->glyph_w[i] = -1;
    }
    return font;
}

nv_font *nv_font_default(float pixel_size) {
    nv_font *font = font_alloc(128);
    if (!font) return NULL;
    font->pixel_size = pixel_size;
    font->line_height = pixel_size * 1.25f;
    font->ascent = pixel_size * 0.95f;
    font->descent = pixel_size * 0.25f;
    font->scale = 1.0f;
    font->is_ttf = false;
    return font;
}

nv_font *nv_font_load(const char *path, float pixel_size) {
#if NV_ENABLE_TTF
    if (path && *path) {
        FILE *f = fopen(path, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            long size = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (size > 0) {
                unsigned char *data = (unsigned char *)malloc((size_t)size);
                if (data && fread(data, 1, (size_t)size, f) == (size_t)size) {
                    nv_font *font = font_alloc(65536);
                    if (font && stbtt_InitFont(&font->ttf, data, stbtt_GetFontOffsetForIndex(data, 0))) {
                        font->ttf_data = data;
                        font->ttf_size = (size_t)size;
                        font->is_ttf = true;
                        font->pixel_size = pixel_size;
                        font->scale = stbtt_ScaleForPixelHeight(&font->ttf, pixel_size);
                        int ascent = 0, descent = 0, line_gap = 0;
                        stbtt_GetFontVMetrics(&font->ttf, &ascent, &descent, &line_gap);
                        font->ascent = ascent * font->scale;
                        font->descent = -descent * font->scale;
                        font->line_height = font->ascent + font->descent + line_gap * font->scale;
                        fclose(f);
                        return font;
                    }
                    if (font) nv_font_destroy(font);
                }
                if (data) free(data);
            }
            fclose(f);
        }
        nv_log_warn("failed to load font '%s', falling back to builtin", path);
    }
#else
    (void)path;
#endif
    return nv_font_default(pixel_size);
}

void nv_font_destroy(nv_font *font) {
    if (!font) return;
#if NV_ENABLE_TTF
    if (font->ttf_data) free(font->ttf_data);
#endif
    if (font->glyph_x) nv_free(font->glyph_x, (size_t)font->glyph_count * sizeof(int));
    if (font->glyph_y) nv_free(font->glyph_y, (size_t)font->glyph_count * sizeof(int));
    if (font->glyph_w) nv_free(font->glyph_w, (size_t)font->glyph_count * sizeof(int));
    if (font->glyph_h) nv_free(font->glyph_h, (size_t)font->glyph_count * sizeof(int));
    if (font->glyph_yoff) nv_free(font->glyph_yoff, (size_t)font->glyph_count * sizeof(int));
    if (font->glyph_advance) nv_free(font->glyph_advance, (size_t)font->glyph_count * sizeof(float));
    if (font->atlas) nv_free(font->atlas, (size_t)font->atlas_w * (size_t)font->atlas_h);
    nv_free(font, sizeof(nv_font));
}

float nv_font_size(const nv_font *font) { return font->pixel_size; }
float nv_font_line_height(const nv_font *font) { return font->line_height; }
float nv_font_ascent(const nv_font *font) { return font->ascent; }
float nv_font_descent(const nv_font *font) { return font->descent; }

static const uint8_t *utf8_next(const char *s, int *out_cp) {
    const uint8_t *p = (const uint8_t *)s;
    if (!*p) { *out_cp = 0; return p; }
    if (p[0] < 0x80) { *out_cp = p[0]; return p + 1; }
    if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
        *out_cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
        return p + 2;
    }
    if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
        *out_cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        return p + 3;
    }
    *out_cp = '?';
    return p + 1;
}

static float glyph_advance(nv_font *font, int cp) {
    if (cp < 0 || cp >= font->glyph_count) {
        if (font->is_ttf) return font->pixel_size * 0.5f;
        return font->pixel_size;
    }
    if (font->glyph_w[cp] == -1) {
        if (font->is_ttf) font_rasterize_ttf(font, cp);
        else font_rasterize_bitmap(font, cp);
    }
    return font->glyph_advance[cp];
}

float nv_text_width(const nv_font *font, const char *text) {
    nv_font *f = (nv_font *)font;
    float width = 0.0f;
    int cp;
    const char *s = text;
    if (!text) return 0.0f;
    while (*s) {
        s = (const char *)utf8_next(s, &cp);
        width += glyph_advance(f, cp);
    }
    return width;
}

int nv_text_glyphs(const nv_font *font, const char *text, int *out_widths, int max_glyphs) {
    nv_font *f = (nv_font *)font;
    int count = 0;
    int cp;
    const char *s = text;
    if (!text) return 0;
    while (*s && count < max_glyphs) {
        s = (const char *)utf8_next(s, &cp);
        if (out_widths) out_widths[count] = (int)glyph_advance(f, cp);
        count++;
    }
    return count;
}

static void draw_glyph_run(nv_canvas *c, nv_font *font, float x, float y, const char *text, nv_color color) {
    float pen_x = x;
    float baseline = y + font->ascent;
    int cp;
    const char *s = text;
    float alpha = NV_COLOR_A(color) / 255.0f;
    uint32_t rgb = color & 0x00FFFFFFu;
    while (*s) {
        s = (const char *)utf8_next(s, &cp);
        if (cp == '\n') break;
        float adv = glyph_advance(font, cp);
        if (cp >= 0 && cp < font->glyph_count && font->glyph_w[cp] > 0) {
            int gx = font->glyph_x[cp];
            int gy = font->glyph_y[cp];
            int gw = font->glyph_w[cp];
            int gh = font->glyph_h[cp];
            int ox = (int)pen_x;
            int oy = font->is_ttf ? (int)baseline + font->glyph_yoff[cp] : (int)(baseline - font->ascent);
            int py, px;
            for (py = 0; py < gh; py++) {
                for (px = 0; px < gw; px++) {
                    uint8_t cov = font->atlas[(size_t)(gy + py) * (size_t)font->atlas_w + (gx + px)];
                    if (!cov) continue;
                    put_pixel(c, ox + px, oy + py, rgb, alpha * (cov / 255.0f));
                }
            }
        }
        pen_x += adv;
    }
}

void nv_canvas_draw_text(nv_canvas *c, const nv_font *font, float x, float y, const char *text, nv_color color) {
    if (!text || !font) return;
    if (NV_COLOR_A(color) == 0) return;
    draw_glyph_run(c, (nv_font *)font, x, y, text, color);
}

static const char *wrap_line(const nv_font *font, const char *s, float max_width, float *out_width) {
    float width = 0.0f;
    int cp;
    const char *last_space = NULL;
    const char *start = s;
    const char *p = s;
    nv_font *f = (nv_font *)font;
    if (max_width <= 0.0f) {
        while (*p) {
            const char *next = (const char *)utf8_next(p, &cp);
            if (cp == '\n') break;
            width += glyph_advance(f, cp);
            p = next;
        }
        *out_width = width;
        return p;
    }
    while (*p) {
        const char *next = (const char *)utf8_next(p, &cp);
        if (cp == '\n') break;
        float adv = glyph_advance(f, cp);
        if (width + adv > max_width && p != start) break;
        width += adv;
        if (cp == ' ' || cp == '\t') last_space = p;
        p = next;
    }
    if (last_space && last_space > start) {
        const char *check = last_space;
        float w2 = 0.0f;
        while (check < p) {
            const char *n2 = (const char *)utf8_next(check, &cp);
            w2 += glyph_advance(f, cp);
            check = n2;
        }
        *out_width = width - w2;
        return last_space;
    }
    *out_width = width;
    return p;
}

void nv_canvas_draw_text_aligned(nv_canvas *c, const nv_font *font, nv_rect box, const char *text, nv_text_align align, nv_color color) {
    if (!text || !font) return;
    float width = nv_text_width(font, text);
    float x = box.x;
    if (align == NV_TEXT_CENTER) x = box.x + (box.w - width) * 0.5f;
    else if (align == NV_TEXT_RIGHT) x = box.x + box.w - width;
    float y = box.y + (box.h - font->line_height) * 0.5f;
    nv_canvas_draw_text(c, font, x, y, text, color);
}

void nv_canvas_draw_text_wrapped(nv_canvas *c, const nv_font *font, nv_rect box, const char *text, nv_color color, int *out_height) {
    if (!text || !font) return;
    float y = box.y;
    const char *s = text;
    float line_h = font->line_height;
    int max_w = 0;
    while (*s && y + line_h <= box.y + box.h) {
        float line_width = 0.0f;
        const char *end = wrap_line(font, s, box.w, &line_width);
        if (end == s) {
            int cp;
            end = (const char *)utf8_next(s, &cp);
            if (cp == '\n') {
                s = end;
                y += line_h;
                continue;
            }
        }
        char buf[512];
        size_t len = (size_t)(end - s);
        if (len >= sizeof(buf)) len = sizeof(buf) - 1;
        memcpy(buf, s, len);
        buf[len] = '\0';
        while (len > 0 && buf[len - 1] == ' ') buf[--len] = '\0';
        nv_canvas_draw_text(c, font, box.x, y, buf, color);
        s = end;
        while (*s == ' ') s++;
        if (*s == '\n') s++;
        y += line_h;
        if (line_width > (float)max_w) max_w = (int)line_width;
    }
    if (out_height) *out_height = (int)(y - box.y);
}
