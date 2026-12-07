#ifndef NV_HTML_INTERNAL_H
#define NV_HTML_INTERNAL_H

#include "neutrino/nv_html.h"
#include "neutrino/nv_config.h"

#include <stdbool.h>

typedef struct nv_html_attr {
    char *name;
    char *value;
    struct nv_html_attr *next;
} nv_html_attr;

typedef struct nv_html_style {
    int display;
    int flex_dir;
    int justify;
    int align;
    int text_align;
    int overflow;
    float width;
    float height;
    float width_pct;
    float height_pct;
    float min_w;
    float min_h;
    float max_w;
    float max_h;
    float margin[4];
    float padding[4];
    float border_w[4];
    float radius;
    float gap;
    float grow;
    float font_size;
    float line_height;
    nv_color color;
    nv_color bg;
    nv_color border_c;
    float opacity;
    bool bold;
    bool display_set;
    bool width_set;
    bool height_set;
} nv_html_style;

struct nv_html_node {
    int type;
    char *tag;
    char *text;
    nv_html_attr *attrs;
    struct nv_html_node *parent;
    struct nv_html_node *first_child;
    struct nv_html_node *last_child;
    struct nv_html_node *next;
    nv_html_style style;
    nv_rect rect;
    nv_rect content;
    bool hovered;
    bool pressed;
    float intrinsic_w;
    float intrinsic_h;
    int line_count;
};

typedef struct nv_css_decl {
    char *prop;
    char *value;
    struct nv_css_decl *next;
} nv_css_decl;

typedef struct nv_css_compound {
    char *tag;
    char *id;
    char **classes;
    int class_count;
    bool hover;
} nv_css_compound;

typedef struct nv_css_selector {
    nv_css_compound parts[4];
    int count;
    int specificity;
} nv_css_selector;

typedef struct nv_css_rule {
    nv_css_selector *sels;
    int sel_count;
    nv_css_decl *decls;
    int order;
    struct nv_css_rule *next;
} nv_css_rule;

struct nv_html {
    nv_html_node *root;
    nv_css_rule *rules;
    const nv_input *input;
    nv_font *default_font;
    char *font_path;
    nv_font *font_cache[64];
    char *action;
    char *pending_action;
    nv_html_node *pressed_node;
    nv_html_node *hover_node;
    char *error;
    float width;
    float height;
    int order_counter;
    bool dirty_layout;
};

#define NV_HTML_ELEMENT 1
#define NV_HTML_TEXT 2

#define NV_HTML_DISPLAY_BLOCK 0
#define NV_HTML_DISPLAY_FLEX 1
#define NV_HTML_DISPLAY_NONE 2
#define NV_HTML_DISPLAY_INLINE_BLOCK 3
#define NV_HTML_DISPLAY_INLINE 4

#define NV_HTML_DIR_ROW 0
#define NV_HTML_DIR_COLUMN 1

#define NV_HTML_JUSTIFY_START 0
#define NV_HTML_JUSTIFY_CENTER 1
#define NV_HTML_JUSTIFY_END 2
#define NV_HTML_JUSTIFY_SPACE_BETWEEN 3
#define NV_HTML_JUSTIFY_SPACE_AROUND 4

#define NV_HTML_ALIGN_START 0
#define NV_HTML_ALIGN_CENTER 1
#define NV_HTML_ALIGN_END 2
#define NV_HTML_ALIGN_STRETCH 3

#define NV_HTML_ALIGN_TEXT_LEFT 0
#define NV_HTML_ALIGN_TEXT_CENTER 1
#define NV_HTML_ALIGN_TEXT_RIGHT 2

#define NV_HTML_OVERFLOW_VISIBLE 0
#define NV_HTML_OVERFLOW_HIDDEN 1

void nv_html_style_init(nv_html_style *s);
void nv_html_apply_default_style(nv_html_node *node);
void nv_html_compute_styles(nv_html *doc);
void nv_html_layout_tree(nv_html *doc, float width, float height);
void nv_html_paint_tree(nv_html *doc, nv_canvas *canvas);
void nv_html_hit_test(nv_html *doc, const nv_input *input);

char *nv_html_strdup(const char *s);
char *nv_html_strndup(const char *s, size_t n);
bool nv_html_streq(const char *a, const char *b);
bool nv_html_streq_ci(const char *a, const char *b);
const char *nv_html_next_word(const char *s, const char **word, size_t *len);

#endif
