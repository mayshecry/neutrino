#ifndef NV_UI_H
#define NV_UI_H

#include "nv_core.h"
#include "nv_event.h"
#include "nv_render.h"

typedef struct nv_ui nv_ui;

typedef struct nv_ui_style {
    nv_color window_bg;
    nv_color panel_bg;
    nv_color panel_border;
    nv_color text;
    nv_color text_dim;
    nv_color accent;
    nv_color accent_hover;
    nv_color accent_active;
    nv_color button_bg;
    nv_color button_hover;
    nv_color button_active;
    nv_color button_text;
    nv_color input_bg;
    nv_color input_border;
    nv_color input_focus;
    nv_color input_text;
    nv_color check_bg;
    nv_color check_on;
    nv_color slider_track;
    nv_color slider_fill;
    nv_color slider_knob;
    nv_color separator;
    nv_color title;
    float padding;
    float item_spacing;
    float item_height;
    float corner_radius;
    float border_thickness;
    float font_size;
} nv_ui_style;

typedef enum nv_ui_dir {
    NV_UI_NONE = 0,
    NV_UI_VERTICAL = 1,
    NV_UI_HORIZONTAL = 2
} nv_ui_dir;

nv_ui_style nv_ui_style_default_dark(void);
nv_ui_style nv_ui_style_default_light(void);

nv_ui *nv_ui_create(nv_canvas *canvas, const nv_input *input, const nv_ui_style *style);
void nv_ui_destroy(nv_ui *ui);
void nv_ui_set_style(nv_ui *ui, const nv_ui_style *style);
const nv_ui_style *nv_ui_style_get(const nv_ui *ui);
void nv_ui_set_font(nv_ui *ui, nv_font *font);
nv_font *nv_ui_font(const nv_ui *ui);

void nv_ui_begin_frame(nv_ui *ui);
void nv_ui_end_frame(nv_ui *ui);

void nv_ui_begin_window(nv_ui *ui, nv_rect bounds);
void nv_ui_end_window(nv_ui *ui);
void nv_ui_begin_panel(nv_ui *ui, const char *title, nv_rect bounds);
void nv_ui_end_panel(nv_ui *ui);
void nv_ui_begin_column(nv_ui *ui, float width);
void nv_ui_end_column(nv_ui *ui);
void nv_ui_begin_row(nv_ui *ui, float height);
void nv_ui_end_row(nv_ui *ui);

void nv_ui_set_cursor(nv_ui *ui, float x, float y);
nv_vec2 nv_ui_cursor(const nv_ui *ui);
void nv_ui_set_spacing(nv_ui *ui, float spacing);
void nv_ui_set_padding(nv_ui *ui, float padding);
float nv_ui_content_width(const nv_ui *ui);

void nv_ui_label(nv_ui *ui, const char *text);
void nv_ui_label_colored(nv_ui *ui, const char *text, nv_color color);
void nv_ui_title(nv_ui *ui, const char *text);
void nv_ui_separator(nv_ui *ui);
void nv_ui_spacer(nv_ui *ui, float height);
bool nv_ui_button(nv_ui *ui, const char *label);
bool nv_ui_button_colored(nv_ui *ui, const char *label, nv_color bg, nv_color hover, nv_color text);
bool nv_ui_toggle(nv_ui *ui, const char *label, bool *value);
bool nv_ui_checkbox(nv_ui *ui, const char *label, bool *value);
bool nv_ui_radio(nv_ui *ui, const char *label, int *value, int option);
bool nv_ui_slider_float(nv_ui *ui, const char *label, float *value, float min_value, float max_value, const char *format);
bool nv_ui_slider_int(nv_ui *ui, const char *label, int *value, int min_value, int max_value);
bool nv_ui_drag_float(nv_ui *ui, const char *label, float *value, float speed, float min_value, float max_value, const char *format);
bool nv_ui_input_text(nv_ui *ui, const char *label, char *buffer, int capacity);
bool nv_ui_input_multiline(nv_ui *ui, const char *label, char *buffer, int capacity, float height);
bool nv_ui_progress(nv_ui *ui, const char *label, float fraction);
bool nv_ui_selectable(nv_ui *ui, const char *label, bool selected);
int nv_ui_list(nv_ui *ui, const char *const *items, int count, int selected);
float nv_ui_scrollbar(nv_ui *ui, float content_size, float view_size, float offset);

uint32_t nv_ui_id(const char *str);
uint32_t nv_ui_id_stack_push(nv_ui *ui, uint32_t id);
void nv_ui_id_stack_pop(nv_ui *ui);
bool nv_ui_item_hovered(const nv_ui *ui, uint32_t id, nv_rect rect);
bool nv_ui_item_active(const nv_ui *ui, uint32_t id);
bool nv_ui_item_clicked(const nv_ui *ui, uint32_t id, nv_rect rect);
nv_rect nv_ui_last_item_rect(const nv_ui *ui);

#endif
