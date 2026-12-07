#include "nv_html_internal.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

char *nv_html_strdup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = (char *)nv_alloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

char *nv_html_strndup(const char *s, size_t n) {
    char *p = (char *)nv_alloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

bool nv_html_streq(const char *a, const char *b) {
    if (!a || !b) return a == b;
    return strcmp(a, b) == 0;
}

bool nv_html_streq_ci(const char *a, const char *b) {
    if (!a || !b) return a == b;
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return false;
        a++;
        b++;
    }
    return *a == *b;
}

static bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

const char *nv_html_next_word(const char *s, const char **word, size_t *len) {
    while (*s && is_space(*s)) s++;
    if (!*s) {
        *word = s;
        *len = 0;
        return s;
    }
    const char *start = s;
    while (*s && !is_space(*s)) s++;
    *word = start;
    *len = (size_t)(s - start);
    return s;
}

static void set_error(nv_html *doc, const char *msg) {
    if (doc->error) nv_free(doc->error, strlen(doc->error) + 1);
    doc->error = nv_html_strdup(msg);
}

static nv_color parse_color(const char *v, nv_color fallback) {
    if (!v || !*v) return fallback;
    if (nv_html_streq_ci(v, "transparent")) return 0;
    if (v[0] == '#') {
        v++;
        size_t n = strlen(v);
        unsigned r = 0, g = 0, b = 0, a = 255;
        if (n == 3 || n == 4) {
            unsigned rv = (unsigned)strtoul((char[2]){v[0], 0}, NULL, 16);
            unsigned gv = (unsigned)strtoul((char[2]){v[1], 0}, NULL, 16);
            unsigned bv = (unsigned)strtoul((char[2]){v[2], 0}, NULL, 16);
            r = rv * 17;
            g = gv * 17;
            b = bv * 17;
            if (n == 4) a = (unsigned)strtoul((char[2]){v[3], 0}, NULL, 16) * 17;
        } else if (n == 6 || n == 8) {
            char tmp[3] = {0, 0, 0};
            memcpy(tmp, v, 2);
            r = (unsigned)strtoul(tmp, NULL, 16);
            memcpy(tmp, v + 2, 2);
            g = (unsigned)strtoul(tmp, NULL, 16);
            memcpy(tmp, v + 4, 2);
            b = (unsigned)strtoul(tmp, NULL, 16);
            if (n == 8) {
                memcpy(tmp, v + 6, 2);
                a = (unsigned)strtoul(tmp, NULL, 16);
            }
        } else {
            return fallback;
        }
        return NV_RGBA(r, g, b, a);
    }
    if (nv_html_streq_ci(v, "black")) return NV_RGB(0, 0, 0);
    if (nv_html_streq_ci(v, "white")) return NV_RGB(255, 255, 255);
    if (nv_html_streq_ci(v, "red")) return NV_RGB(220, 50, 50);
    if (nv_html_streq_ci(v, "green")) return NV_RGB(50, 180, 90);
    if (nv_html_streq_ci(v, "blue")) return NV_RGB(60, 120, 230);
    if (nv_html_streq_ci(v, "gray") || nv_html_streq_ci(v, "grey")) return NV_RGB(128, 128, 128);
    if (nv_html_streq_ci(v, "silver")) return NV_RGB(192, 192, 192);
    if (nv_html_streq_ci(v, "orange")) return NV_RGB(250, 160, 40);
    if (nv_html_streq_ci(v, "yellow")) return NV_RGB(240, 220, 60);
    if (nv_html_streq_ci(v, "purple")) return NV_RGB(150, 80, 200);
    if (nv_html_streq_ci(v, "cyan")) return NV_RGB(60, 210, 230);
    if (nv_html_streq_ci(v, "magenta")) return NV_RGB(230, 70, 180);
    if (nv_html_streq_ci(v, "navy")) return NV_RGB(20, 40, 90);
    if (nv_html_streq_ci(v, "teal")) return NV_RGB(0, 128, 128);
    if (nv_html_streq_ci(v, "olive")) return NV_RGB(128, 128, 0);
    if (nv_html_streq_ci(v, "maroon")) return NV_RGB(128, 0, 0);
    if (nv_html_streq_ci(v, "lime")) return NV_RGB(0, 200, 0);
    if (nv_html_streq_ci(v, "aqua")) return NV_RGB(0, 255, 255);
    if (nv_html_streq_ci(v, "fuchsia")) return NV_RGB(255, 0, 255);
    if (nv_html_streq_ci(v, "darkslategray")) return NV_RGB(40, 55, 60);
    if (nv_html_streq_ci(v, "dodgerblue")) return NV_RGB(30, 144, 255);
    if (nv_html_streq_ci(v, "slategray")) return NV_RGB(112, 128, 144);
    if (nv_html_streq_ci(v, "dimgray")) return NV_RGB(105, 105, 105);
    if (nv_html_streq_ci(v, "lightgray")) return NV_RGB(211, 211, 211);
    if (nv_html_streq_ci(v, "whitesmoke")) return NV_RGB(245, 245, 245);
    if (nv_html_streq_ci(v, "gainsboro")) return NV_RGB(220, 220, 220);
    if (nv_html_streq_ci(v, "royalblue")) return NV_RGB(65, 105, 225);
    if (nv_html_streq_ci(v, "steelblue")) return NV_RGB(70, 130, 180);
    if (nv_html_streq_ci(v, "skyblue")) return NV_RGB(135, 206, 235);
    if (nv_html_streq_ci(v, "cornflowerblue")) return NV_RGB(100, 149, 237);
    if (nv_html_streq_ci(v, "mediumseagreen")) return NV_RGB(60, 179, 113);
    if (nv_html_streq_ci(v, "seagreen")) return NV_RGB(46, 139, 87);
    if (nv_html_streq_ci(v, "crimson")) return NV_RGB(220, 20, 60);
    if (nv_html_streq_ci(v, "tomato")) return NV_RGB(255, 99, 71);
    if (nv_html_streq_ci(v, "hotpink")) return NV_RGB(255, 105, 180);
    if (nv_html_streq_ci(v, "indigo")) return NV_RGB(75, 0, 130);
    if (nv_html_streq_ci(v, "slateblue")) return NV_RGB(106, 90, 205);
    if (nv_html_streq_ci(v, "rebeccapurple")) return NV_RGB(102, 51, 153);
    if (strncmp(v, "rgb(", 4) == 0) {
        const char *p = v + 4;
        float vals[4] = {0, 0, 0, 1};
        int i = 0;
        while (*p && i < 4) {
            while (*p && (is_space(*p) || *p == ',')) p++;
            if (*p == ')') break;
            char *end;
            vals[i] = strtof(p, &end);
            if (end == p) break;
            p = end;
            i++;
            if (i == 3 && *p == '%') {
                vals[0] = vals[0] * 2.55f;
                vals[1] = vals[1] * 2.55f;
                vals[2] = vals[2] * 2.55f;
                p++;
            }
        }
        if (i >= 3) {
            return NV_RGBA((uint32_t)vals[0], (uint32_t)vals[1], (uint32_t)vals[2],
                           (uint32_t)(vals[3] * 255.0f));
        }
        return fallback;
    }
    if (strncmp(v, "rgba(", 5) == 0) {
        const char *p = v + 5;
        float vals[4] = {0, 0, 0, 1};
        int i = 0;
        while (*p && i < 4) {
            while (*p && (is_space(*p) || *p == ',')) p++;
            if (*p == ')') break;
            char *end;
            vals[i] = strtof(p, &end);
            if (end == p) break;
            p = end;
            i++;
        }
        if (i >= 4) {
            return NV_RGBA((uint32_t)vals[0], (uint32_t)vals[1], (uint32_t)vals[2],
                           (uint32_t)(vals[3] * 255.0f));
        }
        if (i >= 3) {
            return NV_RGBA((uint32_t)vals[0], (uint32_t)vals[1], (uint32_t)vals[2], 255);
        }
        return fallback;
    }
    return fallback;
}

static float parse_length(const char *v, float percent_base, float em_base, float fallback, bool *set_out) {
    if (set_out) *set_out = false;
    if (!v || !*v) return fallback;
    if (nv_html_streq_ci(v, "auto")) return fallback;
    char *end;
    float n = strtof(v, &end);
    if (end == v) return fallback;
    while (*end && is_space(*end)) end++;
    if (*end == '%') {
        if (set_out) *set_out = true;
        return percent_base * n / 100.0f;
    }
    if (strncmp(end, "px", 2) == 0) {
        if (set_out) *set_out = true;
        return n;
    }
    if (strncmp(end, "em", 2) == 0) {
        if (set_out) *set_out = true;
        return n * em_base;
    }
    if (strncmp(end, "rem", 3) == 0) {
        if (set_out) *set_out = true;
        return n * 16.0f;
    }
    if (*end == '\0' || is_space(*end)) {
        if (set_out) *set_out = true;
        return n;
    }
    return fallback;
}

static bool parse_bool_kw(const char *v, const char *kw) {
    return v && nv_html_streq_ci(v, kw);
}

void nv_html_style_init(nv_html_style *s) {
    memset(s, 0, sizeof(*s));
    s->display = NV_HTML_DISPLAY_BLOCK;
    s->flex_dir = NV_HTML_DIR_ROW;
    s->justify = NV_HTML_JUSTIFY_START;
    s->align = NV_HTML_ALIGN_STRETCH;
    s->text_align = NV_HTML_ALIGN_TEXT_LEFT;
    s->overflow = NV_HTML_OVERFLOW_VISIBLE;
    s->width = 0;
    s->height = 0;
    s->width_pct = -1;
    s->height_pct = -1;
    s->min_w = 0;
    s->min_h = 0;
    s->max_w = 1e9f;
    s->max_h = 1e9f;
    s->radius = 0;
    s->gap = 0;
    s->grow = 0;
    s->font_size = 16.0f;
    s->line_height = 1.4f;
    s->color = NV_RGB(230, 230, 235);
    s->bg = 0;
    s->border_c = NV_RGB(70, 70, 90);
    s->opacity = 1.0f;
    s->bold = false;
    s->display_set = false;
    s->width_set = false;
    s->height_set = false;
}

static void apply_decl(nv_html_style *st, const char *prop, const char *val, float em_base, float pct_w, float pct_h) {
    bool set = false;
    if (nv_html_streq_ci(prop, "display")) {
        st->display_set = true;
        if (parse_bool_kw(val, "none")) st->display = NV_HTML_DISPLAY_NONE;
        else if (parse_bool_kw(val, "flex") || parse_bool_kw(val, "inline-flex")) st->display = NV_HTML_DISPLAY_FLEX;
        else if (parse_bool_kw(val, "inline-block")) st->display = NV_HTML_DISPLAY_INLINE_BLOCK;
        else if (parse_bool_kw(val, "inline")) st->display = NV_HTML_DISPLAY_INLINE;
        else st->display = NV_HTML_DISPLAY_BLOCK;
    } else if (nv_html_streq_ci(prop, "flex-direction")) {
        st->flex_dir = parse_bool_kw(val, "column") || parse_bool_kw(val, "column-reverse")
                       ? NV_HTML_DIR_COLUMN : NV_HTML_DIR_ROW;
    } else if (nv_html_streq_ci(prop, "justify-content")) {
        if (nv_html_streq_ci(val, "center")) st->justify = NV_HTML_JUSTIFY_CENTER;
        else if (nv_html_streq_ci(val, "flex-end") || nv_html_streq_ci(val, "end")) st->justify = NV_HTML_JUSTIFY_END;
        else if (nv_html_streq_ci(val, "space-between")) st->justify = NV_HTML_JUSTIFY_SPACE_BETWEEN;
        else if (nv_html_streq_ci(val, "space-around")) st->justify = NV_HTML_JUSTIFY_SPACE_AROUND;
        else st->justify = NV_HTML_JUSTIFY_START;
    } else if (nv_html_streq_ci(prop, "align-items")) {
        if (nv_html_streq_ci(val, "center")) st->align = NV_HTML_ALIGN_CENTER;
        else if (nv_html_streq_ci(val, "flex-end") || nv_html_streq_ci(val, "end")) st->align = NV_HTML_ALIGN_END;
        else if (nv_html_streq_ci(val, "stretch")) st->align = NV_HTML_ALIGN_STRETCH;
        else st->align = NV_HTML_ALIGN_START;
    } else if (nv_html_streq_ci(prop, "align-self")) {
        if (nv_html_streq_ci(val, "center")) st->align = NV_HTML_ALIGN_CENTER;
        else if (nv_html_streq_ci(val, "flex-end")) st->align = NV_HTML_ALIGN_END;
        else if (nv_html_streq_ci(val, "stretch")) st->align = NV_HTML_ALIGN_STRETCH;
        else if (nv_html_streq_ci(val, "flex-start")) st->align = NV_HTML_ALIGN_START;
    } else if (nv_html_streq_ci(prop, "text-align")) {
        if (nv_html_streq_ci(val, "center")) st->text_align = NV_HTML_ALIGN_TEXT_CENTER;
        else if (nv_html_streq_ci(val, "right") || nv_html_streq_ci(val, "end")) st->text_align = NV_HTML_ALIGN_TEXT_RIGHT;
        else st->text_align = NV_HTML_ALIGN_TEXT_LEFT;
    } else if (nv_html_streq_ci(prop, "overflow")) {
        st->overflow = parse_bool_kw(val, "hidden") || parse_bool_kw(val, "auto") || parse_bool_kw(val, "scroll")
                       ? NV_HTML_OVERFLOW_HIDDEN : NV_HTML_OVERFLOW_VISIBLE;
    } else if (nv_html_streq_ci(prop, "width")) {
        const char *pe = val ? val + strlen(val) : val;
        while (pe > val && is_space((unsigned char)pe[-1])) pe--;
        if (pe > val && pe[-1] == '%') {
            char tmp[64];
            size_t n = (size_t)(pe - 1 - val);
            if (n >= sizeof(tmp)) n = sizeof(tmp) - 1;
            memcpy(tmp, val, n);
            tmp[n] = '\0';
            st->width_pct = strtof(tmp, NULL);
            st->width_set = true;
            st->width = 0;
        } else {
            st->width = parse_length(val, pct_w, em_base, 0, &set);
            st->width_set = set;
            if (set) st->width_pct = -1;
        }
    } else if (nv_html_streq_ci(prop, "height")) {
        const char *pe = val ? val + strlen(val) : val;
        while (pe > val && is_space((unsigned char)pe[-1])) pe--;
        if (pe > val && pe[-1] == '%') {
            char tmp[64];
            size_t n = (size_t)(pe - 1 - val);
            if (n >= sizeof(tmp)) n = sizeof(tmp) - 1;
            memcpy(tmp, val, n);
            tmp[n] = '\0';
            st->height_pct = strtof(tmp, NULL);
            st->height_set = true;
            st->height = 0;
        } else {
            st->height = parse_length(val, pct_h, em_base, 0, &set);
            st->height_set = set;
            if (set) st->height_pct = -1;
        }
    } else if (nv_html_streq_ci(prop, "min-width")) {
        st->min_w = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "min-height")) {
        st->min_h = parse_length(val, pct_h, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "max-width")) {
        st->max_w = parse_length(val, pct_w, em_base, 1e9f, NULL);
    } else if (nv_html_streq_ci(prop, "max-height")) {
        st->max_h = parse_length(val, pct_h, em_base, 1e9f, NULL);
    } else if (nv_html_streq_ci(prop, "margin")) {
        const char *p = val;
        float m[4] = {0, 0, 0, 0};
        int i = 0;
        while (*p && i < 4) {
            while (*p && is_space(*p)) p++;
            if (!*p) break;
            char *end;
            float n = strtof(p, &end);
            if (end == p) break;
            p = end;
            float px = n;
            if (*p == '%') {
                px = pct_w * n / 100.0f;
                p++;
            } else if (strncmp(p, "px", 2) == 0) {
                p += 2;
            }
            m[i++] = px;
        }
        if (i == 1) {
            st->margin[0] = st->margin[1] = st->margin[2] = st->margin[3] = m[0];
        } else if (i == 2) {
            st->margin[0] = st->margin[2] = m[0];
            st->margin[1] = st->margin[3] = m[1];
        } else if (i == 3) {
            st->margin[0] = m[0];
            st->margin[1] = st->margin[3] = m[1];
            st->margin[2] = m[2];
        } else if (i == 4) {
            st->margin[0] = m[0];
            st->margin[1] = m[1];
            st->margin[2] = m[2];
            st->margin[3] = m[3];
        }
    } else if (nv_html_streq_ci(prop, "margin-top")) {
        st->margin[0] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "margin-right")) {
        st->margin[1] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "margin-bottom")) {
        st->margin[2] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "margin-left")) {
        st->margin[3] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "padding")) {
        const char *p = val;
        float m[4] = {0, 0, 0, 0};
        int i = 0;
        while (*p && i < 4) {
            while (*p && is_space(*p)) p++;
            if (!*p) break;
            char *end;
            float n = strtof(p, &end);
            if (end == p) break;
            p = end;
            float px = n;
            if (*p == '%') {
                px = pct_w * n / 100.0f;
                p++;
            } else if (strncmp(p, "px", 2) == 0) {
                p += 2;
            }
            m[i++] = px;
        }
        if (i == 1) {
            st->padding[0] = st->padding[1] = st->padding[2] = st->padding[3] = m[0];
        } else if (i == 2) {
            st->padding[0] = st->padding[2] = m[0];
            st->padding[1] = st->padding[3] = m[1];
        } else if (i == 3) {
            st->padding[0] = m[0];
            st->padding[1] = st->padding[3] = m[1];
            st->padding[2] = m[2];
        } else if (i == 4) {
            st->padding[0] = m[0];
            st->padding[1] = m[1];
            st->padding[2] = m[2];
            st->padding[3] = m[3];
        }
    } else if (nv_html_streq_ci(prop, "padding-top")) {
        st->padding[0] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "padding-right")) {
        st->padding[1] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "padding-bottom")) {
        st->padding[2] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "padding-left")) {
        st->padding[3] = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "border")) {
        const char *p = val;
        while (*p && is_space(*p)) p++;
        char *end;
        float n = strtof(p, &end);
        if (end != p) {
            p = end;
            if (strncmp(p, "px", 2) == 0) p += 2;
            st->border_w[0] = st->border_w[1] = st->border_w[2] = st->border_w[3] = n;
        }
        while (*p && is_space(*p)) p++;
        while (*p && !is_space(*p)) p++;
        while (*p && is_space(*p)) p++;
        if (*p) {
            char colbuf[64];
            size_t ci = 0;
            while (*p && !is_space(*p) && ci < sizeof(colbuf) - 1) colbuf[ci++] = *p++;
            colbuf[ci] = '\0';
            if (!nv_html_streq_ci(colbuf, "solid") && !nv_html_streq_ci(colbuf, "none") &&
                !nv_html_streq_ci(colbuf, "dashed") && !nv_html_streq_ci(colbuf, "dotted")) {
                st->border_c = parse_color(colbuf, st->border_c);
            }
        }
    } else if (nv_html_streq_ci(prop, "border-width")) {
        float w = parse_length(val, pct_w, em_base, 1, NULL);
        st->border_w[0] = st->border_w[1] = st->border_w[2] = st->border_w[3] = w;
    } else if (nv_html_streq_ci(prop, "border-color")) {
        st->border_c = parse_color(val, st->border_c);
    } else if (nv_html_streq_ci(prop, "border-radius")) {
        st->radius = parse_length(val, pct_w < pct_h ? pct_w : pct_h, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "background") || nv_html_streq_ci(prop, "background-color")) {
        if (nv_html_streq_ci(val, "none")) st->bg = 0;
        else st->bg = parse_color(val, st->bg);
    } else if (nv_html_streq_ci(prop, "color")) {
        st->color = parse_color(val, st->color);
    } else if (nv_html_streq_ci(prop, "font-size")) {
        st->font_size = parse_length(val, pct_h, em_base, st->font_size, NULL);
        if (st->font_size < 6) st->font_size = 6;
    } else if (nv_html_streq_ci(prop, "line-height")) {
        char *end;
        float n = strtof(val, &end);
        if (end != val && *end == '\0') {
            if (n > 0 && n < 10) st->line_height = n;
            else st->line_height = n / (st->font_size > 0 ? st->font_size : 16.0f);
        } else {
            float px = parse_length(val, pct_h, em_base, st->font_size * 1.4f, NULL);
            st->line_height = px / (st->font_size > 0 ? st->font_size : 16.0f);
        }
        if (st->line_height < 0.5f) st->line_height = 0.5f;
    } else if (nv_html_streq_ci(prop, "font-weight")) {
        st->bold = atoi(val) >= 600 || nv_html_streq_ci(val, "bold") || nv_html_streq_ci(val, "bolder");
    } else if (nv_html_streq_ci(prop, "gap")) {
        st->gap = parse_length(val, pct_w, em_base, 0, NULL);
    } else if (nv_html_streq_ci(prop, "row-gap")) {
        st->gap = parse_length(val, pct_h, em_base, st->gap, NULL);
    } else if (nv_html_streq_ci(prop, "flex-grow")) {
        st->grow = strtof(val, NULL);
    } else if (nv_html_streq_ci(prop, "flex")) {
        const char *p = val;
        char *end;
        float n = strtof(p, &end);
        if (end != p) {
            st->grow = n;
            p = end;
            while (*p && is_space(*p)) p++;
            if (*p && *p != '/') {
                float b = strtof(p, &end);
                if (end != p && !st->width_set) {
                    st->width = b;
                    st->width_set = true;
                }
            }
        }
    } else if (nv_html_streq_ci(prop, "opacity")) {
        st->opacity = strtof(val, NULL);
        if (st->opacity < 0) st->opacity = 0;
        if (st->opacity > 1) st->opacity = 1;
    }
}

void nv_html_apply_default_style(nv_html_node *node) {
    if (!node || node->type != NV_HTML_ELEMENT) return;
    nv_html_style_init(&node->style);
    const char *t = node->tag;
    if (!t) return;
    if (nv_html_streq_ci(t, "body")) {
        node->style.padding[0] = node->style.padding[1] = node->style.padding[2] = node->style.padding[3] = 16;
        node->style.bg = NV_RGB(18, 18, 24);
        node->style.height_pct = 100;
        node->style.height_set = true;
    } else if (nv_html_streq_ci(t, "html")) {
        node->style.height_pct = 100;
        node->style.height_set = true;
        node->style.margin[0] = node->style.margin[1] = node->style.margin[2] = node->style.margin[3] = 0;
    } else if (nv_html_streq_ci(t, "h1")) {
        node->style.font_size = 32;
        node->style.bold = true;
        node->style.margin[0] = 8;
        node->style.margin[2] = 8;
        node->style.color = NV_RGB(245, 245, 250);
    } else if (nv_html_streq_ci(t, "h2")) {
        node->style.font_size = 24;
        node->style.bold = true;
        node->style.margin[0] = 8;
        node->style.margin[2] = 8;
        node->style.color = NV_RGB(240, 240, 248);
    } else if (nv_html_streq_ci(t, "h3")) {
        node->style.font_size = 18;
        node->style.bold = true;
        node->style.margin[0] = 6;
        node->style.margin[2] = 6;
    } else if (nv_html_streq_ci(t, "p")) {
        node->style.margin[0] = 4;
        node->style.margin[2] = 4;
        node->style.line_height = 1.5f;
    } else if (nv_html_streq_ci(t, "button")) {
        node->style.display = NV_HTML_DISPLAY_INLINE_BLOCK;
        node->style.padding[0] = node->style.padding[2] = 8;
        node->style.padding[1] = node->style.padding[3] = 16;
        node->style.bg = NV_RGB(70, 90, 200);
        node->style.color = NV_RGB(255, 255, 255);
        node->style.radius = 8;
        node->style.bold = true;
        node->style.border_w[0] = node->style.border_w[1] = node->style.border_w[2] = node->style.border_w[3] = 1;
        node->style.border_c = NV_RGBA(255, 255, 255, 40);
        node->style.margin[3] = 8;
    } else if (nv_html_streq_ci(t, "input") || nv_html_streq_ci(t, "textarea") || nv_html_streq_ci(t, "select")) {
        node->style.display = NV_HTML_DISPLAY_BLOCK;
        node->style.padding[0] = node->style.padding[2] = 8;
        node->style.padding[1] = node->style.padding[3] = 10;
        node->style.bg = NV_RGB(24, 24, 34);
        node->style.color = NV_RGB(235, 235, 240);
        node->style.radius = 6;
        node->style.border_w[0] = node->style.border_w[1] = node->style.border_w[2] = node->style.border_w[3] = 1;
        node->style.border_c = NV_RGB(70, 70, 95);
        node->style.margin[2] = 8;
        if (nv_html_streq_ci(t, "textarea")) {
            node->style.height = 90;
            node->style.height_set = true;
        }
    } else if (nv_html_streq_ci(t, "label")) {
        node->style.display = NV_HTML_DISPLAY_BLOCK;
        node->style.margin[2] = 4;
        node->style.color = NV_RGB(170, 170, 190);
        node->style.font_size = 13;
    } else if (nv_html_streq_ci(t, "ul") || nv_html_streq_ci(t, "ol")) {
        node->style.padding[3] = 24;
        node->style.margin[2] = 8;
    } else if (nv_html_streq_ci(t, "li")) {
        node->style.display = NV_HTML_DISPLAY_BLOCK;
        node->style.margin[2] = 4;
    } else if (nv_html_streq_ci(t, "a")) {
        node->style.color = NV_RGB(110, 160, 255);
    } else if (nv_html_streq_ci(t, "hr")) {
        node->style.margin[0] = 8;
        node->style.margin[2] = 8;
        node->style.border_w[0] = 1;
        node->style.border_c = NV_RGB(60, 60, 80);
        node->style.height = 1;
        node->style.height_set = true;
        node->style.bg = 0;
    } else if (nv_html_streq_ci(t, "span") || nv_html_streq_ci(t, "b") || nv_html_streq_ci(t, "strong") ||
               nv_html_streq_ci(t, "i") || nv_html_streq_ci(t, "em") || nv_html_streq_ci(t, "code")) {
        node->style.display = NV_HTML_DISPLAY_INLINE;
        if (nv_html_streq_ci(t, "b") || nv_html_streq_ci(t, "strong")) node->style.bold = true;
        if (nv_html_streq_ci(t, "code")) {
            node->style.font_size = 14;
            node->style.bg = NV_RGB(30, 30, 44);
            node->style.padding[1] = 4;
            node->style.padding[3] = 4;
            node->style.radius = 4;
        }
    }
}

static bool is_void_tag(const char *tag) {
    static const char *voids[] = {"br", "hr", "img", "input", "meta", "link", "area", "base",
                                  "col", "embed", "source", "track", "wbr", NULL};
    for (int i = 0; voids[i]; i++) {
        if (nv_html_streq_ci(tag, voids[i])) return true;
    }
    return false;
}

static const char *decode_entities(const char *s, size_t n, char *buf, size_t buf_cap) {
    size_t oi = 0;
    size_t i = 0;
    while (i < n && oi + 8 < buf_cap) {
        if (s[i] == '&') {
            if (i + 4 <= n && strncmp(s + i, "&lt;", 4) == 0) {
                buf[oi++] = '<';
                i += 4;
                continue;
            }
            if (i + 4 <= n && strncmp(s + i, "&gt;", 4) == 0) {
                buf[oi++] = '>';
                i += 4;
                continue;
            }
            if (i + 5 <= n && strncmp(s + i, "&amp;", 5) == 0) {
                buf[oi++] = '&';
                i += 5;
                continue;
            }
            if (i + 6 <= n && strncmp(s + i, "&quot;", 6) == 0) {
                buf[oi++] = '"';
                i += 6;
                continue;
            }
            if (i + 6 <= n && strncmp(s + i, "&apos;", 6) == 0) {
                buf[oi++] = '\'';
                i += 6;
                continue;
            }
            if (i + 6 <= n && strncmp(s + i, "&nbsp;", 6) == 0) {
                buf[oi++] = ' ';
                i += 6;
                continue;
            }
        }
        buf[oi++] = s[i++];
    }
    buf[oi] = '\0';
    return buf;
}

static nv_html_node *node_new(int type, const char *tag) {
    nv_html_node *n = (nv_html_node *)nv_calloc(1, sizeof(nv_html_node));
    if (!n) return NULL;
    n->type = type;
    if (tag) n->tag = nv_html_strdup(tag);
    if (type == NV_HTML_ELEMENT) nv_html_style_init(&n->style);
    return n;
}

static void node_append(nv_html_node *parent, nv_html_node *child) {
    child->parent = parent;
    if (parent->last_child) {
        parent->last_child->next = child;
    } else {
        parent->first_child = child;
    }
    parent->last_child = child;
}

static void node_free_children(nv_html_node *n) {
    nv_html_node *c = n->first_child;
    while (c) {
        nv_html_node *cn = c->next;
        c->next = NULL;
        node_free_children(c);
        nv_html_attr *a = c->attrs;
        while (a) {
            nv_html_attr *an = a->next;
            nv_free(a->name, strlen(a->name) + 1);
            nv_free(a->value, strlen(a->value) + 1);
            nv_free(a, sizeof(nv_html_attr));
            a = an;
        }
        if (c->tag) nv_free(c->tag, strlen(c->tag) + 1);
        if (c->text) nv_free(c->text, strlen(c->text) + 1);
        nv_free(c, sizeof(nv_html_node));
        c = cn;
    }
    n->first_child = NULL;
    n->last_child = NULL;
}

static void node_free(nv_html_node *n) {
    while (n) {
        nv_html_node *next = n->next;
        n->next = NULL;
        node_free_children(n);
        nv_html_attr *a = n->attrs;
        while (a) {
            nv_html_attr *an = a->next;
            nv_free(a->name, strlen(a->name) + 1);
            nv_free(a->value, strlen(a->value) + 1);
            nv_free(a, sizeof(nv_html_attr));
            a = an;
        }
        if (n->tag) nv_free(n->tag, strlen(n->tag) + 1);
        if (n->text) nv_free(n->text, strlen(n->text) + 1);
        nv_free(n, sizeof(nv_html_node));
        n = next;
    }
}

static void attr_set(nv_html_node *node, const char *name, const char *value) {
    for (nv_html_attr *a = node->attrs; a; a = a->next) {
        if (nv_html_streq_ci(a->name, name)) {
            nv_free(a->value, strlen(a->value) + 1);
            a->value = nv_html_strdup(value);
            return;
        }
    }
    nv_html_attr *a = (nv_html_attr *)nv_calloc(1, sizeof(nv_html_attr));
    a->name = nv_html_strdup(name);
    a->value = nv_html_strdup(value);
    a->next = node->attrs;
    node->attrs = a;
}

const char *nv_html_get_attr(const nv_html_node *node, const char *name) {
    if (!node || node->type != NV_HTML_ELEMENT) return NULL;
    for (nv_html_attr *a = node->attrs; a; a = a->next) {
        if (nv_html_streq_ci(a->name, name)) return a->value;
    }
    return NULL;
}

static const char *skip_ws(const char *p) {
    while (*p && is_space(*p)) p++;
    return p;
}

static const char *parse_html_nodes(nv_html *doc, const char *p, nv_html_node *parent, int depth);

static const char *parse_element(nv_html *doc, const char *p, nv_html_node *parent, int depth) {
    p++;
    char tag[64];
    size_t ti = 0;
    while (*p && !is_space(*p) && *p != '>' && *p != '/' && ti < sizeof(tag) - 1) {
        tag[ti++] = (char)tolower((unsigned char)*p);
        p++;
    }
    tag[ti] = '\0';
    if (ti == 0) return p;

    nv_html_node *node = node_new(NV_HTML_ELEMENT, tag);
    if (!node) return p;

    for (;;) {
        p = skip_ws(p);
        if (!*p) break;
        if (*p == '>') {
            p++;
            break;
        }
        if (*p == '/' && p[1] == '>') {
            p += 2;
            node_append(parent, node);
            return p;
        }
        if (*p == '/') {
            p++;
            continue;
        }
        char aname[64];
        size_t ai = 0;
        while (*p && (isalnum((unsigned char)*p) || *p == '-' || *p == '_' || *p == ':') && ai < sizeof(aname) - 1) {
            aname[ai++] = (char)tolower((unsigned char)*p);
            p++;
        }
        aname[ai] = '\0';
        if (ai == 0) {
            p++;
            continue;
        }
        p = skip_ws(p);
        char aval[512];
        size_t vi = 0;
        aval[0] = '\0';
        if (*p == '=') {
            p++;
            p = skip_ws(p);
            if (*p == '"' || *p == '\'') {
                char q = *p++;
                while (*p && *p != q && vi < sizeof(aval) - 1) aval[vi++] = *p++;
                if (*p == q) p++;
            } else {
                while (*p && !is_space(*p) && *p != '>' && *p != '/' && vi < sizeof(aval) - 1) aval[vi++] = *p++;
            }
            aval[vi] = '\0';
        }
        attr_set(node, aname, aval);
    }

    if (is_void_tag(tag)) {
        node_append(parent, node);
        return p;
    }

    p = parse_html_nodes(doc, p, node, depth + 1);
    node_append(parent, node);
    return p;
}

static const char *parse_html_nodes(nv_html *doc, const char *p, nv_html_node *parent, int depth) {
    if (depth > 64) return p;
    while (*p) {
        if (*p == '<') {
            if (p[1] == '!') {
                if (p[2] == '-' && p[3] == '-') {
                    const char *e = strstr(p + 4, "-->");
                    p = e ? e + 3 : p + strlen(p);
                    continue;
                }
                const char *e = strchr(p, '>');
                p = e ? e + 1 : p + strlen(p);
                continue;
            }
            if (p[1] == '/') {
                const char *e = strchr(p, '>');
                return e ? e + 1 : p + strlen(p);
            }
            if (p[1] == '?' || p[1] == '%') {
                const char *e = strchr(p, '>');
                p = e ? e + 1 : p + strlen(p);
                continue;
            }
            if (isalpha((unsigned char)p[1])) {
                p = parse_element(doc, p, parent, depth);
                continue;
            }
            const char *e = strchr(p, '>');
            p = e ? e + 1 : p + strlen(p);
            continue;
        }
        const char *start = p;
        while (*p && *p != '<') p++;
        size_t len = (size_t)(p - start);
        bool whitespace_only = true;
        for (size_t i = 0; i < len; i++) {
            if (!is_space(start[i])) {
                whitespace_only = false;
                break;
            }
        }
        if (whitespace_only) {
            bool has_newline = memchr(start, '\n', len) != NULL;
            if (has_newline) continue;
            if (len == 0) continue;
        }
        char buf[1024];
        const char *decoded = decode_entities(start, len, buf, sizeof(buf));
        nv_html_node *tn = node_new(NV_HTML_TEXT, NULL);
        tn->text = nv_html_strdup(decoded);
        node_append(parent, tn);
    }
    return p;
}

static const char *skip_css_ws_comments(const char *p) {
    for (;;) {
        while (*p && is_space(*p)) p++;
        if (p[0] == '/' && p[1] == '*') {
            const char *e = strstr(p + 2, "*/");
            if (!e) return p + strlen(p);
            p = e + 2;
            continue;
        }
        return p;
    }
}

static void free_decls(nv_css_decl *d) {
    while (d) {
        nv_css_decl *n = d->next;
        nv_free(d->prop, strlen(d->prop) + 1);
        nv_free(d->value, strlen(d->value) + 1);
        nv_free(d, sizeof(nv_css_decl));
        d = n;
    }
}

static void free_compound(nv_css_compound *c) {
    if (c->tag) nv_free(c->tag, strlen(c->tag) + 1);
    if (c->id) nv_free(c->id, strlen(c->id) + 1);
    for (int i = 0; i < c->class_count; i++) {
        nv_free(c->classes[i], strlen(c->classes[i]) + 1);
    }
    if (c->classes) nv_free(c->classes, sizeof(char *) * (size_t)c->class_count);
    memset(c, 0, sizeof(*c));
}

static const char *parse_compound(const char *p, nv_css_compound *c) {
    memset(c, 0, sizeof(*c));
    bool any = false;
    while (*p && *p != '.' && *p != '#' && *p != ':' && *p != ' ' && *p != '>' &&
           *p != ',' && *p != '{' && *p != '[' && *p != '+' && *p != '~') {
        if (isalnum((unsigned char)*p) || *p == '-' || *p == '_' || *p == '*') {
            if (!c->tag && *p != '*') {
                char buf[64];
                size_t i = 0;
                while (*p && (isalnum((unsigned char)*p) || *p == '-' || *p == '_') && i < sizeof(buf) - 1) {
                    buf[i++] = (char)tolower((unsigned char)*p);
                    p++;
                }
                buf[i] = '\0';
                c->tag = nv_html_strdup(buf);
                any = true;
                continue;
            }
            break;
        }
        break;
    }
    for (;;) {
        if (*p == '.') {
            p++;
            char buf[64];
            size_t i = 0;
            while (*p && (isalnum((unsigned char)*p) || *p == '-' || *p == '_') && i < sizeof(buf) - 1) {
                buf[i++] = *p++;
            }
            buf[i] = '\0';
            if (i > 0) {
                c->classes = (char **)nv_realloc(c->classes,
                                                 sizeof(char *) * (size_t)c->class_count,
                                                 sizeof(char *) * (size_t)(c->class_count + 1));
                c->classes[c->class_count++] = nv_html_strdup(buf);
                any = true;
            }
        } else if (*p == '#') {
            p++;
            char buf[64];
            size_t i = 0;
            while (*p && (isalnum((unsigned char)*p) || *p == '-' || *p == '_') && i < sizeof(buf) - 1) {
                buf[i++] = *p++;
            }
            buf[i] = '\0';
            if (i > 0) {
                if (c->id) nv_free(c->id, strlen(c->id) + 1);
                c->id = nv_html_strdup(buf);
                any = true;
            }
        } else if (*p == ':') {
            p++;
            char buf[32];
            size_t i = 0;
            while (*p && (isalnum((unsigned char)*p) || *p == '-') && i < sizeof(buf) - 1) {
                buf[i++] = (char)tolower((unsigned char)*p);
                p++;
            }
            buf[i] = '\0';
            if (nv_html_streq(buf, "hover")) {
                c->hover = true;
                any = true;
            }
        } else {
            break;
        }
    }
    (void)any;
    return p;
}

static const char *parse_selector(const char *p, nv_css_selector *sel) {
    sel->count = 0;
    sel->specificity = 0;
    for (;;) {
        p = skip_css_ws_comments(p);
        if (*p == ',' || *p == '{' || !*p) break;
        if (sel->count >= 4) {
            while (*p && *p != ',' && *p != '{') p++;
            break;
        }
        if (*p == '>') {
            p++;
            continue;
        }
        nv_css_compound *c = &sel->parts[sel->count];
        const char *before = p;
        p = parse_compound(p, c);
        if (p == before) {
            p++;
            continue;
        }
        if (c->id) sel->specificity += 100;
        sel->specificity += c->class_count * 10;
        if (c->hover) sel->specificity += 10;
        if (c->tag) sel->specificity += 1;
        sel->count++;
    }
    return p;
}

static const char *parse_css_rules(const char *p, nv_html *doc) {
    for (;;) {
        p = skip_css_ws_comments(p);
        if (!*p) break;
        if (*p == '@') {
            if (strncmp(p, "@media", 6) == 0) {
                const char *brace = strchr(p, '{');
                if (!brace) break;
                int depth = 0;
                const char *q = brace;
                do {
                    if (*q == '{') depth++;
                    else if (*q == '}') depth--;
                    q++;
                } while (*q && depth > 0);
                p = q;
                continue;
            }
            const char *e = strchr(p, ';');
            const char *b = strchr(p, '{');
            if (b && (!e || b < e)) {
                int depth = 0;
                const char *q = b;
                do {
                    if (*q == '{') depth++;
                    else if (*q == '}') depth--;
                    q++;
                } while (*q && depth > 0);
                p = q;
            } else {
                p = e ? e + 1 : p + strlen(p);
            }
            continue;
        }

        nv_css_selector sels[16];
        int sel_count = 0;
        const char *rule_start = p;
        while (*p && *p != '{' && sel_count < 16) {
            p = skip_css_ws_comments(p);
            if (*p == '{' || !*p) break;
            const char *before = p;
            p = parse_selector(p, &sels[sel_count]);
            if (p == before) p++;
            else if (sels[sel_count].count > 0) sel_count++;
            p = skip_css_ws_comments(p);
            if (*p == ',') p++;
        }
        if (*p != '{') {
            if (!*p) break;
            const char *e = strchr(p, ';');
            p = e ? e + 1 : p + strlen(p);
            (void)rule_start;
            continue;
        }
        p++;

        nv_css_decl *decls = NULL;
        nv_css_decl *tail = NULL;
        for (;;) {
            p = skip_css_ws_comments(p);
            if (!*p) break;
            if (*p == '}') {
                p++;
                break;
            }
            char prop[64];
            size_t pi = 0;
            while (*p && *p != ':' && *p != '}' && *p != ';' && pi < sizeof(prop) - 1) {
                if (!is_space(*p)) prop[pi++] = (char)tolower((unsigned char)*p);
                p++;
            }
            prop[pi] = '\0';
            if (*p != ':') {
                if (*p == ';') {
                    p++;
                    continue;
                }
                if (*p == '}') {
                    p++;
                    break;
                }
                p++;
                continue;
            }
            p++;
            char val[256];
            size_t vi = 0;
            int braces = 0;
            while (*p && vi < sizeof(val) - 1) {
                if (*p == '{') braces++;
                if (*p == '}') {
                    if (braces == 0) break;
                    braces--;
                }
                if (*p == ';' && braces == 0) break;
                val[vi++] = *p++;
            }
            if (*p == ';') p++;
            while (vi > 0 && is_space(val[vi - 1])) vi--;
            val[vi] = '\0';
            if (pi > 0 && vi > 0) {
                nv_css_decl *d = (nv_css_decl *)nv_calloc(1, sizeof(nv_css_decl));
                d->prop = nv_html_strdup(prop);
                d->value = nv_html_strdup(val);
                if (tail) tail->next = d;
                else decls = d;
                tail = d;
            }
        }

        if (decls && sel_count > 0) {
            nv_css_rule *rule = (nv_css_rule *)nv_calloc(1, sizeof(nv_css_rule));
            rule->sels = (nv_css_selector *)nv_calloc((size_t)sel_count, sizeof(nv_css_selector));
            memcpy(rule->sels, sels, sizeof(nv_css_selector) * (size_t)sel_count);
            rule->sel_count = sel_count;
            rule->decls = decls;
            rule->order = doc->order_counter++;
            rule->next = doc->rules;
            doc->rules = rule;
            memset(sels, 0, sizeof(sels));
        } else {
            free_decls(decls);
            for (int i = 0; i < sel_count; i++) {
                for (int j = 0; j < sels[i].count; j++) free_compound(&sels[i].parts[j]);
            }
        }
    }
    return p;
}

static bool class_in_list(const char *list, const char *cls) {
    if (!list) return false;
    size_t cl = strlen(cls);
    const char *p = list;
    while (*p) {
        while (*p && is_space(*p)) p++;
        const char *s = p;
        while (*p && !is_space(*p)) p++;
        if ((size_t)(p - s) == cl && strncmp(s, cls, cl) == 0) return true;
    }
    return false;
}

static bool match_compound(const nv_html_node *node, const nv_css_compound *c) {
    if (node->type != NV_HTML_ELEMENT) return false;
    if (c->tag && !nv_html_streq_ci(node->tag, c->tag)) return false;
    if (c->id) {
        const char *id = nv_html_get_attr(node, "id");
        if (!id || !nv_html_streq(id, c->id)) return false;
    }
    for (int i = 0; i < c->class_count; i++) {
        const char *cls = nv_html_get_attr(node, "class");
        if (!class_in_list(cls, c->classes[i])) return false;
    }
    if (c->hover && !node->hovered) return false;
    return true;
}

static bool match_selector(const nv_html_node *node, const nv_css_selector *sel) {
    if (sel->count == 0) return false;
    if (!match_compound(node, &sel->parts[sel->count - 1])) return false;
    const nv_html_node *anc = node->parent;
    for (int i = sel->count - 2; i >= 0; i--) {
        bool found = false;
        while (anc) {
            if (match_compound(anc, &sel->parts[i])) {
                found = true;
                anc = anc->parent;
                break;
            }
            anc = anc->parent;
        }
        if (!found) return false;
    }
    return true;
}

typedef struct matched_decl {
    nv_css_decl *decl;
    int spec;
    int order;
} matched_decl;

static int cmp_matched(const void *a, const void *b) {
    const matched_decl *ma = (const matched_decl *)a;
    const matched_decl *mb = (const matched_decl *)b;
    if (ma->spec != mb->spec) return ma->spec - mb->spec;
    return ma->order - mb->order;
}

static void compute_node_style(nv_html *doc, nv_html_node *node, const nv_html_style *parent_style) {
    if (node->type == NV_HTML_TEXT) {
        return;
    }
    nv_html_apply_default_style(node);

    nv_html_style inherited;
    nv_html_style_init(&inherited);
    if (parent_style) {
        inherited.color = parent_style->color;
        inherited.font_size = parent_style->font_size;
        inherited.line_height = parent_style->line_height;
        inherited.text_align = parent_style->text_align;
        inherited.bold = parent_style->bold;
    }
    node->style.color = inherited.color;
    node->style.font_size = inherited.font_size;
    node->style.line_height = inherited.line_height;
    node->style.text_align = inherited.text_align;
    node->style.bold = inherited.bold;

    nv_html_apply_default_style(node);

    float em = node->style.font_size;
    float pct_w = 0;
    float pct_h = 0;
    (void)pct_w;
    (void)pct_h;

    matched_decl matched[128];
    int count = 0;
    for (nv_css_rule *r = doc->rules; r; r = r->next) {
        for (int i = 0; i < r->sel_count && count < 128; i++) {
            if (match_selector(node, &r->sels[i])) {
                for (nv_css_decl *d = r->decls; d && count < 128; d = d->next) {
                    matched[count].decl = d;
                    matched[count].spec = r->sels[i].specificity;
                    matched[count].order = r->order;
                    count++;
                }
                break;
            }
        }
    }
    qsort(matched, (size_t)count, sizeof(matched_decl), cmp_matched);

    float base_w = node->parent ? node->parent->content.w : 800;
    float base_h = node->parent ? node->parent->content.h : 600;
    if (!node->parent) {
        base_w = doc->width > 0 ? doc->width : 800;
        base_h = doc->height > 0 ? doc->height : 600;
    }

    for (int i = 0; i < count; i++) {
        apply_decl(&node->style, matched[i].decl->prop, matched[i].decl->value, em, base_w, base_h);
    }

    const char *inline_style = nv_html_get_attr(node, "style");
    if (inline_style && *inline_style) {
        char buf[512];
        strncpy(buf, inline_style, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';
        char *p = buf;
        while (p && *p) {
            char *colon = strchr(p, ';');
            if (colon) *colon = '\0';
            char *semi = colon ? colon + 1 : NULL;
            char *colon2 = strchr(p, ':');
            if (colon2) {
                *colon2 = '\0';
                char *prop = p;
                char *val = colon2 + 1;
                while (*prop && is_space((unsigned char)*prop)) prop++;
                while (*val && is_space((unsigned char)*val)) val++;
                char *endp = prop + strlen(prop);
                while (endp > prop && is_space((unsigned char)endp[-1])) *--endp = '\0';
                char *endv = val + strlen(val);
                while (endv > val && is_space((unsigned char)endv[-1])) *--endv = '\0';
                if (*prop && *val) apply_decl(&node->style, prop, val, em, base_w, base_h);
            }
            p = semi;
        }
    }

    node->style.line_height = node->style.line_height;
    node->content.x = 0;
    node->content.y = 0;
    node->content.w = 0;
    node->content.h = 0;
    node->rect = nv_rect_make(0, 0, 0, 0);

    for (nv_html_node *c = node->first_child; c; c = c->next) {
        compute_node_style(doc, c, &node->style);
    }
}

void nv_html_compute_styles(nv_html *doc) {
    if (!doc->root) return;
    compute_node_style(doc, doc->root, NULL);
}

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) {
        fclose(f);
        return NULL;
    }
    char *buf = (char *)nv_alloc((size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    buf[rd] = '\0';
    fclose(f);
    return buf;
}

nv_html *nv_html_parse(const char *html, const char *css) {
    if (!html) return NULL;
    nv_html *doc = (nv_html *)nv_calloc(1, sizeof(nv_html));
    if (!doc) return NULL;
    doc->width = 800;
    doc->height = 600;

    nv_html_node *root = node_new(NV_HTML_ELEMENT, "root");
    if (!root) {
        set_error(doc, "out of memory creating root node");
        return doc;
    }
    doc->root = root;

    const char *p = html;
    while (*p && is_space(*p)) p++;
    p = parse_html_nodes(doc, p, root, 0);
    if (!root->first_child) {
        set_error(doc, "no elements parsed from html");
    }

    if (root->first_child && !root->first_child->next &&
        root->first_child->type == NV_HTML_ELEMENT &&
        nv_html_streq_ci(root->first_child->tag, "html")) {
        nv_html_node *html_node = root->first_child;
        root->first_child = NULL;
        root->last_child = NULL;
        nv_html_node *c = html_node->first_child;
        while (c) {
            nv_html_node *next = c->next;
            c->next = NULL;
            node_append(root, c);
            c = next;
        }
        html_node->first_child = NULL;
        html_node->last_child = NULL;
        node_free(html_node);
    }

    if (css && *css) {
        parse_css_rules(css, doc);
    }

    nv_html_compute_styles(doc);
    return doc;
}

nv_html *nv_html_load(const char *html_path, const char *css_path) {
    char *html = read_file(html_path);
    if (!html) return NULL;
    char *css = css_path ? read_file(css_path) : NULL;
    nv_html *doc = nv_html_parse(html, css);
    if (html) nv_free(html, strlen(html) + 1);
    if (css) nv_free(css, strlen(css) + 1);
    return doc;
}

static void free_rules(nv_css_rule *r) {
    while (r) {
        nv_css_rule *n = r->next;
        for (int i = 0; i < r->sel_count; i++) {
            for (int j = 0; j < r->sels[i].count; j++) free_compound(&r->sels[i].parts[j]);
        }
        if (r->sels) nv_free(r->sels, sizeof(nv_css_selector) * (size_t)r->sel_count);
        free_decls(r->decls);
        nv_free(r, sizeof(nv_css_rule));
        r = n;
    }
}

void nv_html_destroy(nv_html *doc) {
    if (!doc) return;
    node_free(doc->root);
    free_rules(doc->rules);
    for (int i = 0; i < 64; i++) {
        if (doc->font_cache[i]) nv_font_destroy(doc->font_cache[i]);
    }
    if (doc->default_font) nv_font_destroy(doc->default_font);
    if (doc->font_path) nv_free(doc->font_path, strlen(doc->font_path) + 1);
    if (doc->action) nv_free(doc->action, strlen(doc->action) + 1);
    if (doc->pending_action) nv_free(doc->pending_action, strlen(doc->pending_action) + 1);
    if (doc->error) nv_free(doc->error, strlen(doc->error) + 1);
    nv_free(doc, sizeof(nv_html));
}

void nv_html_set_font(nv_html *doc, const char *ttf_path) {
    if (!doc) return;
    if (doc->font_path) {
        nv_free(doc->font_path, strlen(doc->font_path) + 1);
        doc->font_path = NULL;
    }
    for (int i = 0; i < 64; i++) {
        if (doc->font_cache[i]) {
            nv_font_destroy(doc->font_cache[i]);
            doc->font_cache[i] = NULL;
        }
    }
    if (doc->default_font) {
        nv_font_destroy(doc->default_font);
        doc->default_font = NULL;
    }
    if (ttf_path) doc->font_path = nv_html_strdup(ttf_path);
}

nv_font *nv_html_font(nv_html *doc, float pixel_size) {
    if (!doc) return NULL;
    int idx = (int)(pixel_size + 0.5f);
    if (idx < 6) idx = 6;
    if (idx > 63) idx = 63;
    if (!doc->font_cache[idx]) {
        if (doc->font_path) {
            doc->font_cache[idx] = nv_font_load(doc->font_path, (float)idx);
        } else {
            doc->font_cache[idx] = nv_font_default((float)idx);
        }
    }
    return doc->font_cache[idx];
}

nv_html_node *nv_html_root(const nv_html *doc) {
    return doc ? doc->root : NULL;
}

nv_html_node *nv_html_find(const nv_html *doc, const char *id) {
    if (!doc || !doc->root || !id) return NULL;
    nv_html_node *stack[256];
    int sp = 0;
    stack[sp++] = doc->root;
    while (sp > 0) {
        nv_html_node *n = stack[--sp];
        if (n->type == NV_HTML_ELEMENT) {
            const char *nid = nv_html_get_attr(n, "id");
            if (nid && nv_html_streq(nid, id)) return n;
        }
        for (nv_html_node *c = n->first_child; c && sp < 256; c = c->next) {
            stack[sp++] = c;
        }
    }
    return NULL;
}

const char *nv_html_tag(const nv_html_node *node) {
    return node ? node->tag : NULL;
}

const char *nv_html_get_text(const nv_html_node *node) {
    if (!node || node->type != NV_HTML_ELEMENT) return NULL;
    static char buf[4096];
    size_t oi = 0;
    buf[0] = '\0';
    for (nv_html_node *c = node->first_child; c; c = c->next) {
        if (c->type == NV_HTML_TEXT && c->text) {
            size_t n = strlen(c->text);
            if (oi + n < sizeof(buf) - 1) {
                memcpy(buf + oi, c->text, n);
                oi += n;
                buf[oi] = '\0';
            }
        }
    }
    return oi > 0 ? buf : "";
}

void nv_html_set_text(nv_html *doc, const char *id, const char *text) {
    nv_html_node *n = nv_html_find(doc, id);
    if (!n || !text) return;
    node_free_children(n);
    nv_html_node *tn = node_new(NV_HTML_TEXT, NULL);
    tn->text = nv_html_strdup(text);
    node_append(n, tn);
    doc->dirty_layout = true;
}

void nv_html_set_class(nv_html *doc, const char *id, const char *classes) {
    nv_html_node *n = nv_html_find(doc, id);
    if (!n) return;
    attr_set(n, "class", classes ? classes : "");
    nv_html_compute_styles(doc);
    doc->dirty_layout = true;
}

nv_rect nv_html_rect(const nv_html_node *node) {
    if (!node) return nv_rect_make(0, 0, 0, 0);
    return node->rect;
}

nv_color nv_html_color(const nv_html_node *node) {
    if (!node) return 0;
    return node->style.color;
}

float nv_html_font_size(const nv_html_node *node) {
    if (!node) return 0;
    return node->style.font_size;
}

bool nv_html_visible(const nv_html_node *node) {
    if (!node) return false;
    return node->style.display != NV_HTML_DISPLAY_NONE;
}

const char *nv_html_error(const nv_html *doc) {
    return doc ? doc->error : NULL;
}
