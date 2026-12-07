#ifndef NV_HTML_H
#define NV_HTML_H

#include "nv_core.h"
#include "nv_render.h"
#include "nv_event.h"

#include <stdio.h>

typedef struct nv_html nv_html;
typedef struct nv_html_node nv_html_node;

nv_html *nv_html_parse(const char *html, const char *css);
nv_html *nv_html_load(const char *html_path, const char *css_path);
void nv_html_destroy(nv_html *doc);

void nv_html_set_font(nv_html *doc, const char *ttf_path);
nv_font *nv_html_font(nv_html *doc, float pixel_size);

void nv_html_set_input(nv_html *doc, const nv_input *input);
void nv_html_layout(nv_html *doc, float width, float height);
void nv_html_paint(nv_html *doc, nv_canvas *canvas);
const char *nv_html_update(nv_html *doc);
const char *nv_html_frame(nv_html *doc, nv_canvas *canvas, const nv_input *input);

nv_html_node *nv_html_root(const nv_html *doc);
nv_html_node *nv_html_find(const nv_html *doc, const char *id);
const char *nv_html_tag(const nv_html_node *node);
const char *nv_html_get_attr(const nv_html_node *node, const char *name);
const char *nv_html_get_text(const nv_html_node *node);
void nv_html_set_text(nv_html *doc, const char *id, const char *text);
void nv_html_set_class(nv_html *doc, const char *id, const char *classes);

nv_rect nv_html_rect(const nv_html_node *node);
nv_color nv_html_color(const nv_html_node *node);
float nv_html_font_size(const nv_html_node *node);
bool nv_html_visible(const nv_html_node *node);

void nv_html_write_c(const nv_html *doc, FILE *out);
const char *nv_html_error(const nv_html *doc);

#endif
