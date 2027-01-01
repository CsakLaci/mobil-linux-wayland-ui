#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <linux/input-event-codes.h>
#include <wayland-client.h>
#include <wayland-cursor.h>
#include "xdg-shell-client-protocol.h"
#include "font.h"
#include "sysinfo.h"
#include "gfx.h"
#include "calc.h"
#include "lock.h"

struct MobilApp {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct xdg_wm_base *wm_base;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_touch *touch;
    struct wl_surface *surface;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *xdg_toplevel;
    struct wl_cursor_theme *cursor_theme;
    struct wl_surface *cursor_surface;

    int szelesseg, magassag, mutato_x, mutato_y;
    int nezet, fut, zarolva, net_allapot;
    char net_eredmeny[48];
    struct Szamologep calc;
};

static void kepernyo_ujrarajzolasa(struct MobilApp *app);

static int lekerdez_rendszeradatok(char *ram_sor, size_t ram_m, char *up_sor, size_t up_m) {
    long ossz = 0, szab = 0;
    FILE *f = fopen("/proc/meminfo", "r");
    if (f) {
        char k[64]; long v;
        while (fscanf(f, "%63s %ld kB", k, &v) == 2) {
            if (!strcmp(k, "MemTotal:")) ossz = v;
            else if (!strcmp(k, "MemAvailable:")) { szab = v; break; }
        }
        fclose(f);
    }
    int szaz = ossz > 0 ? (int)(((ossz - szab) * 100) / ossz) : 0;
    snprintf(ram_sor, ram_m, "RAM: %ld / %ld MB (%d%%)", (ossz - szab) / 1024, ossz / 1024, szaz);
    double mp = 0;
    FILE *fu = fopen("/proc/uptime", "r");
    if (fu) { if (fscanf(fu, "%lf", &mp) != 1) mp = 0; fclose(fu); }
    snprintf(up_sor, up_m, "FUTASI IDO: %02d:%02d", (int)mp / 60, (int)mp % 60);
    return szaz;
}

static void kattintas_kezelese(struct MobilApp *app, int x, int y) {
    if (app->zarolva) {
        if (lock_kattintas(x, y, app->szelesseg, app->magassag)) {
            app->zarolva = 0;
            kepernyo_ujrarajzolasa(app);
        }
        return;
    }
    int sav = app->magassag / 14, dokk = app->magassag / 6;
    if (y >= app->magassag - dokk) { app->nezet = 0; kepernyo_ujrarajzolasa(app); return; }

    int g_szel = (app->szelesseg - 60) / 2;
    if (app->nezet == 0) {
        int g_mag = (app->magassag - sav - dokk - 60) / 3;
        for (int s = 0; s < 3; s++) {
            int sy = sav + 15 + s * (g_mag + 15);
            if (y >= sy && y < sy + g_mag) {
                int cs = (x >= 20 && x < 20 + g_szel) ? s * 2 + 1 : ((x >= 40 + g_szel && x < 40 + 2 * g_szel) ? s * 2 + 2 : 0);
                if (cs == 1 && fork() == 0) { execl("/usr/bin/weston-terminal", "weston-terminal", NULL); exit(1); }
                else if (cs > 1) { app->nezet = cs - 1; kepernyo_ujrarajzolasa(app); }
            }
        }
    } else if (app->nezet == 2 && x >= 30 && x < app->szelesseg - 30 && y >= sav + 175 && y < sav + 240) {
        app->net_allapot = tesztel_halozat(app->net_eredmeny, sizeof(app->net_eredmeny));
        kepernyo_ujrarajzolasa(app);
    } else if (app->nezet == 3) {
        int gy = sav + 90;
        if (y >= gy && y < gy + 100) {
            if (x >= 20 && x < 20 + g_szel) rendszer_energia(1);
            else if (x >= 40 + g_szel && x < 40 + 2 * g_szel) rendszer_energia(0);
        } else if (y >= gy + 120 && y < gy + 200 && x >= 20 && x < app->szelesseg - 20) {
            app->zarolva = 1; app->nezet = 0; kepernyo_ujrarajzolasa(app);
        }
    } else if (app->nezet == 4) {
        calc_kattintas(&app->calc, x, y, app->szelesseg, app->magassag, sav, dokk);
        kepernyo_ujrarajzolasa(app);
    }
}

static struct wl_buffer *letrehoz_es_rajzol_buffer(struct MobilApp *app) {
    int stride = app->szelesseg * 4, meret = stride * app->magassag;
    int fd = memfd_create("mobil-ui", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, meret) < 0) { if (fd >= 0) close(fd); return NULL; }
    uint32_t *px = mmap(NULL, meret, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (px == MAP_FAILED) { close(fd); return NULL; }

    if (app->zarolva) {
        lock_rajzol(px, app->szelesseg, app->magassag);
    } else {
        int sav = app->magassag / 14, dokk = app->magassag / 6;
        int g_szel = (app->szelesseg - 60) / 2, o1 = 20, o2 = 40 + g_szel;
        for (int y = 0; y < app->magassag; y++) {
            uint32_t sz = y < sav ? 0xFF090D16 : (y >= app->magassag - dokk ? 0xFF1E293B : 0xFF0F172A);
            for (int x = 0; x < app->szelesseg; x++) px[y * app->szelesseg + x] = sz;
        }
        rajzol_lekerekitett_teglalap(px, app->szelesseg, app->magassag, (app->szelesseg - 130) / 2, app->magassag - dokk + 10, 130, dokk - 20, 14, 0xFF334155);

        if (app->nezet == 0) {
            int g_mag = (app->magassag - sav - dokk - 60) / 3;
            const char *nev[6] = {"TERMINAL", "RENDSZER", "HALOZAT", "ENERGIA", "SZAMOLOGEP", "INFO"};
            uint32_t szin[6] = {0xFF2563EB, 0xFF16A34A, 0xFFD97706, 0xFFDC2626, 0xFF0891B2, 0xFF7C3AED};
            for (int i = 0; i < 6; i++) {
                int gx = (i % 2 == 0) ? o1 : o2, gy = sav + 15 + (i / 2) * (g_mag + 15);
                rajzol_lekerekitett_teglalap(px, app->szelesseg, app->magassag, gx, gy, g_szel, g_mag, 18, szin[i]);
                rajzol_szoveg(px, app->szelesseg, app->magassag, gx + 18, gy + g_mag / 2 - 8, nev[i], 0xFFFFFFFF, 2);
            }
        } else if (app->nezet == 1) {
            char r_s[64], u_s[64];
            int sz = lekerdez_rendszeradatok(r_s, sizeof(r_s), u_s, sizeof(u_s));
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 25, "RENDSZERFIGYELO", 0xFF4ADE80, 3);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 80, r_s, 0xFFFFFFFF, 2);
            rajzol_folyamatjelzo(px, app->szelesseg, app->magassag, 30, sav + 115, app->szelesseg - 60, 24, sz, 0xFF1E293B, sz > 80 ? 0xFFEF4444 : 0xFF22C55E);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 165, u_s, 0xFF94A3B8, 2);
        } else if (app->nezet == 2) {
            char if_s[64], ip_s[64];
            lekerdez_halozat(if_s, sizeof(if_s), ip_s, sizeof(ip_s));
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 25, "HALOZATI ALLAPOT", 0xFFFBBF24, 3);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 85, if_s, 0xFFFFFFFF, 2);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 125, ip_s, 0xFF38BDF8, 2);
            rajzol_lekerekitett_teglalap(px, app->szelesseg, app->magassag, 30, sav + 175, app->szelesseg - 60, 65, 14, 0xFF2563EB);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 55, sav + 199, "KAPCSOLAT TESZT", 0xFFFFFFFF, 2);
            if (app->net_eredmeny[0]) rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 260, app->net_eredmeny, app->net_allapot ? 0xFF4ADE80 : 0xFFF87171, 2);
        } else if (app->nezet == 3) {
            int gy = sav + 90;
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 25, "ENERGIA ES RENDSZER", 0xFFF87171, 3);
            rajzol_lekerekitett_teglalap(px, app->szelesseg, app->magassag, o1, gy, g_szel, 100, 16, 0xFFD97706);
            rajzol_lekerekitett_teglalap(px, app->szelesseg, app->magassag, o2, gy, g_szel, 100, 16, 0xFFDC2626);
            rajzol_szoveg(px, app->szelesseg, app->magassag, o1 + 15, gy + 42, "UJRAINDITAS", 0xFFFFFFFF, 2);
            rajzol_szoveg(px, app->szelesseg, app->magassag, o2 + 15, gy + 42, "KIKAPCSOLAS", 0xFFFFFFFF, 2);
            rajzol_lekerekitett_teglalap(px, app->szelesseg, app->magassag, o1, gy + 120, app->szelesseg - 40, 80, 16, 0xFF334155);
            rajzol_szoveg(px, app->szelesseg, app->magassag, (app->szelesseg - 11 * 18) / 2, gy + 152, "KEPERNYOZAR", 0xFF38BDF8, 2);
        } else if (app->nezet == 4) {
            calc_rajzol(&app->calc, px, app->szelesseg, app->magassag, sav, dokk);
        } else if (app->nezet == 5) {
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 25, "MOBIL LINUX 1.0", 0xFFA78BFA, 3);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 85, "CPU: ARM64 AARCH64", 0xFFFFFFFF, 2);
            rajzol_szoveg(px, app->szelesseg, app->magassag, 30, sav + 125, "UI: NATIV C WAYLAND", 0xFF94A3B8, 2);
        }

        time_t most = time(NULL); struct tm *tm = localtime(&most);
        char ora[16]; snprintf(ora, sizeof(ora), "%02d:%02d:%02d", tm->tm_hour, tm->tm_min, tm->tm_sec);
        int sy = (sav - 16) / 2 < 4 ? 4 : (sav - 16) / 2;
        rajzol_szoveg(px, app->szelesseg, app->magassag, 15, sy, "MOBIL OS", 0xFFE2E8F0, 2);
        rajzol_szoveg(px, app->szelesseg, app->magassag, app->szelesseg - 155, sy, ora, 0xFF38BDF8, 2);
        rajzol_szoveg(px, app->szelesseg, app->magassag, (app->szelesseg - 72) / 2, app->magassag - (dokk / 2) - 8, "HOME", 0xFFFFFFFF, 2);
    }

    struct wl_shm_pool *pool = wl_shm_create_pool(app->shm, fd, meret);
    struct wl_buffer *buf = wl_shm_pool_create_buffer(pool, 0, app->szelesseg, app->magassag, stride, WL_SHM_FORMAT_XRGB8888);
    wl_shm_pool_destroy(pool); munmap(px, meret); close(fd);
    return buf;
}

static void kepernyo_ujrarajzolasa(struct MobilApp *app) {
    struct wl_buffer *b = letrehoz_es_rajzol_buffer(app);
    if (b) { wl_surface_attach(app->surface, b, 0, 0); wl_surface_damage_buffer(app->surface, 0, 0, app->szelesseg, app->magassag); wl_surface_commit(app->surface); }
}

static void p_enter(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *sf, wl_fixed_t x, wl_fixed_t y) {
    struct MobilApp *a = d; a->mutato_x = wl_fixed_to_int(x); a->mutato_y = wl_fixed_to_int(y);
    if (a->cursor_surface) wl_pointer_set_cursor(p, s, a->cursor_surface, 0, 0);
}

static void p_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) { ((struct MobilApp*)d)->mutato_x = wl_fixed_to_int(x); ((struct MobilApp*)d)->mutato_y = wl_fixed_to_int(y); }
static void p_btn(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b, uint32_t st) { if (b == BTN_LEFT && st == 1) kattintas_kezelese(d, ((struct MobilApp*)d)->mutato_x, ((struct MobilApp*)d)->mutato_y); }
static void p_noop() {}
static const struct wl_pointer_listener p_lis = { p_enter, (void*)p_noop, p_motion, p_btn, (void*)p_noop, (void*)p_noop, (void*)p_noop, (void*)p_noop, (void*)p_noop };

static void t_down(void *d, struct wl_touch *t, uint32_t s, uint32_t tm, struct wl_surface *sf, int32_t id, wl_fixed_t x, wl_fixed_t y) { kattintas_kezelese(d, wl_fixed_to_int(x), wl_fixed_to_int(y)); }
static const struct wl_touch_listener t_lis = { t_down, (void*)p_noop, (void*)p_noop, (void*)p_noop, (void*)p_noop };

static void seat_cap(void *d, struct wl_seat *s, uint32_t cap) {
    struct MobilApp *a = d;
    if ((cap & WL_SEAT_CAPABILITY_POINTER) && !a->pointer) { a->pointer = wl_seat_get_pointer(s); wl_pointer_add_listener(a->pointer, &p_lis, a); }
    if ((cap & WL_SEAT_CAPABILITY_TOUCH) && !a->touch) { a->touch = wl_seat_get_touch(s); wl_touch_add_listener(a->touch, &t_lis, a); }
}
static const struct wl_seat_listener s_lis = { seat_cap, (void*)p_noop };

static void xdg_cfg(void *d, struct xdg_surface *xs, uint32_t s) { xdg_surface_ack_configure(xs, s); kepernyo_ujrarajzolasa(d); }
static const struct xdg_surface_listener xs_lis = { xdg_cfg };
static void top_cfg(void *d, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *st) { if (w > 0 && h > 0) { ((struct MobilApp*)d)->szelesseg = w; ((struct MobilApp*)d)->magassag = h; } }
static void top_cls(void *d, struct xdg_toplevel *t) { ((struct MobilApp*)d)->fut = 0; }
static const struct xdg_toplevel_listener top_lis = { top_cfg, top_cls };
static void wm_ping(void *d, struct xdg_wm_base *wm, uint32_t s) { xdg_wm_base_pong(wm, s); }
static const struct xdg_wm_base_listener wm_lis = { wm_ping };

static void reg_glob(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v) {
    struct MobilApp *a = d;
    if (!strcmp(i, wl_compositor_interface.name)) a->compositor = wl_registry_bind(r, n, &wl_compositor_interface, 4);
    else if (!strcmp(i, wl_shm_interface.name)) a->shm = wl_registry_bind(r, n, &wl_shm_interface, 1);
    else if (!strcmp(i, xdg_wm_base_interface.name)) { a->wm_base = wl_registry_bind(r, n, &xdg_wm_base_interface, 1); xdg_wm_base_add_listener(a->wm_base, &wm_lis, a); }
    else if (!strcmp(i, wl_seat_interface.name)) { a->seat = wl_registry_bind(r, n, &wl_seat_interface, 1); wl_seat_add_listener(a->seat, &s_lis, a); }
}
static const struct wl_registry_listener reg_lis = { reg_glob, (void*)p_noop };

int main(void) {
    struct MobilApp app = { .szelesseg = 400, .magassag = 700, .fut = 1, .zarolva = 1 };
    calc_alaphelyzet(&app.calc);
    app.display = wl_display_connect(NULL);
    if (!app.display) return 1;
    app.registry = wl_display_get_registry(app.display);
    wl_registry_add_listener(app.registry, &reg_lis, &app);
    wl_display_roundtrip(app.display);

    app.cursor_theme = wl_cursor_theme_load(NULL, 24, app.shm);
    if (app.cursor_theme) {
        struct wl_cursor *c = wl_cursor_theme_get_cursor(app.cursor_theme, "left_ptr");
        if (c && c->image_count > 0) {
            app.cursor_surface = wl_compositor_create_surface(app.compositor);
            wl_surface_attach(app.cursor_surface, wl_cursor_image_get_buffer(c->images[0]), 0, 0);
            wl_surface_commit(app.cursor_surface);
        }
    }

    app.surface = wl_compositor_create_surface(app.compositor);
    app.xdg_surface = xdg_wm_base_get_xdg_surface(app.wm_base, app.surface);
    xdg_surface_add_listener(app.xdg_surface, &xs_lis, &app);
    app.xdg_toplevel = xdg_surface_get_toplevel(app.xdg_surface);
    xdg_toplevel_add_listener(app.xdg_toplevel, &top_lis, &app);
    xdg_toplevel_set_fullscreen(app.xdg_toplevel, NULL);
    wl_surface_commit(app.surface);

    struct pollfd pfd = { .fd = wl_display_get_fd(app.display), .events = POLLIN };
    while (app.fut) {
        while (wl_display_prepare_read(app.display) != 0) wl_display_dispatch_pending(app.display);
        wl_display_flush(app.display);
        int ret = poll(&pfd, 1, 1000);
        if (ret > 0) { wl_display_read_events(app.display); wl_display_dispatch_pending(app.display); }
        else { wl_display_cancel_read(app.display); if (ret == 0) kepernyo_ujrarajzolasa(&app); }
    }
    wl_display_disconnect(app.display);
    return 0;
}
