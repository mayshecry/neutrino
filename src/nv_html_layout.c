#include "nv_html_internal.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct text_run {
    const char *text;
    size_t len;
    nv_color color;
    float font_size;
    bool bold;
} text_run;

void layout_block_children(nv_html *doc, nv_html_node *node, float x, float y, float avail_w);
void layout_flex_child(nv_html *doc, nv_html_node *ch, float x, float y, float main_w, float container_w);

static nv_font *font_for(nv_html *doc, float size, bool bold) {
    nv_font *f = nv_html_font(doc, size);
    (void)bold;
    return f;
}

static float style_line_px(const nv_html_style *st) {
    return st->font_size * st->line_height;
}

static void collect_inline(nv_html_node *node, text_run *runs, int *count, int max) {
    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->type == NV_HTML_TEXT) {
            if (c->text && *c->text && *count < max) {
                runs[*count].text = c->text;
                runs[*count].len = strlen(c->text);
                runs[*count].color = node->style.color;
                runs[*count].font_size = node->style.font_size;
                runs[*count].bold = node->style.bold;
                (*count)++;
            }
        } else if (c->type == NV_HTML_ELEMENT) {
            if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
            if (c->style.display == NV_HTML_DISPLAY_INLINE ||
                c->style.display == NV_HTML_DISPLAY_INLINE_BLOCK) {
                bool is_inline = c->style.display == NV_HTML_DISPLAY_INLINE;
                bool has_block_child = false;
                for (nv_html_node *g = c->first_child; g; g = g->next) {
                    if (g->type == NV_HTML_ELEMENT &&
                        g->style.display != NV_HTML_DISPLAY_INLINE &&
                        g->style.display != NV_HTML_DISPLAY_INLINE_BLOCK &&
                        g->style.display != NV_HTML_DISPLAY_NONE) {
                        has_block_child = true;
                        break;
                    }
                }
                if (is_inline && !has_block_child) {
                    collect_inline(c, runs, count, max);
                }
            }
        }
    }
}

static bool only_inline_children(nv_html_node *node) {
    if (node->type == NV_HTML_ELEMENT && node->style.display == NV_HTML_DISPLAY_FLEX) {
        return false;
    }
    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->type == NV_HTML_TEXT) continue;
        if (c->type == NV_HTML_ELEMENT) {
            if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
            if (c->style.display == NV_HTML_DISPLAY_INLINE ||
                c->style.display == NV_HTML_DISPLAY_INLINE_BLOCK) {
                continue;
            }
            return false;
        }
    }
    return true;
}

static bool is_inline_like(nv_html_node *c) {
    if (c->type == NV_HTML_TEXT) return true;
    if (c->type != NV_HTML_ELEMENT) return false;
    if (c->style.display == NV_HTML_DISPLAY_NONE) return false;
    return c->style.display == NV_HTML_DISPLAY_INLINE ||
           c->style.display == NV_HTML_DISPLAY_INLINE_BLOCK;
}

static float measure_text_width(nv_html *doc, const text_run *runs, int count) {
    float w = 0;
    for (int i = 0; i < count; i++) {
        nv_font *f = font_for(doc, runs[i].font_size, runs[i].bold);
        char buf[512];
        size_t n = runs[i].len < sizeof(buf) - 1 ? runs[i].len : sizeof(buf) - 1;
        memcpy(buf, runs[i].text, n);
        buf[n] = '\0';
        w += nv_text_width(f, buf);
    }
    return w;
}

static void layout_text_block(nv_html *doc, nv_html_node *node, float x, float y, float avail_w) {
    text_run runs[64];
    int count = 0;
    collect_inline(node, runs, &count, 64);

    float line_h = style_line_px(&node->style);
    if (count == 0) {
        node->content = nv_rect_make(x, y, avail_w, 0);
        node->rect = nv_rect_make(
            x - node->style.padding[3] - node->style.border_w[3],
            y - node->style.padding[0] - node->style.border_w[0],
            avail_w + node->style.padding[1] + node->style.padding[3] +
                node->style.border_w[1] + node->style.border_w[3],
            node->style.padding[0] + node->style.padding[2] +
                node->style.border_w[0] + node->style.border_w[2]);
        return;
    }

    float cx = 0;
    float cy = 0;
    int lines = 1;
    float max_line_w = 0;
    float line_start = 0;

    for (int i = 0; i < count; i++) {
        nv_font *f = font_for(doc, runs[i].font_size, runs[i].bold);
        const char *p = runs[i].text;
        const char *end = p + runs[i].len;
        while (p < end) {
            const char *word;
            size_t wlen;
            const char *before = p;
            p = nv_html_next_word(p, &word, &wlen);
            if (wlen == 0) {
                if (p == before) break;
                continue;
            }
            char wbuf[256];
            size_t n = wlen < sizeof(wbuf) - 1 ? wlen : sizeof(wbuf) - 1;
            memcpy(wbuf, word, n);
            wbuf[n] = '\0';
            float ww = nv_text_width(f, wbuf);
            float space_w = (p < end && *p == ' ') ? nv_text_width(f, " ") : 0;

            if (cx > 0 && cx + ww > avail_w) {
                float line_w = cx - line_start;
                if (line_w > max_line_w) max_line_w = line_w;
                lines++;
                cx = 0;
                line_start = 0;
                while (p < end && *p == ' ') p++;
                space_w = 0;
            }
            cx += ww + space_w;
        }
        if (cx > max_line_w) max_line_w = cx;
    }

    if (max_line_w > avail_w) max_line_w = avail_w;
    float total_h = (float)lines * line_h;
    node->line_count = lines;
    node->content = nv_rect_make(x, y, avail_w, total_h);
    node->rect = nv_rect_make(
        x - node->style.padding[3] - node->style.border_w[3],
        y - node->style.padding[0] - node->style.border_w[0],
        avail_w + node->style.padding[1] + node->style.padding[3] +
            node->style.border_w[1] + node->style.border_w[3],
        total_h + node->style.padding[0] + node->style.padding[2] +
            node->style.border_w[0] + node->style.border_w[2]);
    (void)cy;
}

static void resolve_pct(nv_html_node *node, float parent_w, float parent_h) {
    nv_html_style *st = &node->style;
    if (st->width_pct >= 0) {
        st->width = parent_w * st->width_pct / 100.0f;
        st->width_set = true;
    }
    if (st->height_pct >= 0) {
        st->height = parent_h * st->height_pct / 100.0f;
        st->height_set = true;
    }
}

static float measure_intrinsic_w(nv_html *doc, nv_html_node *node) {
    float pad = node->style.padding[1] + node->style.padding[3] +
                node->style.border_w[1] + node->style.border_w[3];
    if (only_inline_children(node)) {
        text_run runs[64];
        int count = 0;
        collect_inline(node, runs, &count, 64);
        float w = measure_text_width(doc, runs, count);
        if (w <= 0) {
            for (nv_html_node *c = node->first_child; c; c = c->next) {
                if (c->type == NV_HTML_TEXT && c->text) {
                    nv_font *f = font_for(doc, node->style.font_size, node->style.bold);
                    w += nv_text_width(f, c->text);
                }
            }
        }
        return w + pad;
    }
    if (node->style.display == NV_HTML_DISPLAY_FLEX && node->style.flex_dir == NV_HTML_DIR_ROW) {
        float w = 0;
        int n = 0;
        for (nv_html_node *c = node->first_child; c; c = c->next) {
            if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
            float cw;
            if (c->type == NV_HTML_TEXT) {
                nv_font *f = font_for(doc, node->style.font_size, node->style.bold);
                cw = c->text ? nv_text_width(f, c->text) : 0;
            } else if (c->style.display == NV_HTML_DISPLAY_INLINE) {
                text_run runs[64];
                int count = 0;
                collect_inline(c, runs, &count, 64);
                cw = measure_text_width(doc, runs, count);
                if (cw <= 0 && c->text) {
                    nv_font *f = font_for(doc, c->style.font_size, c->style.bold);
                    cw = nv_text_width(f, c->text);
                }
                cw += c->style.padding[1] + c->style.padding[3] +
                      c->style.border_w[1] + c->style.border_w[3];
            } else {
                cw = measure_intrinsic_w(doc, c);
            }
            w += cw + c->style.margin[3] + c->style.margin[1];
            n++;
        }
        if (n > 1) w += node->style.gap * (float)(n - 1);
        return w + pad;
    }
    float max_child = 0;
    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
        float cw = measure_intrinsic_w(doc, c) + c->style.margin[3] + c->style.margin[1];
        if (cw > max_child) max_child = cw;
    }
    if (max_child <= 0) {
        text_run runs[64];
        int count = 0;
        collect_inline(node, runs, &count, 64);
        max_child = measure_text_width(doc, runs, count);
    }
    return max_child + pad;
}

static float resolve_main_size(nv_html *doc, nv_html_node *child, bool row, float container_main,
                               float container_cross) {
    (void)container_cross;
    nv_html_style *st = &child->style;
    if (row) {
        if (st->width_set && st->width_pct < 0) return st->width;
        if (st->width_set && st->width_pct >= 0) return st->width;
        if (st->display == NV_HTML_DISPLAY_INLINE_BLOCK || st->display == NV_HTML_DISPLAY_INLINE) {
            return measure_intrinsic_w(doc, child);
        }
        if (st->grow > 0) return 0;
        float iw = measure_intrinsic_w(doc, child);
        if (iw > 0) return iw < container_main ? iw : container_main;
        return container_main;
    }
    if (st->height_set) return st->height;
    return 0;
}

static void layout_flex(nv_html *doc, nv_html_node *node, float x, float y, float avail_w) {
    bool row = node->style.flex_dir == NV_HTML_DIR_ROW;
    float pad_l = node->style.padding[3] + node->style.border_w[3];
    float pad_t = node->style.padding[0] + node->style.border_w[0];
    float pad_r = node->style.padding[1] + node->style.border_w[1];
    float pad_b = node->style.padding[2] + node->style.border_w[2];

    float border_w = node->style.width_set ? node->style.width : avail_w;
    if (border_w > node->style.max_w) border_w = node->style.max_w;
    float content_w = border_w - pad_l - pad_r;
    if (content_w < 0) content_w = 0;

    float inner_w = content_w;
    float inner_h = 0;

    nv_html_node *items[128];
    int item_count = 0;
    for (nv_html_node *c = node->first_child; c && item_count < 128; c = c->next) {
        if (c->type == NV_HTML_TEXT) continue;
        if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
        items[item_count++] = c;
    }

    if (item_count == 0) {
        layout_text_block(doc, node, x + pad_l, y + pad_t, inner_w);
        if (node->style.height_set) {
            float h = node->style.height;
            node->rect = nv_rect_make(x, y, border_w, h);
            node->content = nv_rect_make(x + pad_l, y + pad_t, inner_w,
                                         h - pad_t - pad_b);
        }
        return;
    }

    float gap = node->style.gap;
    float mains[128];
    float grows[128];
    float total_main = 0;
    float total_grow = 0;
    float container_main = row
        ? inner_w
        : (node->style.height_set ? node->style.height - pad_t - pad_b : 0);

    if (!row && container_main > 0) {
        float y_probe = y + pad_t;
        for (int i = 0; i < item_count; i++) {
            nv_html_node *ch = items[i];
            resolve_pct(ch, inner_w, container_main);
            grows[i] = ch->style.grow;
            if (ch->style.height_set) {
                mains[i] = ch->style.height;
            } else if (ch->style.grow > 0) {
                mains[i] = 0;
            } else {
                layout_flex_child(doc, ch, x + pad_l, y_probe, inner_w, inner_w);
                mains[i] = ch->rect.h;
                y_probe += mains[i] + gap;
            }
            total_grow += grows[i];
            total_main += mains[i];
        }
        total_main += gap * (float)(item_count > 0 ? item_count - 1 : 0);
        if (total_grow > 0 && total_main < container_main) {
            float free_space = container_main - total_main;
            for (int i = 0; i < item_count; i++) {
                if (grows[i] > 0) {
                    mains[i] += free_space * (grows[i] / total_grow);
                }
            }
            total_main = container_main;
        }
    } else {
        for (int i = 0; i < item_count; i++) {
            nv_html_node *ch = items[i];
            resolve_pct(ch, inner_w, container_main);
            if (row) {
                mains[i] = resolve_main_size(doc, ch, true, inner_w, 0);
                if (ch->style.display == NV_HTML_DISPLAY_BLOCK && !ch->style.width_set &&
                    ch->style.width_pct < 0) {
                    float need = measure_intrinsic_w(doc, ch);
                    if (need > 0 && need < inner_w) mains[i] = need;
                    else if (ch->style.grow <= 0) mains[i] = inner_w;
                }
            } else {
                mains[i] = ch->style.height_set ? ch->style.height : 0;
            }
            grows[i] = ch->style.grow;
            total_grow += grows[i];
            total_main += mains[i];
        }
        total_main += gap * (float)(item_count > 0 ? item_count - 1 : 0);
        float free_space = 0;
        if (row && total_grow > 0 && container_main > 0 && total_main < container_main) {
            free_space = container_main - total_main;
            for (int i = 0; i < item_count; i++) {
                if (grows[i] > 0) {
                    mains[i] += free_space * (grows[i] / total_grow);
                }
            }
            total_main = container_main;
        }
    }

    float content_main = total_main;
    float offset = 0;
    if (row) {
        if (node->style.justify == NV_HTML_JUSTIFY_CENTER) {
            offset = (inner_w - content_main) * 0.5f;
        } else if (node->style.justify == NV_HTML_JUSTIFY_END) {
            offset = inner_w - content_main;
        } else if (node->style.justify == NV_HTML_JUSTIFY_SPACE_BETWEEN && item_count > 1) {
            float extra = inner_w - content_main;
            if (extra > 0) gap += extra / (float)(item_count - 1);
        } else if (node->style.justify == NV_HTML_JUSTIFY_SPACE_AROUND && item_count > 0) {
            float extra = inner_w - content_main;
            if (extra > 0) {
                float g = extra / (float)item_count;
                offset = g * 0.5f;
                gap += g;
            }
        }
        if (offset < 0) offset = 0;
    }

    float cross_size = 0;
    float y_cursor = y + pad_t;
    float x_cursor = x + pad_l + offset;

    for (int i = 0; i < item_count; i++) {
        nv_html_node *ch = items[i];
        if (row) {
            layout_flex_child(doc, ch, x_cursor, y + pad_t, mains[i], inner_w);
            if (ch->rect.h > cross_size) cross_size = ch->rect.h;
            x_cursor += mains[i] + gap;
        } else {
            float ch_w = inner_w;
            if (ch->style.width_set) ch_w = ch->style.width;
            float main_h = mains[i];
            if (main_h > 0) {
                float cl = ch->style.padding[3] + ch->style.border_w[3];
                float ct = ch->style.padding[0] + ch->style.border_w[0];
                float cr = ch->style.padding[1] + ch->style.border_w[1];
                float cb = ch->style.padding[2] + ch->style.border_w[2];
                ch->rect = nv_rect_make(x + pad_l, y_cursor, ch_w, main_h);
                ch->content = nv_rect_make(
                    x + pad_l + cl, y_cursor + ct,
                    ch_w - cl - cr, main_h - ct - cb);
                if (ch->style.display == NV_HTML_DISPLAY_FLEX) {
                    bool hs = ch->style.height_set;
                    float old_h = ch->style.height;
                    if (!hs) {
                        ch->style.height_set = true;
                        ch->style.height = main_h;
                    }
                    layout_flex(doc, ch, x + pad_l, y_cursor, ch_w);
                    if (!hs) {
                        ch->style.height_set = false;
                        ch->style.height = old_h;
                    }
                } else if (only_inline_children(ch)) {
                    layout_text_block(doc, ch, ch->content.x, ch->content.y, ch->content.w);
                } else {
                    layout_block_children(doc, ch, ch->content.x, ch->content.y, ch->content.w);
                }
                ch->rect = nv_rect_make(x + pad_l, y_cursor, ch_w, main_h);
                ch->content = nv_rect_make(
                    x + pad_l + cl, y_cursor + ct,
                    ch_w - cl - cr, main_h - ct - cb);
            } else {
                layout_flex_child(doc, ch, x + pad_l, y_cursor, ch_w, inner_w);
            }
            y_cursor += (main_h > 0 ? main_h : ch->rect.h) + gap;
        }
    }

    if (row) {
        float line_cross = cross_size;
        if (node->style.height_set) {
            float definite = node->style.height - pad_t - pad_b;
            if (definite > line_cross) line_cross = definite;
        }
        if (node->style.align == NV_HTML_ALIGN_STRETCH && line_cross > 0) {
            cross_size = line_cross;
            for (int i = 0; i < item_count; i++) {
                nv_html_node *ch = items[i];
                if (ch->style.height_set) continue;
                float cl = ch->style.padding[3] + ch->style.border_w[3];
                float ct = ch->style.padding[0] + ch->style.border_w[0];
                float cr = ch->style.padding[1] + ch->style.border_w[1];
                float cb = ch->style.padding[2] + ch->style.border_w[2];
                float cx = ch->rect.x;
                ch->rect = nv_rect_make(cx, y + pad_t, ch->rect.w, cross_size);
                ch->content = nv_rect_make(cx + cl, y + pad_t + ct,
                                           ch->rect.w - cl - cr, cross_size - ct - cb);
                if (ch->content.h < 0) ch->content.h = 0;
                if (ch->style.display == NV_HTML_DISPLAY_FLEX) {
                    layout_flex(doc, ch, cx, y + pad_t, ch->rect.w);
                    ch->rect = nv_rect_make(cx, y + pad_t, ch->rect.w, cross_size);
                    ch->content = nv_rect_make(cx + cl, y + pad_t + ct,
                                               ch->rect.w - cl - cr, cross_size - ct - cb);
                } else if (only_inline_children(ch)) {
                    layout_text_block(doc, ch, ch->content.x, ch->content.y, ch->content.w);
                    ch->rect = nv_rect_make(cx, y + pad_t, ch->rect.w, cross_size);
                    ch->content.h = cross_size - ct - cb;
                } else {
                    layout_block_children(doc, ch, ch->content.x, ch->content.y, ch->content.w);
                    ch->rect = nv_rect_make(cx, y + pad_t, ch->rect.w, cross_size);
                    ch->content.h = cross_size - ct - cb;
                }
            }
        } else {
            for (int i = 0; i < item_count; i++) {
                nv_html_node *ch = items[i];
                float ay = y + pad_t;
                if (node->style.align == NV_HTML_ALIGN_CENTER) {
                    ay = y + pad_t + (cross_size - ch->rect.h) * 0.5f;
                } else if (node->style.align == NV_HTML_ALIGN_END) {
                    ay = y + pad_t + cross_size - ch->rect.h;
                }
                float delta = ay - ch->rect.y;
                if (delta != 0) {
                    ch->rect.y += delta;
                    ch->content.y += delta;
                }
            }
        }
        float max_bottom = y + pad_t;
        for (int i = 0; i < item_count; i++) {
            float b = items[i]->rect.y + items[i]->rect.h;
            if (b > max_bottom) max_bottom = b;
        }
        inner_h = max_bottom - (y + pad_t);
    } else {
        inner_h = y_cursor - gap - (y + pad_t);
        if (inner_h < 0) inner_h = 0;
        for (int i = 0; i < item_count; i++) {
            nv_html_node *ch = items[i];
            if (node->style.align == NV_HTML_ALIGN_CENTER) {
                float cx_off = (inner_w - ch->rect.w) * 0.5f;
                ch->rect.x += cx_off;
                ch->content.x += cx_off;
            } else if (node->style.align == NV_HTML_ALIGN_END) {
                float cx_off = inner_w - ch->rect.w;
                ch->rect.x += cx_off;
                ch->content.x += cx_off;
            }
        }
    }

    float content_h = node->style.height_set ? node->style.height - pad_t - pad_b : inner_h;
    if (content_h < 0) content_h = 0;
    node->content = nv_rect_make(x + pad_l, y + pad_t, inner_w, content_h);
    node->rect = nv_rect_make(x, y, border_w, content_h + pad_t + pad_b);
}

void layout_flex_child(nv_html *doc, nv_html_node *ch, float x, float y, float main_w, float container_w) {
    (void)container_w;
    if (ch->style.display == NV_HTML_DISPLAY_FLEX) {
        layout_flex(doc, ch, x, y, main_w);
        return;
    }
    if (only_inline_children(ch)) {
        float pad_l = ch->style.padding[3] + ch->style.border_w[3];
        float pad_t = ch->style.padding[0] + ch->style.border_w[0];
        float pad_r = ch->style.padding[1] + ch->style.border_w[1];
        float pad_b = ch->style.padding[2] + ch->style.border_w[2];
        float content_w = main_w - pad_l - pad_r;
        if (content_w < 0) content_w = 0;
        layout_text_block(doc, ch, x + pad_l, y + pad_t, content_w);
        float h = ch->rect.h;
        if (ch->style.height_set) h = ch->style.height;
        ch->rect = nv_rect_make(x, y, main_w, h);
        ch->content = nv_rect_make(x + pad_l, y + pad_t, content_w,
                                   h - pad_t - pad_b);
        return;
    }
    float pad_l = ch->style.padding[3] + ch->style.border_w[3];
    float pad_t = ch->style.padding[0] + ch->style.border_w[0];
    float pad_r = ch->style.padding[1] + ch->style.border_w[1];
    float pad_b = ch->style.padding[2] + ch->style.border_w[2];
    float content_w = main_w - pad_l - pad_r;
    if (content_w < 0) content_w = 0;
    ch->content = nv_rect_make(x + pad_l, y + pad_t, content_w, 0);
    layout_block_children(doc, ch, x + pad_l, y + pad_t, content_w);
    float bottom = y;
    for (nv_html_node *c = ch->first_child; c; c = c->next) {
        if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
        float b = c->rect.y + c->rect.h + c->style.margin[2];
        if (b > bottom) bottom = b;
    }
    float inner_h = bottom - (y + pad_t);
    float h = ch->style.height_set ? ch->style.height : inner_h + pad_t + pad_b;
    ch->rect = nv_rect_make(x, y, main_w, h);
    ch->content.h = h - pad_t - pad_b;
}

void layout_block_children(nv_html *doc, nv_html_node *node, float x, float y, float avail_w) {
    float cy = y;
    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->style.display == NV_HTML_DISPLAY_NONE) continue;
        if (c->type == NV_HTML_TEXT) {
            if (!c->text || !*c->text) continue;
            nv_html_node tmp;
            memset(&tmp, 0, sizeof(tmp));
            tmp.type = NV_HTML_ELEMENT;
            tmp.tag = NULL;
            tmp.style = node->style;
            tmp.style.margin[0] = tmp.style.margin[1] = tmp.style.margin[2] = tmp.style.margin[3] = 0;
            tmp.style.padding[0] = tmp.style.padding[1] = tmp.style.padding[2] = tmp.style.padding[3] = 0;
            tmp.style.border_w[0] = tmp.style.border_w[1] = tmp.style.border_w[2] = tmp.style.border_w[3] = 0;
            tmp.style.bg = 0;
            tmp.style.radius = 0;
            tmp.first_child = c;
            tmp.last_child = c;
            text_run runs[64];
            int count = 0;
            collect_inline(&tmp, runs, &count, 64);
            float line_h = style_line_px(&node->style);
            float cx = 0;
            int lines = 1;
            for (int i = 0; i < count; i++) {
                nv_font *f = font_for(doc, runs[i].font_size, runs[i].bold);
                const char *p = runs[i].text;
                const char *end = p + runs[i].len;
                while (p < end) {
                    const char *word;
                    size_t wlen;
                    const char *before = p;
                    p = nv_html_next_word(p, &word, &wlen);
                    if (wlen == 0) {
                        if (p == before) break;
                        continue;
                    }
                    char wbuf[256];
                    size_t n = wlen < sizeof(wbuf) - 1 ? wlen : sizeof(wbuf) - 1;
                    memcpy(wbuf, word, n);
                    wbuf[n] = '\0';
                    float ww = nv_text_width(f, wbuf);
                    if (cx > 0 && cx + ww > avail_w) {
                        lines++;
                        cx = 0;
                        while (p < end && *p == ' ') p++;
                    }
                    cx += ww;
                    if (p < end && *p == ' ') {
                        float sw = nv_text_width(f, " ");
                        if (cx + sw <= avail_w) cx += sw;
                    }
                }
            }
            float h = (float)lines * line_h;
            c->rect = nv_rect_make(x, cy, avail_w, h);
            c->content = nv_rect_make(x, cy, avail_w, h);
            c->line_count = lines;
            cy += h;
            continue;
        }

        float ml = c->style.margin[3];
        float mr = c->style.margin[1];
        float mt = c->style.margin[0];
        float mb = c->style.margin[2];

        float parent_content_h = node->style.height_set
            ? node->style.height - (node->style.padding[0] + node->style.border_w[0] +
                                    node->style.padding[2] + node->style.border_w[2])
            : node->content.h;
        if (parent_content_h <= 0 && node->parent) {
            parent_content_h = node->parent->content.h;
        }
        if (parent_content_h <= 0 && node == doc->root) {
            parent_content_h = doc->height;
        }
        resolve_pct(c, node->content.w > 0 ? node->content.w : avail_w, parent_content_h);

        float bw;
        if (c->style.width_set) {
            bw = c->style.width;
        } else if (c->style.display == NV_HTML_DISPLAY_INLINE_BLOCK) {
            bw = measure_intrinsic_w(doc, c);
            if (bw <= 0) bw = avail_w - ml - mr;
        } else {
            bw = avail_w - ml - mr;
        }
        if (bw > c->style.max_w) bw = c->style.max_w;
        if (bw < c->style.min_w) bw = c->style.min_w;

        float bx = x + ml;
        float by = cy + mt;

        if (c->style.display == NV_HTML_DISPLAY_FLEX) {
            layout_flex(doc, c, bx, by, bw);
        } else if (only_inline_children(c)) {
            float pad_l = c->style.padding[3] + c->style.border_w[3];
            float pad_t = c->style.padding[0] + c->style.border_w[0];
            float pad_r = c->style.padding[1] + c->style.border_w[1];
            float pad_b = c->style.padding[2] + c->style.border_w[2];
            float cw = bw - pad_l - pad_r;
            if (cw < 0) cw = 0;
            layout_text_block(doc, c, bx + pad_l, by + pad_t, cw);
            float h = c->style.height_set ? c->style.height : c->rect.h;
            c->rect = nv_rect_make(bx, by, bw, h);
            c->content = nv_rect_make(bx + pad_l, by + pad_t, cw, h - pad_t - pad_b);
        } else {
            float pad_l = c->style.padding[3] + c->style.border_w[3];
            float pad_t = c->style.padding[0] + c->style.border_w[0];
            float pad_r = c->style.padding[1] + c->style.border_w[1];
            float pad_b = c->style.padding[2] + c->style.border_w[2];
            float cw = bw - pad_l - pad_r;
            if (cw < 0) cw = 0;
            float preset_h = c->style.height_set ? c->style.height - pad_t - pad_b : 0;
            if (preset_h < 0) preset_h = 0;
            c->content = nv_rect_make(bx + pad_l, by + pad_t, cw, preset_h);
            layout_block_children(doc, c, bx + pad_l, by + pad_t, cw);
            float bottom = by + pad_t;
            for (nv_html_node *g = c->first_child; g; g = g->next) {
                if (g->style.display == NV_HTML_DISPLAY_NONE) continue;
                float gb = g->rect.y + g->rect.h + g->style.margin[2];
                if (gb > bottom) bottom = gb;
            }
            float inner_h = bottom - (by + pad_t);
            float h = c->style.height_set ? c->style.height : inner_h + pad_t + pad_b;
            if (h < c->style.min_h) h = c->style.min_h;
            c->rect = nv_rect_make(bx, by, bw, h);
            c->content.h = h - pad_t - pad_b;
        }

        cy = c->rect.y + c->rect.h + mb;
    }
    node->content.h = cy - y;
}

void nv_html_layout_tree(nv_html *doc, float width, float height) {
    if (!doc || !doc->root) return;
    doc->width = width;
    doc->height = height;
    nv_html_compute_styles(doc);

    nv_html_node *root = doc->root;
    root->rect = nv_rect_make(0, 0, width, height);
    float pad_l = root->style.padding[3] + root->style.border_w[3];
    float pad_t = root->style.padding[0] + root->style.border_w[0];
    float pad_r = root->style.padding[1] + root->style.border_w[1];
    float pad_b = root->style.padding[2] + root->style.border_w[2];
    root->content = nv_rect_make(pad_l, pad_t, width - pad_l - pad_r, height - pad_t - pad_b);

    if (root->style.display == NV_HTML_DISPLAY_FLEX) {
        layout_flex(doc, root, 0, 0, width);
        root->rect = nv_rect_make(0, 0, width, height);
        root->content = nv_rect_make(pad_l, pad_t, width - pad_l - pad_r, height - pad_t - pad_b);
    } else {
        layout_block_children(doc, root, pad_l, pad_t, width - pad_l - pad_r);
    }
    doc->dirty_layout = false;
}

static uint32_t alpha_color(nv_color c, float opacity) {
    if (opacity >= 0.999f) return c;
    uint32_t a = (uint32_t)(NV_COLOR_A(c) * opacity);
    return (a << 24) | (c & 0x00FFFFFFu);
}

static void paint_node(nv_html *doc, nv_canvas *canvas, nv_html_node *node) {
    if (node->style.display == NV_HTML_DISPLAY_NONE) return;
    if (node->type == NV_HTML_TEXT) return;

    if (node->rect.w <= 0 || node->rect.h <= 0) {
        bool has_paint = node->style.bg || node->style.border_w[0] > 0 ||
                         node->style.border_w[1] > 0 || node->style.border_w[2] > 0 ||
                         node->style.border_w[3] > 0;
        if (!has_paint) {
            for (nv_html_node *c = node->first_child; c; c = c->next) {
                paint_node(doc, canvas, c);
            }
            return;
        }
    }

    float op = node->style.opacity;
    nv_rect saved_clip = canvas->clip;

    if (node->style.bg && node->rect.w > 0 && node->rect.h > 0) {
        nv_color bg = alpha_color(node->style.bg, op);
        if (node->style.radius > 0.5f) {
            nv_canvas_fill_round_rect(canvas, node->rect, node->style.radius, bg);
        } else {
            nv_canvas_fill_rect(canvas, node->rect, bg);
        }
    }

    bool has_border = node->style.border_w[0] > 0 || node->style.border_w[1] > 0 ||
                      node->style.border_w[2] > 0 || node->style.border_w[3] > 0;
    if (has_border && node->rect.w > 0 && node->rect.h > 0) {
        nv_color bc = alpha_color(node->style.border_c, op);
        float t = node->style.border_w[0];
        if (node->style.radius > 0.5f) {
            nv_canvas_stroke_round_rect(canvas, node->rect, node->style.radius, t, bc);
        } else {
            nv_canvas_stroke_rect(canvas, node->rect, t, bc);
        }
    }

    if (node->style.overflow == NV_HTML_OVERFLOW_HIDDEN) {
        nv_canvas_set_clip(canvas, nv_rect_intersect(node->rect, saved_clip));
    }

    bool text_only = only_inline_children(node);
    if (text_only) {
        text_run runs[64];
        int count = 0;
        collect_inline(node, runs, &count, 64);
        if (count > 0) {
            float line_h = style_line_px(&node->style);
            float x0 = node->content.x;
            float y0 = node->content.y;
            float avail_w = node->content.w;

            typedef struct seg {
                int run;
                const char *p;
                const char *end;
            } seg;
            seg segs[64];
            int seg_count = 0;
            for (int i = 0; i < count; i++) {
                segs[seg_count].run = i;
                segs[seg_count].p = runs[i].text;
                segs[seg_count].end = runs[i].text + runs[i].len;
                seg_count++;
            }

            float cy = y0;
            float cx = x0;
            float line_start_x = x0;
            int si = 0;

            while (si < seg_count) {
                seg *s = &segs[si];
                if (s->p >= s->end) {
                    si++;
                    continue;
                }
                nv_font *f = font_for(doc, runs[s->run].font_size, runs[s->run].bold);
                const char *word;
                size_t wlen;
                const char *before = s->p;
                s->p = nv_html_next_word(s->p, &word, &wlen);
                if (wlen == 0) {
                    if (s->p == before) {
                        si++;
                        continue;
                    }
                    if (cx > line_start_x && cx + nv_text_width(f, " ") > x0 + avail_w) {
                        cx = line_start_x;
                        cy += line_h;
                    } else if (s->p < s->end && *s->p == ' ') {
                        s->p++;
                    }
                    continue;
                }
                char wbuf[256];
                size_t n = wlen < sizeof(wbuf) - 1 ? wlen : sizeof(wbuf) - 1;
                memcpy(wbuf, word, n);
                wbuf[n] = '\0';
                float ww = nv_text_width(f, wbuf);

                if (cx > line_start_x && cx + ww > x0 + avail_w) {
                    cx = line_start_x;
                    cy += line_h;
                    while (s->p < s->end && *s->p == ' ') s->p++;
                }

                nv_color col = alpha_color(runs[s->run].color, op);
                if (runs[s->run].bold) {
                    nv_canvas_draw_text(canvas, f, cx + 0.6f, cy, wbuf, col);
                }
                nv_canvas_draw_text(canvas, f, cx, cy, wbuf, col);
                cx += ww;

                if (s->p < s->end && *s->p == ' ') {
                    float sw = nv_text_width(f, " ");
                    if (cx + sw > x0 + avail_w) {
                        cx = line_start_x;
                        cy += line_h;
                    } else {
                        cx += sw;
                    }
                    s->p++;
                }
            }
        }
    }

    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->type == NV_HTML_TEXT) continue;
        if (is_inline_like(c) && text_only) continue;
        paint_node(doc, canvas, c);
    }

    if (node->style.overflow == NV_HTML_OVERFLOW_HIDDEN) {
        nv_canvas_set_clip(canvas, saved_clip);
    }
}

void nv_html_paint_tree(nv_html *doc, nv_canvas *canvas) {
    if (!doc || !doc->root) return;
    nv_canvas_reset_clip(canvas);
    paint_node(doc, canvas, doc->root);
}

static nv_html_node *hit_node(nv_html_node *node, float px, float py) {
    if (node->style.display == NV_HTML_DISPLAY_NONE) return NULL;
    if (node->type != NV_HTML_ELEMENT) return NULL;
    if (!nv_rect_contains(node->rect, px, py)) return NULL;

    nv_html_node *best = NULL;
    for (nv_html_node *c = node->first_child; c; c = c->next) {
        nv_html_node *hit = hit_node(c, px, py);
        if (hit) best = hit;
    }
    if (best) return best;

    if (node->rect.w > 0 && node->rect.h > 0) return node;
    return NULL;
}

static void clear_hover(nv_html_node *node) {
    node->hovered = false;
    for (nv_html_node *c = node->first_child; c; c = c->next) clear_hover(c);
}

void nv_html_hit_test(nv_html *doc, const nv_input *input) {
    if (!doc || !doc->root) return;
    clear_hover(doc->root);
    doc->hover_node = NULL;
    if (!input) return;
    nv_html_node *hit = hit_node(doc->root, (float)input->mouse_x, (float)input->mouse_y);
    if (hit) {
        hit->hovered = true;
        nv_html_node *p = hit->parent;
        while (p) {
            p->hovered = true;
            p = p->parent;
        }
        doc->hover_node = hit;
    }
}

static const char *click_action(nv_html_node *node) {
    if (!node) return NULL;
    const char *a = nv_html_get_attr(node, "data-action");
    if (a && *a) return a;
    a = nv_html_get_attr(node, "onclick");
    if (a && *a) return a;
    return NULL;
}

const char *nv_html_update(nv_html *doc) {
    if (!doc || !doc->input) return NULL;
    const nv_input *in = doc->input;

    if (doc->action) {
        nv_free(doc->action, strlen(doc->action) + 1);
        doc->action = NULL;
    }

    nv_html_hit_test(doc, in);

    if (in->mouse_pressed[NV_MOUSE_LEFT]) {
        doc->pressed_node = doc->hover_node;
        const char *a = click_action(doc->pressed_node);
        if (a) {
            if (doc->pending_action) nv_free(doc->pending_action, strlen(doc->pending_action) + 1);
            doc->pending_action = nv_html_strdup(a);
        }
    }
    if (in->mouse_released[NV_MOUSE_LEFT]) {
        if (doc->pressed_node && doc->pressed_node == doc->hover_node && doc->pending_action) {
            doc->action = doc->pending_action;
            doc->pending_action = NULL;
        } else if (doc->pending_action) {
            nv_free(doc->pending_action, strlen(doc->pending_action) + 1);
            doc->pending_action = NULL;
        }
        doc->pressed_node = NULL;
    }

    return doc->action;
}

void nv_html_set_input(nv_html *doc, const nv_input *input) {
    if (doc) doc->input = input;
}

void nv_html_layout(nv_html *doc, float width, float height) {
    nv_html_layout_tree(doc, width, height);
}

void nv_html_paint(nv_html *doc, nv_canvas *canvas) {
    nv_html_paint_tree(doc, canvas);
}

const char *nv_html_frame(nv_html *doc, nv_canvas *canvas, const nv_input *input) {
    if (!doc || !canvas) return NULL;
    doc->input = input;
    if (doc->dirty_layout || doc->width != (float)canvas->width || doc->height != (float)canvas->height) {
        nv_html_layout_tree(doc, (float)canvas->width, (float)canvas->height);
    }
    const char *action = nv_html_update(doc);
    nv_html_paint_tree(doc, canvas);
    return action;
}

static void write_color(FILE *out, nv_color c) {
    fprintf(out, "NV_RGB(0x%02X, 0x%02X, 0x%02X)",
            (unsigned)NV_COLOR_R(c), (unsigned)NV_COLOR_G(c), (unsigned)NV_COLOR_B(c));
}

static void write_text_escaped(FILE *out, const char *s) {
    fputc('"', out);
    for (; s && *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', out);
        if (*s == '\n') {
            fputs("\\n", out);
            continue;
        }
        fputc(*s, out);
    }
    fputc('"', out);
}

static void write_indent(FILE *out, int indent) {
    for (int i = 0; i < indent; i++) fputs("    ", out);
}

static void write_node_c(FILE *out, nv_html *doc, nv_html_node *node, int indent) {
    if (node->style.display == NV_HTML_DISPLAY_NONE) return;
    if (node->type == NV_HTML_TEXT) return;

    if (node->style.bg && node->rect.w > 0 && node->rect.h > 0) {
        write_indent(out, indent);
        fprintf(out, "nv_canvas_fill_round_rect(canvas, nv_rect_make(%.1ff, %.1ff, %.1ff, %.1ff), %.1ff, ",
                node->rect.x, node->rect.y, node->rect.w, node->rect.h, node->style.radius);
        write_color(out, node->style.bg);
        fprintf(out, ");\n");
    }
    if (node->style.border_w[0] > 0 && node->rect.w > 0 && node->rect.h > 0) {
        write_indent(out, indent);
        fprintf(out, "nv_canvas_stroke_round_rect(canvas, nv_rect_make(%.1ff, %.1ff, %.1ff, %.1ff), %.1ff, %.1ff, ",
                node->rect.x, node->rect.y, node->rect.w, node->rect.h,
                node->style.radius, node->style.border_w[0]);
        write_color(out, node->style.border_c);
        fprintf(out, ");\n");
    }

    bool text_only = only_inline_children(node);
    if (text_only) {
        text_run runs[64];
        int count = 0;
        collect_inline(node, runs, &count, 64);
        if (count > 0) {
            float x = node->content.x;
            float y = node->content.y;
            float avail = node->content.w;
            float line_h = style_line_px(&node->style);
            float cx = x;
            float cy = y;

            for (int i = 0; i < count; i++) {
                nv_font *f = font_for(doc, runs[i].font_size, runs[i].bold);
                const char *p = runs[i].text;
                const char *end = p + runs[i].len;
                while (p < end) {
                    const char *word;
                    size_t wlen;
                    const char *before = p;
                    p = nv_html_next_word(p, &word, &wlen);
                    if (wlen == 0) {
                        if (p == before) break;
                        if (cx > x && p < end && *p == ' ') {
                            float sw = nv_text_width(f, " ");
                            if (cx + sw > x + avail) {
                                cx = x;
                                cy += line_h;
                            } else {
                                cx += sw;
                            }
                            if (p < end && *p == ' ') p++;
                        }
                        continue;
                    }
                    char wbuf[256];
                    size_t n = wlen < sizeof(wbuf) - 1 ? wlen : sizeof(wbuf) - 1;
                    memcpy(wbuf, word, n);
                    wbuf[n] = '\0';
                    float ww = nv_text_width(f, wbuf);
                    if (cx > x && cx + ww > x + avail) {
                        cx = x;
                        cy += line_h;
                        while (p < end && *p == ' ') p++;
                    }
                    write_indent(out, indent);
                    fprintf(out, "nv_canvas_draw_text(canvas, nv_html_font(doc, %.1ff), %.1ff, %.1ff, ",
                            runs[i].font_size, cx, cy);
                    write_text_escaped(out, wbuf);
                    fprintf(out, ", ");
                    write_color(out, runs[i].color);
                    fprintf(out, ");\n");
                    cx += ww;
                    if (p < end && *p == ' ') {
                        float sw = nv_text_width(f, " ");
                        if (cx + sw > x + avail) {
                            cx = x;
                            cy += line_h;
                        } else {
                            cx += sw;
                        }
                        p++;
                    }
                }
            }
        }
    }

    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->type == NV_HTML_TEXT) continue;
        if (is_inline_like(c) && text_only) continue;
        write_node_c(out, doc, c, indent + 1);
    }
}

void nv_html_write_c(const nv_html *doc, FILE *out) {
    if (!doc || !out) return;
    nv_html *mut = (nv_html *)(uintptr_t)doc;
    if (mut->dirty_layout || mut->width <= 0 || mut->height <= 0) {
        float w = mut->width > 0 ? mut->width : 800;
        float h = mut->height > 0 ? mut->height : 600;
        nv_html_layout_tree(mut, w, h);
    }
    fprintf(out, "void nv_html_generated_ui(nv_canvas *canvas, nv_html *doc) {\n");
    write_node_c(out, mut, doc->root, 1);
    fprintf(out, "}\n");
}
