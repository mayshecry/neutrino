#include "neutrino/nv_ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct nv_ui_stack_entry {
    nv_rect bounds;
    nv_rect clip;
    nv_rect outer;
    float cursor_x;
    float cursor_y;
    float avail_x;
    float avail_y;
    float avail_w;
    float avail_h;
    uint32_t id;
    nv_ui_dir dir;
    float spacing;
    float padding;
    float line_max_h;
    bool pushed_id;
} nv_ui_stack_entry;

struct nv_ui {
    nv_canvas *canvas;
    const nv_input *input;
    nv_ui_style style;
    nv_font *font;
    bool owns_font;
    uint32_t id;
    uint32_t hot_id;
    uint32_t active_id;
    uint32_t focus_id;
    uint32_t id_stack[NV_UI_ID_STACK_DEPTH];
    int id_depth;
    float cursor_x;
    float cursor_y;
    float line_max_h;
    float content_w;
    float avail_x;
    float avail_y;
    float avail_w;
    float avail_h;
    float spacing;
    float padding;
    nv_ui_dir dir;
    float row_cursor_x;
    float row_max_h;
    nv_ui_stack_entry stack[NV_UI_ID_STACK_DEPTH];
    int stack_depth;
    nv_rect last_rect;
    float drag_start_value;
    bool mouse_was_down;
};

nv_ui_style nv_ui_style_default_dark(void) {
    nv_ui_style s;
    memset(&s, 0, sizeof(s));
    s.window_bg = NV_RGB(18, 18, 24);
    s.panel_bg = NV_RGB(28, 28, 36);
    s.panel_border = NV_RGB(48, 48, 60);
    s.text = NV_RGB(230, 230, 235);
    s.text_dim = NV_RGB(140, 140, 155);
    s.accent = NV_RGB(88, 132, 255);
    s.accent_hover = NV_RGB(110, 150, 255);
    s.accent_active = NV_RGB(70, 110, 230);
    s.button_bg = NV_RGB(42, 42, 54);
    s.button_hover = NV_RGB(56, 56, 72);
    s.button_active = NV_RGB(70, 70, 90);
    s.button_text = NV_RGB(235, 235, 240);
    s.input_bg = NV_RGB(22, 22, 30);
    s.input_border = NV_RGB(55, 55, 70);
    s.input_focus = NV_RGB(88, 132, 255);
    s.input_text = NV_RGB(235, 235, 240);
    s.check_bg = NV_RGB(42, 42, 54);
    s.check_on = NV_RGB(88, 132, 255);
    s.slider_track = NV_RGB(42, 42, 54);
    s.slider_fill = NV_RGB(88, 132, 255);
    s.slider_knob = NV_RGB(240, 240, 245);
    s.separator = NV_RGB(55, 55, 70);
    s.title = NV_RGB(245, 245, 250);
    s.padding = 12.0f;
    s.item_spacing = 8.0f;
    s.item_height = 30.0f;
    s.corner_radius = 6.0f;
    s.border_thickness = 1.0f;
    s.font_size = 16.0f;
    return s;
}

nv_ui_style nv_ui_style_default_light(void) {
    nv_ui_style s;
    memset(&s, 0, sizeof(s));
    s.window_bg = NV_RGB(245, 245, 248);
    s.panel_bg = NV_RGB(255, 255, 255);
    s.panel_border = NV_RGB(220, 220, 228);
    s.text = NV_RGB(25, 25, 32);
    s.text_dim = NV_RGB(110, 110, 125);
    s.accent = NV_RGB(40, 100, 230);
    s.accent_hover = NV_RGB(60, 120, 245);
    s.accent_active = NV_RGB(30, 85, 200);
    s.button_bg = NV_RGB(236, 236, 242);
    s.button_hover = NV_RGB(224, 224, 234);
    s.button_active = NV_RGB(210, 210, 224);
    s.button_text = NV_RGB(25, 25, 32);
    s.input_bg = NV_RGB(255, 255, 255);
    s.input_border = NV_RGB(200, 200, 212);
    s.input_focus = NV_RGB(40, 100, 230);
    s.input_text = NV_RGB(25, 25, 32);
    s.check_bg = NV_RGB(236, 236, 242);
    s.check_on = NV_RGB(40, 100, 230);
    s.slider_track = NV_RGB(230, 230, 238);
    s.slider_fill = NV_RGB(40, 100, 230);
    s.slider_knob = NV_RGB(255, 255, 255);
    s.separator = NV_RGB(220, 220, 228);
    s.title = NV_RGB(20, 20, 28);
    s.padding = 12.0f;
    s.item_spacing = 8.0f;
    s.item_height = 30.0f;
    s.corner_radius = 6.0f;
    s.border_thickness = 1.0f;
    s.font_size = 16.0f;
    return s;
}

uint32_t nv_ui_id(const char *str) {
    return nv_hash_str(0x811C9DC5u, str);
}

uint32_t nv_ui_id_stack_push(nv_ui *ui, uint32_t id) {
    if (ui->id_depth < NV_UI_ID_STACK_DEPTH) {
        ui->id_stack[ui->id_depth++] = id;
    }
    ui->id = nv_hash_u32(ui->id, id);
    return ui->id;
}

void nv_ui_id_stack_pop(nv_ui *ui) {
    if (ui->id_depth > 0) {
        ui->id_depth--;
    }
    int i;
    uint32_t h = 0x811C9DC5u;
    for (i = 0; i < ui->id_depth; i++) {
        h = nv_hash_u32(h, ui->id_stack[i]);
    }
    ui->id = h;
}

nv_ui *nv_ui_create(nv_canvas *canvas, const nv_input *input, const nv_ui_style *style) {
    nv_ui *ui = (nv_ui *)nv_calloc(1, sizeof(nv_ui));
    if (!ui) return NULL;
    ui->canvas = canvas;
    ui->input = input;
    ui->style = style ? *style : nv_ui_style_default_dark();
    ui->font = nv_font_default(ui->style.font_size);
    ui->owns_font = true;
    ui->dir = NV_UI_VERTICAL;
    return ui;
}

void nv_ui_destroy(nv_ui *ui) {
    if (!ui) return;
    if (ui->owns_font) nv_font_destroy(ui->font);
    nv_free(ui, sizeof(nv_ui));
}

void nv_ui_set_style(nv_ui *ui, const nv_ui_style *style) {
    ui->style = *style;
}

const nv_ui_style *nv_ui_style_get(const nv_ui *ui) {
    return &ui->style;
}

void nv_ui_set_font(nv_ui *ui, nv_font *font) {
    if (font && font != ui->font) {
        if (ui->owns_font) nv_font_destroy(ui->font);
        ui->font = font;
        ui->owns_font = true;
    }
}

nv_font *nv_ui_font(const nv_ui *ui) {
    return ui->font;
}

static float ui_item_height(const nv_ui *ui) {
    float h = ui->style.item_height;
    float th = nv_font_line_height(ui->font) + 8.0f;
    return h > th ? h : th;
}

void nv_ui_begin_frame(nv_ui *ui) {
    ui->hot_id = 0;
    ui->id = 0x811C9DC5u;
    ui->id_depth = 0;
    ui->stack_depth = 0;
    ui->cursor_x = ui->style.padding;
    ui->cursor_y = ui->style.padding;
    ui->line_max_h = 0.0f;
    ui->content_w = 0.0f;
    ui->avail_x = 0.0f;
    ui->avail_y = 0.0f;
    ui->avail_w = (float)ui->canvas->width;
    ui->avail_h = (float)ui->canvas->height;
    ui->spacing = ui->style.item_spacing;
    ui->padding = ui->style.padding;
    ui->dir = NV_UI_VERTICAL;
    ui->last_rect = nv_rect_make(0, 0, 0, 0);
}

void nv_ui_end_frame(nv_ui *ui) {
    if (!ui->input->mouse_down[NV_MOUSE_LEFT]) {
        ui->active_id = 0;
    }
}

void nv_ui_begin_window(nv_ui *ui, nv_rect bounds) {
    nv_canvas_set_clip(ui->canvas, bounds);
    ui->avail_x = bounds.x;
    ui->avail_y = bounds.y;
    ui->avail_w = bounds.w;
    ui->avail_h = bounds.h;
    ui->cursor_x = bounds.x + ui->padding;
    ui->cursor_y = bounds.y + ui->padding;
    ui->dir = NV_UI_VERTICAL;
}

void nv_ui_end_window(nv_ui *ui) {
    nv_canvas_reset_clip(ui->canvas);
}

static void push_stack(nv_ui *ui) {
    if (ui->stack_depth >= NV_UI_ID_STACK_DEPTH) return;
    nv_ui_stack_entry *e = &ui->stack[ui->stack_depth];
    e->bounds = nv_rect_make(ui->avail_x, ui->avail_y, ui->avail_w, ui->avail_h);
    e->clip = ui->canvas->clip;
    e->cursor_x = ui->cursor_x;
    e->cursor_y = ui->cursor_y;
    e->avail_x = ui->avail_x;
    e->avail_y = ui->avail_y;
    e->avail_w = ui->avail_w;
    e->avail_h = ui->avail_h;
    e->id = ui->id;
    e->dir = ui->dir;
    e->spacing = ui->spacing;
    e->padding = ui->padding;
    e->line_max_h = ui->line_max_h;
    e->outer = nv_rect_make(0, 0, 0, 0);
    e->pushed_id = false;
    ui->stack_depth++;
}

static void pop_stack(nv_ui *ui) {
    if (ui->stack_depth <= 0) return;
    ui->stack_depth--;
    nv_ui_stack_entry *e = &ui->stack[ui->stack_depth];
    ui->avail_x = e->avail_x;
    ui->avail_y = e->avail_y;
    ui->avail_w = e->avail_w;
    ui->avail_h = e->avail_h;
    ui->cursor_x = e->cursor_x;
    ui->cursor_y = e->cursor_y;
    ui->id = e->id;
    ui->dir = e->dir;
    ui->spacing = e->spacing;
    ui->padding = e->padding;
    ui->line_max_h = e->line_max_h;
    ui->canvas->clip = e->clip;
    if (e->pushed_id) {
        nv_ui_id_stack_pop(ui);
    }
}

void nv_ui_begin_panel(nv_ui *ui, const char *title, nv_rect bounds) {
    push_stack(ui);
    ui->stack[ui->stack_depth - 1].outer = bounds;
    nv_ui_style *s = &ui->style;
    nv_canvas_fill_round_rect(ui->canvas, bounds, s->corner_radius, s->panel_bg);
    nv_canvas_stroke_round_rect(ui->canvas, bounds, s->corner_radius, s->border_thickness, s->panel_border);

    float y = bounds.y + s->padding * 0.75f;
    if (title && *title) {
        nv_canvas_draw_text(ui->canvas, ui->font, bounds.x + s->padding, y, title, s->title);
        y += nv_font_line_height(ui->font) + 6.0f;
        nv_canvas_fill_rect(ui->canvas, nv_rect_make(bounds.x + s->padding, y, bounds.w - s->padding * 2.0f, 1.0f), s->separator);
        y += s->item_spacing;
        nv_ui_id_stack_push(ui, nv_ui_id(title));
        ui->stack[ui->stack_depth - 1].pushed_id = true;
    }

    nv_rect inner = nv_rect_make(bounds.x + s->padding, y,
                                 bounds.w - s->padding * 2.0f,
                                 bounds.y + bounds.h - y - s->padding);
    nv_canvas_set_clip(ui->canvas, inner);
    ui->avail_x = inner.x;
    ui->avail_y = inner.y;
    ui->avail_w = inner.w;
    ui->avail_h = inner.h;
    ui->cursor_x = inner.x;
    ui->cursor_y = inner.y;
    ui->dir = NV_UI_VERTICAL;
}

void nv_ui_end_panel(nv_ui *ui) {
    if (ui->stack_depth <= 0) return;
    nv_rect outer = ui->stack[ui->stack_depth - 1].outer;
    pop_stack(ui);
    ui->cursor_x = ui->avail_x;
    ui->cursor_y = outer.y + outer.h + ui->spacing;
}

void nv_ui_begin_column(nv_ui *ui, float width) {
    push_stack(ui);
    float w = width > 0.0f ? width : ui->avail_w;
    ui->avail_w = w;
    ui->cursor_x = ui->avail_x;
    ui->dir = NV_UI_VERTICAL;
}

void nv_ui_end_column(nv_ui *ui) {
    if (ui->stack_depth <= 0) return;
    float content_bottom = ui->cursor_y;
    float content_x = ui->avail_x;
    pop_stack(ui);
    if (content_bottom > ui->cursor_y) {
        ui->cursor_y = content_bottom;
    }
    ui->cursor_x = content_x;
}

void nv_ui_begin_row(nv_ui *ui, float height) {
    push_stack(ui);
    ui->dir = NV_UI_HORIZONTAL;
    ui->row_cursor_x = ui->cursor_x;
    ui->row_max_h = height;
    ui->line_max_h = height;
}

void nv_ui_end_row(nv_ui *ui) {
    if (ui->stack_depth <= 0) return;
    bool horizontal = ui->dir == NV_UI_HORIZONTAL;
    float row_h = ui->line_max_h;
    float row_y = ui->cursor_y;
    pop_stack(ui);
    if (horizontal) {
        ui->cursor_y = row_y + row_h + ui->spacing;
        ui->cursor_x = ui->avail_x;
    }
}

void nv_ui_set_cursor(nv_ui *ui, float x, float y) {
    ui->cursor_x = x;
    ui->cursor_y = y;
}

nv_vec2 nv_ui_cursor(const nv_ui *ui) {
    nv_vec2 v;
    v.x = ui->cursor_x;
    v.y = ui->cursor_y;
    return v;
}

void nv_ui_set_spacing(nv_ui *ui, float spacing) {
    ui->spacing = spacing;
}

void nv_ui_set_padding(nv_ui *ui, float padding) {
    ui->padding = padding;
}

float nv_ui_content_width(const nv_ui *ui) {
    return ui->avail_w;
}

static void advance(nv_ui *ui, nv_rect rect, float height) {
    ui->last_rect = rect;
    if (rect.x + rect.w > ui->content_w) {
        ui->content_w = rect.x + rect.w - ui->avail_x;
    }
    if (ui->dir == NV_UI_HORIZONTAL) {
        ui->cursor_x = rect.x + rect.w + ui->spacing;
        if (height > ui->line_max_h) ui->line_max_h = height;
    } else {
        ui->cursor_x = ui->avail_x;
        ui->cursor_y = rect.y + rect.h + ui->spacing;
    }
}

static float item_width(nv_ui *ui, float requested) {
    if (requested > 0.0f) return requested;
    return ui->avail_w;
}

static bool mouse_in(const nv_ui *ui, nv_rect r) {
    return nv_rect_contains(r, (float)ui->input->mouse_x, (float)ui->input->mouse_y);
}

static bool wants_click(nv_ui *ui, uint32_t id, nv_rect r) {
    bool hovered = mouse_in(ui, r);
    if (ui->input->mouse_pressed[NV_MOUSE_LEFT] && hovered && (ui->active_id == 0 || ui->active_id == id)) {
        ui->active_id = id;
    }
    if (ui->active_id == id && ui->input->mouse_released[NV_MOUSE_LEFT]) {
        ui->active_id = 0;
        if (hovered) {
            ui->hot_id = id;
        }
        return hovered;
    }
    if (ui->active_id == id && ui->input->mouse_down[NV_MOUSE_LEFT] && hovered) {
        ui->hot_id = id;
    }
    if (hovered && (ui->hot_id == 0 || ui->hot_id == id)) {
        ui->hot_id = id;
    }
    return false;
}

static bool item_hovered(const nv_ui *ui, uint32_t id, nv_rect r) {
    (void)id;
    return mouse_in(ui, r);
}

void nv_ui_label(nv_ui *ui, const char *text) {
    nv_ui_label_colored(ui, text, ui->style.text);
}

void nv_ui_label_colored(nv_ui *ui, const char *text, nv_color color) {
    float h = nv_font_line_height(ui->font) + 4.0f;
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    nv_canvas_draw_text(ui->canvas, ui->font, r.x, r.y + 2.0f, text, color);
    advance(ui, r, h);
}

void nv_ui_title(nv_ui *ui, const char *text) {
    float h = nv_font_line_height(ui->font) + 8.0f;
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    nv_canvas_draw_text(ui->canvas, ui->font, r.x, r.y + 4.0f, text, ui->style.title);
    advance(ui, r, h);
}

void nv_ui_separator(nv_ui *ui) {
    float h = 2.0f;
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y + 3.0f, item_width(ui, 0), h);
    nv_canvas_fill_rect(ui->canvas, r, ui->style.separator);
    ui->last_rect = r;
    if (ui->dir == NV_UI_HORIZONTAL) {
        ui->cursor_x = r.x + r.w + ui->spacing;
        if (h > ui->line_max_h) ui->line_max_h = h;
    } else {
        ui->cursor_x = ui->avail_x;
        ui->cursor_y = r.y + r.h + ui->spacing;
    }
}

void nv_ui_spacer(nv_ui *ui, float height) {
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), height);
    advance(ui, r, height);
}

bool nv_ui_button(nv_ui *ui, const char *label) {
    return nv_ui_button_colored(ui, label, ui->style.button_bg, ui->style.button_hover, ui->style.button_text);
}

bool nv_ui_button_colored(nv_ui *ui, const char *label, nv_color bg, nv_color hover, nv_color text) {
    float h = ui_item_height(ui);
    float text_w = nv_text_width(ui->font, label);
    float w = text_w + ui->padding * 2.0f;
    float max_w = ui->avail_w;
    if (ui->dir == NV_UI_HORIZONTAL && ui->cursor_x + w > ui->avail_x + ui->avail_w) {
        w = max_w;
    }
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, w, h);
    uint32_t id = nv_ui_id(label);
    id = nv_hash_u32(ui->id, id);

    bool hovered = item_hovered(ui, id, r);
    bool pressed = ui->active_id == id && ui->input->mouse_down[NV_MOUSE_LEFT] && hovered;
    bool clicked = wants_click(ui, id, r);

    nv_color fill = bg;
    if (pressed) fill = ui->style.accent_active;
    else if (hovered) fill = hover;

    nv_ui_style *s = &ui->style;
    nv_canvas_fill_round_rect(ui->canvas, r, s->corner_radius, fill);
    nv_rect tb = nv_rect_make(r.x, r.y, r.w, r.h);
    nv_canvas_draw_text_aligned(ui->canvas, ui->font, tb, label, NV_TEXT_CENTER, text);
    advance(ui, r, h);
    return clicked;
}

bool nv_ui_toggle(nv_ui *ui, const char *label, bool *value) {
    return nv_ui_checkbox(ui, label, value);
}

bool nv_ui_checkbox(nv_ui *ui, const char *label, bool *value) {
    float h = ui_item_height(ui);
    float box = h - 6.0f;
    if (box > 22.0f) box = 22.0f;
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    uint32_t id = nv_ui_id(label);
    id = nv_hash_u32(ui->id, id);

    bool clicked = wants_click(ui, id, r);
    if (clicked) *value = !*value;

    nv_ui_style *s = &ui->style;
    nv_rect br = nv_rect_make(r.x, r.y + (h - box) * 0.5f, box, box);
    nv_canvas_fill_round_rect(ui->canvas, br, 4.0f, *value ? s->check_on : s->check_bg);
    if (*value) {
        nv_canvas_draw_line(ui->canvas, br.x + 5.0f, br.y + box * 0.5f,
                            br.x + box * 0.4f, br.y + box - 6.0f, 2.0f, NV_RGB(255, 255, 255));
        nv_canvas_draw_line(ui->canvas, br.x + box * 0.4f, br.y + box - 6.0f,
                            br.x + box - 5.0f, br.y + 5.0f, 2.0f, NV_RGB(255, 255, 255));
    }
    nv_canvas_draw_text(ui->canvas, ui->font, r.x + box + 8.0f, r.y + (h - nv_font_line_height(ui->font)) * 0.5f, label, s->text);
    advance(ui, r, h);
    return clicked;
}

bool nv_ui_radio(nv_ui *ui, const char *label, int *value, int option) {
    float h = ui_item_height(ui);
    float box = h - 6.0f;
    if (box > 20.0f) box = 20.0f;
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    char idbuf[128];
    snprintf(idbuf, sizeof(idbuf), "radio:%s:%d", label, option);
    uint32_t id = nv_ui_id(idbuf);
    id = nv_hash_u32(ui->id, id);

    bool clicked = wants_click(ui, id, r);
    if (clicked) *value = option;

    nv_ui_style *s = &ui->style;
    nv_rect br = nv_rect_make(r.x, r.y + (h - box) * 0.5f, box, box);
    nv_canvas_fill_round_rect(ui->canvas, br, box * 0.5f, s->check_bg);
    nv_canvas_stroke_round_rect(ui->canvas, br, box * 0.5f, 1.5f, *value == option ? s->accent : s->input_border);
    if (*value == option) {
        nv_canvas_fill_circle(ui->canvas, br.x + box * 0.5f, br.y + box * 0.5f, box * 0.25f, s->accent);
    }
    nv_canvas_draw_text(ui->canvas, ui->font, r.x + box + 8.0f, r.y + (h - nv_font_line_height(ui->font)) * 0.5f, label, s->text);
    advance(ui, r, h);
    return clicked;
}

static bool slider_behavior(nv_ui *ui, uint32_t id, nv_rect r, float *out_t) {
    bool hovered = item_hovered(ui, id, r);
    if (ui->input->mouse_pressed[NV_MOUSE_LEFT] && hovered) {
        ui->active_id = id;
    }
    if (ui->active_id == id && ui->input->mouse_down[NV_MOUSE_LEFT]) {
        float t = ((float)ui->input->mouse_x - r.x) / (r.w > 1.0f ? r.w : 1.0f);
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        *out_t = t;
        return true;
    }
    if (ui->active_id == id && !ui->input->mouse_down[NV_MOUSE_LEFT]) {
        ui->active_id = 0;
    }
    return false;
}

bool nv_ui_slider_float(nv_ui *ui, const char *label, float *value, float min_value, float max_value, const char *format) {
    float h = ui_item_height(ui);
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    uint32_t id = nv_ui_id(label);
    id = nv_hash_u32(ui->id, id);

    float t = 0.0f;
    if (max_value > min_value) t = (*value - min_value) / (max_value - min_value);
    bool changed = slider_behavior(ui, id, r, &t);
    if (changed) {
        *value = min_value + t * (max_value - min_value);
    }

    nv_ui_style *s = &ui->style;
    float track_h = 8.0f;
    nv_rect track = nv_rect_make(r.x, r.y + (h - track_h) * 0.5f, r.w, track_h);
    nv_canvas_fill_round_rect(ui->canvas, track, track_h * 0.5f, s->slider_track);
    nv_rect fill = nv_rect_make(track.x, track.y, track.w * t, track_h);
    if (fill.w > track_h) {
        nv_canvas_fill_round_rect(ui->canvas, fill, track_h * 0.5f, s->slider_fill);
    }
    float knob_r = 7.0f;
    float kx = track.x + track.w * t;
    nv_canvas_fill_circle(ui->canvas, kx, track.y + track_h * 0.5f, knob_r, s->slider_knob);
    nv_canvas_fill_circle(ui->canvas, kx, track.y + track_h * 0.5f, knob_r - 2.5f,
                          ui->active_id == id ? s->accent_active : s->accent);

    char valbuf[64];
    snprintf(valbuf, sizeof(valbuf), format ? format : "%.2f", *value);
    float lw = nv_text_width(ui->font, label);
    nv_canvas_draw_text(ui->canvas, ui->font, r.x, r.y + (h - nv_font_line_height(ui->font)) * 0.5f, label, s->text);
    nv_canvas_draw_text(ui->canvas, ui->font, r.x + r.w - nv_text_width(ui->font, valbuf),
                        r.y + (h - nv_font_line_height(ui->font)) * 0.5f, valbuf, s->text_dim);
    (void)lw;
    advance(ui, r, h);
    return changed;
}

bool nv_ui_slider_int(nv_ui *ui, const char *label, int *value, int min_value, int max_value) {
    float f = (float)*value;
    char fmt[16];
    snprintf(fmt, sizeof(fmt), "%%.0f");
    bool changed = nv_ui_slider_float(ui, label, &f, (float)min_value, (float)max_value, fmt);
    if (changed) {
        int v = (int)lroundf(f);
        if (v < min_value) v = min_value;
        if (v > max_value) v = max_value;
        if (v != *value) {
            *value = v;
            return true;
        }
        return false;
    }
    return false;
}

bool nv_ui_drag_float(nv_ui *ui, const char *label, float *value, float speed, float min_value, float max_value, const char *format) {
    float h = ui_item_height(ui);
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    uint32_t id = nv_ui_id(label);
    id = nv_hash_u32(ui->id, id);

    bool hovered = item_hovered(ui, id, r);
    bool changed = false;
    if (ui->input->mouse_pressed[NV_MOUSE_LEFT] && hovered) {
        ui->active_id = id;
        ui->drag_start_value = *value;
    }
    if (ui->active_id == id && ui->input->mouse_down[NV_MOUSE_LEFT]) {
        if (ui->input->mouse_dx != 0) {
            *value += (float)ui->input->mouse_dx * speed;
            if (*value < min_value) *value = min_value;
            if (*value > max_value) *value = max_value;
            changed = true;
        }
    }
    if (ui->active_id == id && !ui->input->mouse_down[NV_MOUSE_LEFT]) {
        ui->active_id = 0;
    }

    nv_ui_style *s = &ui->style;
    nv_canvas_fill_round_rect(ui->canvas, r, s->corner_radius,
                              ui->active_id == id ? s->button_active : hovered ? s->button_hover : s->input_bg);
    nv_canvas_stroke_round_rect(ui->canvas, r, s->corner_radius, s->border_thickness,
                                ui->active_id == id ? s->input_focus : s->input_border);
    char buf[80];
    snprintf(buf, sizeof(buf), "%s", label);
    float lw = nv_text_width(ui->font, buf);
    nv_canvas_draw_text(ui->canvas, ui->font, r.x + 8.0f, r.y + (h - nv_font_line_height(ui->font)) * 0.5f, buf, s->text);
    char vbuf[64];
    snprintf(vbuf, sizeof(vbuf), format ? format : "%.3f", *value);
    nv_canvas_draw_text(ui->canvas, ui->font, r.x + r.w - 8.0f - nv_text_width(ui->font, vbuf),
                        r.y + (h - nv_font_line_height(ui->font)) * 0.5f, vbuf, s->accent);
    (void)lw;
    advance(ui, r, h);
    return changed;
}

bool nv_ui_input_text(nv_ui *ui, const char *label, char *buffer, int capacity) {
    float h = ui_item_height(ui);
    float label_h = nv_font_line_height(ui->font) + 4.0f;
    nv_rect lr = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), label_h);
    if (label && *label) {
        nv_canvas_draw_text(ui->canvas, ui->font, lr.x, lr.y, label, ui->style.text_dim);
        ui->cursor_y += label_h + 2.0f;
    }
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    uint32_t id = nv_ui_id(label ? label : buffer);
    id = nv_hash_u32(ui->id, id);

    bool hovered = item_hovered(ui, id, r);
    bool submitted = false;
    if (ui->input->mouse_pressed[NV_MOUSE_LEFT]) {
        if (hovered) {
            ui->focus_id = id;
            ui->active_id = id;
        } else if (ui->focus_id == id) {
            ui->focus_id = 0;
        }
    }
    bool focused = ui->focus_id == id;
    if (focused) {
        int len = (int)strlen(buffer);
        const nv_input *in = ui->input;
        if (in->text_length > 0 && capacity > 1) {
            int space = capacity - 1 - len;
            int add = in->text_length < space ? in->text_length : space;
            if (add > 0) {
                memcpy(buffer + len, in->text, (size_t)add);
                buffer[len + add] = '\0';
            }
        }
        if (in->key_pressed[NV_KEY_BACKSPACE] && len > 0) {
            buffer[--len] = '\0';
        }
        if (in->key_pressed[NV_KEY_DELETE] && len > 0) {
            buffer[len - 1] = '\0';
        }
        if (in->key_pressed[NV_KEY_ENTER]) {
            submitted = true;
            ui->focus_id = 0;
        }
    }

    nv_ui_style *s = &ui->style;
    nv_canvas_fill_round_rect(ui->canvas, r, s->corner_radius, s->input_bg);
    nv_canvas_stroke_round_rect(ui->canvas, r, s->corner_radius, focused ? 1.5f : s->border_thickness,
                                focused ? s->input_focus : s->input_border);

    nv_rect text_box = nv_rect_make(r.x + 8.0f, r.y, r.w - 16.0f, r.h);
    const char *shown = buffer;
    float tw = nv_text_width(ui->font, buffer);
    while (tw > text_box.w && *shown) {
        shown++;
        tw = nv_text_width(ui->font, shown);
    }
    float ty = r.y + (h - nv_font_line_height(ui->font)) * 0.5f;
    nv_rect saved_clip = ui->canvas->clip;
    nv_canvas_set_clip(ui->canvas, nv_rect_intersect(text_box, saved_clip));
    nv_canvas_draw_text(ui->canvas, ui->font, text_box.x, ty, shown, s->input_text);
    if (focused) {
        float caret_x = text_box.x + nv_text_width(ui->font, buffer);
        float blink = fmodf((float)nv_time_seconds() * 2.0f, 2.0f);
        if (blink < 1.0f) {
            nv_canvas_fill_rect(ui->canvas, nv_rect_make(caret_x, ty, 1.5f, nv_font_line_height(ui->font)), s->accent);
        }
    }
    nv_canvas_set_clip(ui->canvas, saved_clip);
    ui->last_rect = r;
    ui->cursor_y = r.y + r.h + ui->spacing;
    ui->cursor_x = ui->avail_x;
    return submitted;
}

bool nv_ui_input_multiline(nv_ui *ui, const char *label, char *buffer, int capacity, float height) {
    float label_h = nv_font_line_height(ui->font) + 4.0f;
    if (label && *label) {
        nv_rect lr = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), label_h);
        nv_canvas_draw_text(ui->canvas, ui->font, lr.x, lr.y, label, ui->style.text_dim);
        ui->cursor_y += label_h + 2.0f;
    }
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), height);
    char idbuf[128];
    snprintf(idbuf, sizeof(idbuf), "ml:%s", label ? label : "input");
    uint32_t id = nv_ui_id(idbuf);
    id = nv_hash_u32(ui->id, id);

    bool hovered = item_hovered(ui, id, r);
    bool submitted = false;
    if (ui->input->mouse_pressed[NV_MOUSE_LEFT]) {
        if (hovered) ui->focus_id = id;
        else if (ui->focus_id == id) ui->focus_id = 0;
    }
    bool focused = ui->focus_id == id;
    if (focused) {
        int len = (int)strlen(buffer);
        const nv_input *in = ui->input;
        if (in->text_length > 0 && capacity > 1) {
            int space = capacity - 1 - len;
            int add = in->text_length < space ? in->text_length : space;
            if (add > 0) {
                memcpy(buffer + len, in->text, (size_t)add);
                buffer[len + add] = '\0';
            }
        }
        if (in->key_pressed[NV_KEY_BACKSPACE] && len > 0) {
            buffer[--len] = '\0';
        }
        if (in->key_pressed[NV_KEY_ENTER] && in->key_down[NV_KEY_CTRL] && capacity > len + 2) {
            buffer[len] = '\n';
            buffer[len + 1] = '\0';
        }
    }

    nv_ui_style *s = &ui->style;
    nv_canvas_fill_round_rect(ui->canvas, r, s->corner_radius, s->input_bg);
    nv_canvas_stroke_round_rect(ui->canvas, r, s->corner_radius, focused ? 1.5f : s->border_thickness,
                                focused ? s->input_focus : s->input_border);
    nv_rect inner = nv_rect_make(r.x + 8.0f, r.y + 6.0f, r.w - 16.0f, r.h - 12.0f);
    nv_rect saved_clip = ui->canvas->clip;
    nv_canvas_set_clip(ui->canvas, nv_rect_intersect(inner, saved_clip));
    int out_h = 0;
    nv_canvas_draw_text_wrapped(ui->canvas, ui->font, inner, buffer, s->input_text, &out_h);
    nv_canvas_set_clip(ui->canvas, saved_clip);
    ui->last_rect = r;
    ui->cursor_y = r.y + r.h + ui->spacing;
    ui->cursor_x = ui->avail_x;
    return submitted;
}

bool nv_ui_progress(nv_ui *ui, const char *label, float fraction) {
    float h = ui_item_height(ui) - 6.0f;
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    nv_ui_style *s = &ui->style;
    nv_canvas_fill_round_rect(ui->canvas, r, h * 0.5f, s->slider_track);
    nv_rect fill = nv_rect_make(r.x, r.y, r.w * fraction, h);
    if (fill.w > h) {
        nv_canvas_fill_round_rect(ui->canvas, fill, h * 0.5f, s->accent);
    }
    if (label && *label) {
        char buf[96];
        snprintf(buf, sizeof(buf), "%s (%.0f%%)", label, fraction * 100.0f);
        nv_rect tb = nv_rect_make(r.x, r.y, r.w, r.h);
        nv_canvas_draw_text_aligned(ui->canvas, ui->font, tb, buf, NV_TEXT_CENTER, s->text);
    }
    advance(ui, r, h);
    return false;
}

bool nv_ui_selectable(nv_ui *ui, const char *label, bool selected) {
    float h = ui_item_height(ui);
    nv_rect r = nv_rect_make(ui->cursor_x, ui->cursor_y, item_width(ui, 0), h);
    uint32_t id = nv_ui_id(label);
    id = nv_hash_u32(ui->id, id);
    bool hovered = item_hovered(ui, id, r);
    bool clicked = wants_click(ui, id, r);
    nv_ui_style *s = &ui->style;
    if (selected) {
        nv_canvas_fill_round_rect(ui->canvas, r, s->corner_radius, s->accent);
    } else if (hovered) {
        nv_canvas_fill_round_rect(ui->canvas, r, s->corner_radius, s->button_hover);
    }
    nv_canvas_draw_text(ui->canvas, ui->font, r.x + 10.0f, r.y + (h - nv_font_line_height(ui->font)) * 0.5f, label,
                        selected ? NV_RGB(255, 255, 255) : s->text);
    advance(ui, r, h);
    return clicked;
}

int nv_ui_list(nv_ui *ui, const char *const *items, int count, int selected) {
    int result = selected;
    int i;
    for (i = 0; i < count; i++) {
        if (nv_ui_selectable(ui, items[i], i == selected)) {
            result = i;
        }
    }
    return result;
}

float nv_ui_scrollbar(nv_ui *ui, float content_size, float view_size, float offset) {
    if (content_size <= view_size) return 0.0f;
    nv_ui_style *s = &ui->style;
    float h = ui->avail_h;
    float track_x = ui->avail_x + ui->avail_w - 8.0f;
    nv_rect track = nv_rect_make(track_x, ui->avail_y, 8.0f, h);
    nv_canvas_fill_round_rect(ui->canvas, track, 4.0f, s->slider_track);
    float thumb_h = view_size / content_size * h;
    if (thumb_h < 24.0f) thumb_h = 24.0f;
    float max_off = content_size - view_size;
    float t = max_off > 0.0f ? offset / max_off : 0.0f;
    float thumb_y = ui->avail_y + t * (h - thumb_h);
    nv_rect thumb = nv_rect_make(track_x, thumb_y, 8.0f, thumb_h);
    uint32_t id = nv_ui_id("#scrollbar");
    bool hovered = item_hovered(ui, id, track);
    if (ui->input->mouse_pressed[NV_MOUSE_LEFT] && hovered) {
        ui->active_id = id;
    }
    if (ui->active_id == id && ui->input->mouse_down[NV_MOUSE_LEFT]) {
        float rel = ((float)ui->input->mouse_y - thumb_h * 0.5f - ui->avail_y) / (h - thumb_h);
        if (rel < 0.0f) rel = 0.0f;
        if (rel > 1.0f) rel = 1.0f;
        offset = rel * max_off;
    }
    if (ui->active_id == id && !ui->input->mouse_down[NV_MOUSE_LEFT]) {
        ui->active_id = 0;
    }
    t = max_off > 0.0f ? offset / max_off : 0.0f;
    thumb_y = ui->avail_y + t * (h - thumb_h);
    thumb = nv_rect_make(track_x, thumb_y, 8.0f, thumb_h);
    nv_canvas_fill_round_rect(ui->canvas, thumb, 4.0f, hovered || ui->active_id == id ? s->accent : s->text_dim);
    return offset;
}

bool nv_ui_item_hovered(const nv_ui *ui, uint32_t id, nv_rect rect) {
    return item_hovered(ui, id, rect);
}

bool nv_ui_item_active(const nv_ui *ui, uint32_t id) {
    return ui->active_id == id;
}

bool nv_ui_item_clicked(const nv_ui *ui, uint32_t id, nv_rect rect) {
    (void)ui;
    (void)id;
    (void)rect;
    return false;
}

nv_rect nv_ui_last_item_rect(const nv_ui *ui) {
    return ui->last_rect;
}
