#include "neutrino/nv_platform.h"
#include "neutrino/nv_render.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>

#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/time.h>
#include <time.h>
#include <stdint.h>

#if NV_ENABLE_X11_SHM
#include <X11/extensions/XShm.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#endif

#define NV_X11_MAX_WINDOWS NV_MAX_WINDOWS

typedef struct nv_x11_window {
    Window handle;
    GC gc;
    XImage *image;
    uint32_t *pixels;
    int width;
    int height;
    int depth;
    bool resizable;
    bool visible;
    bool mapped;
    bool invalidate;
#if NV_ENABLE_X11_SHM
    XShmSegmentInfo shm;
    bool use_shm;
#endif
} nv_x11_window;

struct nv_platform {
    Display *display;
    int screen;
    Visual *visual;
    int default_depth;
    Atom wm_delete;
    Atom wm_protocols;
    double time_base;
    nv_x11_window windows[NV_X11_MAX_WINDOWS];
    int window_count;
    const nv_config *config;
    bool shm_available;
};

static nv_key keysym_to_key(KeySym ks) {
    if (ks >= XK_a && ks <= XK_z) return (nv_key)(NV_KEY_A + (ks - XK_a));
    if (ks >= XK_A && ks <= XK_Z) return (nv_key)(NV_KEY_A + (ks - XK_A));
    if (ks >= XK_0 && ks <= XK_9) return (nv_key)(NV_KEY_0 + (ks - XK_0));
    switch (ks) {
        case XK_F1: return NV_KEY_F1;
        case XK_F2: return NV_KEY_F2;
        case XK_F3: return NV_KEY_F3;
        case XK_F4: return NV_KEY_F4;
        case XK_F5: return NV_KEY_F5;
        case XK_F6: return NV_KEY_F6;
        case XK_F7: return NV_KEY_F7;
        case XK_F8: return NV_KEY_F8;
        case XK_F9: return NV_KEY_F9;
        case XK_F10: return NV_KEY_F10;
        case XK_F11: return NV_KEY_F11;
        case XK_F12: return NV_KEY_F12;
        case XK_Escape: return NV_KEY_ESCAPE;
        case XK_Return: return NV_KEY_ENTER;
        case XK_Tab: return NV_KEY_TAB;
        case XK_BackSpace: return NV_KEY_BACKSPACE;
        case XK_Delete: return NV_KEY_DELETE;
        case XK_Left: return NV_KEY_LEFT;
        case XK_Right: return NV_KEY_RIGHT;
        case XK_Up: return NV_KEY_UP;
        case XK_Down: return NV_KEY_DOWN;
        case XK_Home: return NV_KEY_HOME;
        case XK_End: return NV_KEY_END;
        case XK_Page_Up: return NV_KEY_PAGE_UP;
        case XK_Page_Down: return NV_KEY_PAGE_DOWN;
        case XK_Insert: return NV_KEY_INSERT;
        case XK_Shift_L: case XK_Shift_R: return NV_KEY_SHIFT;
        case XK_Control_L: case XK_Control_R: return NV_KEY_CTRL;
        case XK_Alt_L: case XK_Alt_R: return NV_KEY_ALT;
        case XK_Super_L: case XK_Super_R: return NV_KEY_SUPER;
        case XK_space: return NV_KEY_SPACE;
        case XK_minus: return NV_KEY_MINUS;
        case XK_equal: return NV_KEY_EQUAL;
        case XK_bracketleft: return NV_KEY_LEFT_BRACKET;
        case XK_bracketright: return NV_KEY_RIGHT_BRACKET;
        case XK_semicolon: return NV_KEY_SEMICOLON;
        case XK_apostrophe: return NV_KEY_APOSTROPHE;
        case XK_comma: return NV_KEY_COMMA;
        case XK_period: return NV_KEY_PERIOD;
        case XK_slash: return NV_KEY_SLASH;
        case XK_backslash: return NV_KEY_BACKSLASH;
        case XK_grave: return NV_KEY_GRAVE;
        default: return NV_KEY_UNKNOWN;
    }
}

static int button_to_index(unsigned int button) {
    switch (button) {
        case 1: return NV_MOUSE_LEFT;
        case 2: return NV_MOUSE_MIDDLE;
        case 3: return NV_MOUSE_RIGHT;
        default: return -1;
    }
}

static int find_window_index(nv_platform *p, Window handle) {
    int i;
    for (i = 0; i < p->window_count; i++) {
        if (p->windows[i].handle == handle) return i;
    }
    return -1;
}

static void window_free_image(nv_platform *p, nv_x11_window *w) {
#if NV_ENABLE_X11_SHM
    if (w->use_shm) {
        if (w->image) {
            XShmDetach(p->display, &w->shm);
            w->image->data = NULL;
            XDestroyImage(w->image);
            w->image = NULL;
        }
        if (w->shm.shmaddr) {
            shmdt(w->shm.shmaddr);
            w->shm.shmaddr = NULL;
        }
        if (w->shm.shmid >= 0) {
            shmctl(w->shm.shmid, IPC_RMID, NULL);
            w->shm.shmid = -1;
        }
        w->use_shm = false;
        w->pixels = NULL;
        return;
    }
#endif
    if (w->image) {
        w->image->data = NULL;
        XDestroyImage(w->image);
        w->image = NULL;
    }
    if (w->pixels) {
        free(w->pixels);
        w->pixels = NULL;
    }
}

static bool window_alloc_image(nv_platform *p, nv_x11_window *w, int width, int height) {
    window_free_image(p, w);
    size_t bytes = (size_t)width * (size_t)height * 4;
#if NV_ENABLE_X11_SHM
    if (p->shm_available) {
        XImage *img = XShmCreateImage(p->display, p->visual, (unsigned)p->default_depth, ZPixmap, NULL, &w->shm, (unsigned)width, (unsigned)height);
        if (img) {
            w->shm.shmid = shmget(IPC_PRIVATE, bytes, IPC_CREAT | 0600);
            if (w->shm.shmid >= 0) {
                void *addr = shmat(w->shm.shmid, NULL, 0);
                if (addr != (void *)-1) {
                    w->shm.shmaddr = (char *)addr;
                    w->shm.readOnly = False;
                    img->data = (char *)addr;
                    if (XShmAttach(p->display, &w->shm)) {
                        XSync(p->display, False);
                        w->image = img;
                        w->pixels = (uint32_t *)addr;
                        w->use_shm = true;
                        w->width = width;
                        w->height = height;
                        w->invalidate = true;
                        return true;
                    }
                    shmdt(addr);
                    w->shm.shmaddr = NULL;
                }
                shmctl(w->shm.shmid, IPC_RMID, NULL);
                w->shm.shmid = -1;
            }
            img->data = NULL;
            XDestroyImage(img);
        }
    }
#endif
    char *data = (char *)malloc(bytes);
    if (!data) return false;
    XImage *img = XCreateImage(p->display, p->visual, (unsigned)p->default_depth, ZPixmap, 0, data, (unsigned)width, (unsigned)height, 32, width * 4);
    if (!img) {
        free(data);
        return false;
    }
    img->byte_order = LSBFirst;
    img->bitmap_bit_order = LSBFirst;
    w->image = img;
    w->pixels = (uint32_t *)data;
#if NV_ENABLE_X11_SHM
    w->use_shm = false;
#endif
    w->width = width;
    w->height = height;
    w->invalidate = true;
    return true;
}

nv_platform *nv_platform_create(const nv_config *config) {
    Display *display = XOpenDisplay(NULL);
    if (!display) {
        nv_log_error("failed to open X display");
        return NULL;
    }
    nv_platform *p = (nv_platform *)calloc(1, sizeof(nv_platform));
    if (!p) {
        XCloseDisplay(display);
        return NULL;
    }
    p->display = display;
    p->screen = DefaultScreen(display);
    p->visual = DefaultVisual(display, p->screen);
    p->default_depth = DefaultDepth(display, p->screen);
    p->wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", False);
    p->wm_protocols = XInternAtom(display, "WM_PROTOCOLS", False);
    p->config = config;
    p->time_base = 0.0;
#if NV_ENABLE_X11_SHM
    {
        int ev = 0, err = 0;
        Bool shared_pixmaps = False;
        p->shm_available = false;
        if (XShmQueryExtension(display) && p->visual->class != StaticGray) {
            if (XShmQueryVersion(display, &ev, &err, &shared_pixmaps)) {
                p->shm_available = true;
            }
        }
    }
#endif
    nv_log_debug("platform x11 created depth=%d", p->default_depth);
    return p;
}

void nv_platform_destroy(nv_platform *p) {
    int i;
    if (!p) return;
    for (i = 0; i < p->window_count; i++) {
        nv_x11_window *w = &p->windows[i];
        window_free_image(p, w);
        if (w->gc) XFreeGC(p->display, w->gc);
        if (w->handle) XDestroyWindow(p->display, w->handle);
    }
    XCloseDisplay(p->display);
    free(p);
}

const char *nv_platform_name(const nv_platform *p) {
    (void)p;
    return "x11";
}

nv_window *nv_window_create(nv_platform *p, const nv_window_desc *desc) {
    if (p->window_count >= NV_X11_MAX_WINDOWS) {
        nv_log_error("window limit reached");
        return NULL;
    }
    int x = desc->x;
    int y = desc->y;
    int width = desc->width > 0 ? desc->width : 640;
    int height = desc->height > 0 ? desc->height : 480;

    XSetWindowAttributes attrs;
    memset(&attrs, 0, sizeof(attrs));
    attrs.background_pixel = BlackPixel(p->display, p->screen);
    attrs.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask |
                       PointerMotionMask | StructureNotifyMask | FocusChangeMask | EnterWindowMask | LeaveWindowMask;

    Window handle = XCreateWindow(p->display, RootWindow(p->display, p->screen),
                                  x, y, (unsigned)width, (unsigned)height, 0,
                                  p->default_depth, InputOutput, p->visual,
                                  CWBackPixel | CWEventMask, &attrs);
    if (!handle) {
        nv_log_error("XCreateWindow failed");
        return NULL;
    }

    XStoreName(p->display, handle, desc->title ? desc->title : "Neutrino");
    XSetWMProtocols(p->display, handle, &p->wm_delete, 1);

    if (!desc->resizable) {
        XSizeHints *hints = XAllocSizeHints();
        if (hints) {
            hints->flags = PMinSize | PMaxSize;
            hints->min_width = width;
            hints->min_height = height;
            hints->max_width = width;
            hints->max_height = height;
            XSetWMNormalHints(p->display, handle, hints);
            XFree(hints);
        }
    }

    nv_x11_window *w = &p->windows[p->window_count];
    memset(w, 0, sizeof(*w));
    w->handle = handle;
    w->gc = XCreateGC(p->display, handle, 0, NULL);
    w->resizable = desc->resizable;
    w->visible = desc->visible;
#if NV_ENABLE_X11_SHM
    w->shm.shmid = -1;
    w->use_shm = false;
#endif

    if (!window_alloc_image(p, w, width, height)) {
        nv_log_error("failed to allocate framebuffer");
        XFreeGC(p->display, w->gc);
        XDestroyWindow(p->display, handle);
        return NULL;
    }

    if (desc->visible) {
        XMapWindow(p->display, handle);
        w->mapped = true;
    }

    XFlush(p->display);
    p->window_count++;
    nv_log_debug("window created %dx%d", width, height);
    return (nv_window *)w;
}

void nv_window_destroy(nv_platform *p, nv_window *window) {
    nv_x11_window *w = (nv_x11_window *)window;
    int i;
    if (!w) return;
    window_free_image(p, w);
    if (w->gc) XFreeGC(p->display, w->gc);
    if (w->handle) XDestroyWindow(p->display, w->handle);
    for (i = 0; i < p->window_count; i++) {
        if (&p->windows[i] == w) {
            memmove(&p->windows[i], &p->windows[i + 1], (size_t)(p->window_count - i - 1) * sizeof(nv_x11_window));
            break;
        }
    }
    p->window_count--;
    XFlush(p->display);
}

void nv_window_show(nv_platform *p, nv_window *window) {
    nv_x11_window *w = (nv_x11_window *)window;
    if (!w->mapped) {
        XMapWindow(p->display, w->handle);
        w->mapped = true;
        XFlush(p->display);
    }
    (void)p;
}

void nv_window_hide(nv_platform *p, nv_window *window) {
    nv_x11_window *w = (nv_x11_window *)window;
    if (w->mapped) {
        XUnmapWindow(p->display, w->handle);
        w->mapped = false;
        XFlush(p->display);
    }
    (void)p;
}

void nv_window_set_title(nv_platform *p, nv_window *window, const char *title) {
    nv_x11_window *w = (nv_x11_window *)window;
    XStoreName(p->display, w->handle, title);
    (void)p;
}

void nv_window_set_size(nv_platform *p, nv_window *window, int width, int height) {
    nv_x11_window *w = (nv_x11_window *)window;
    XResizeWindow(p->display, w->handle, (unsigned)width, (unsigned)height);
    (void)p;
}

void nv_window_size(const nv_platform *p, const nv_window *window, int *width, int *height) {
    const nv_x11_window *w = (const nv_x11_window *)window;
    if (width) *width = w->width;
    if (height) *height = w->height;
    (void)p;
}

void nv_window_position(const nv_platform *p, const nv_window *window, int *x, int *y) {
    const nv_x11_window *w = (const nv_x11_window *)window;
    Window root;
    int wx = 0, wy = 0;
    unsigned int ww = 0, wh = 0, border = 0, depth = 0;
    XGetGeometry(p->display, w->handle, &root, &wx, &wy, &ww, &wh, &border, &depth);
    XTranslateCoordinates(p->display, w->handle, RootWindow(p->display, p->screen), 0, 0, &wx, &wy, &root);
    if (x) *x = wx;
    if (y) *y = wy;
}

void *nv_window_native_handle(nv_window *window) {
    return (void *)(uintptr_t)((nv_x11_window *)window)->handle;
}

uint32_t *nv_window_framebuffer(nv_window *window, int *pitch_bytes) {
    nv_x11_window *w = (nv_x11_window *)window;
    if (pitch_bytes) *pitch_bytes = w->width * 4;
    return w->pixels;
}

void nv_window_invalidate(nv_window *window) {
    ((nv_x11_window *)window)->invalidate = true;
}

void nv_window_present(nv_platform *p, nv_window *window) {
    nv_x11_window *w = (nv_x11_window *)window;
    if (!w->image || !w->mapped) return;
    int width = w->width;
    int height = w->height;
    if (width <= 0 || height <= 0) return;
#if NV_ENABLE_X11_SHM
    if (w->use_shm) {
        XShmPutImage(p->display, w->handle, w->gc, w->image, 0, 0, 0, 0, (unsigned)width, (unsigned)height, False);
        XSync(p->display, False);
    } else
#endif
    {
        XPutImage(p->display, w->handle, w->gc, w->image, 0, 0, 0, 0, (unsigned)width, (unsigned)height);
        XFlush(p->display);
    }
    w->invalidate = false;
}

bool nv_platform_poll(nv_platform *p, nv_event_queue *queue) {
    bool handled = false;
    while (XPending(p->display) > 0) {
        XEvent ev;
        XNextEvent(p->display, &ev);
        nv_event out;
        memset(&out, 0, sizeof(out));
        int idx = -1;

        switch (ev.type) {
            case Expose: {
                idx = find_window_index(p, ev.xexpose.window);
                if (idx >= 0) p->windows[idx].invalidate = true;
                out.type = NV_EVENT_WINDOW_EXPOSE;
                out.window = idx;
                break;
            }
            case ConfigureNotify: {
                nv_x11_window *w = NULL;
                int i;
                for (i = 0; i < p->window_count; i++) {
                    if (p->windows[i].handle == ev.xconfigure.window) { w = &p->windows[i]; idx = i; break; }
                }
                if (w && (w->width != ev.xconfigure.width || w->height != ev.xconfigure.height)) {
                    window_alloc_image(p, w, ev.xconfigure.width, ev.xconfigure.height);
                    out.type = NV_EVENT_WINDOW_RESIZE;
                    out.window = idx;
                    out.data.resize.width = w->width;
                    out.data.resize.height = w->height;
                } else {
                    continue;
                }
                break;
            }
            case ClientMessage: {
                idx = find_window_index(p, ev.xclient.window);
                if ((Atom)ev.xclient.data.l[0] == p->wm_delete) {
                    out.type = NV_EVENT_WINDOW_CLOSE;
                    out.window = idx;
                } else {
                    continue;
                }
                break;
            }
            case KeyPress: {
                idx = find_window_index(p, ev.xkey.window);
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                out.type = NV_EVENT_KEY_DOWN;
                out.window = idx;
                out.data.key.key = keysym_to_key(ks);
                out.data.key.repeat = false;
                char buf[32];
                int len = XLookupString(&ev.xkey, buf, sizeof(buf) - 1, NULL, NULL);
                if (len > 0 && (unsigned char)buf[0] >= 32) {
                    nv_event text_ev;
                    memset(&text_ev, 0, sizeof(text_ev));
                    text_ev.type = NV_EVENT_TEXT;
                    text_ev.window = idx;
                    text_ev.data.text.length = len < 31 ? len : 31;
                    memcpy(text_ev.data.text.text, buf, (size_t)text_ev.data.text.length);
                    nv_event_queue_push(queue, &text_ev);
                }
                break;
            }
            case KeyRelease: {
                idx = find_window_index(p, ev.xkey.window);
                KeySym ks = XLookupKeysym(&ev.xkey, 0);
                out.type = NV_EVENT_KEY_UP;
                out.window = idx;
                out.data.key.key = keysym_to_key(ks);
                break;
            }
            case ButtonPress: {
                idx = find_window_index(p, ev.xbutton.window);
                if (ev.xbutton.button == 4 || ev.xbutton.button == 5) {
                    out.type = NV_EVENT_MOUSE_WHEEL;
                    out.window = idx;
                    out.data.wheel.dx = 0.0f;
                    out.data.wheel.dy = ev.xbutton.button == 4 ? 1.0f : -1.0f;
                } else {
                    int b = button_to_index(ev.xbutton.button);
                    if (b < 0) continue;
                    out.type = NV_EVENT_MOUSE_DOWN;
                    out.window = idx;
                    out.data.mouse.button = b;
                    out.data.mouse.x = ev.xbutton.x;
                    out.data.mouse.y = ev.xbutton.y;
                }
                break;
            }
            case ButtonRelease: {
                idx = find_window_index(p, ev.xbutton.window);
                if (ev.xbutton.button == 4 || ev.xbutton.button == 5) {
                    continue;
                }
                int b = button_to_index(ev.xbutton.button);
                if (b < 0) continue;
                out.type = NV_EVENT_MOUSE_UP;
                out.window = idx;
                out.data.mouse.button = b;
                out.data.mouse.x = ev.xbutton.x;
                out.data.mouse.y = ev.xbutton.y;
                break;
            }
            case MotionNotify: {
                idx = find_window_index(p, ev.xmotion.window);
                out.type = NV_EVENT_MOUSE_MOVE;
                out.window = idx;
                out.data.motion.x = ev.xmotion.x;
                out.data.motion.y = ev.xmotion.y;
                out.data.motion.dx = 0;
                out.data.motion.dy = 0;
                break;
            }
            case FocusIn: {
                idx = find_window_index(p, ev.xfocus.window);
                out.type = NV_EVENT_WINDOW_FOCUS;
                out.window = idx;
                break;
            }
            case FocusOut: {
                idx = find_window_index(p, ev.xfocus.window);
                out.type = NV_EVENT_WINDOW_BLUR;
                out.window = idx;
                break;
            }
            default:
                continue;
        }

        nv_event_queue_push(queue, &out);
        handled = true;
    }
    return handled;
}

void nv_platform_wait(nv_platform *p, float seconds) {
    if (seconds <= 0.0f) return;
    int fd = ConnectionNumber(p->display);
    struct timeval tv;
    tv.tv_sec = (time_t)seconds;
    tv.tv_usec = (suseconds_t)((seconds - (float)tv.tv_sec) * 1e6f);
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(fd, &fds);
    select(fd + 1, &fds, NULL, NULL, &tv);
}

double nv_platform_now(nv_platform *p) {
    (void)p;
    return nv_time_seconds();
}
