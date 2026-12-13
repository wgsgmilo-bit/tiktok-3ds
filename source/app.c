#include "app.h"
#include "feed.h"
#include "live.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------- feed data

static const char *const quality_names[] = { "240p", "144p", "Auto" };

const char *app_quality_name(int q) {
    if (q < 0 || q > 2) return "?";
    return quality_names[q];
}

static void toast(App *a, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(a->toast, sizeof(a->toast), fmt, ap);
    va_end(ap);
    a->toast_t = 2.6f;
}

// ------------------------------------------------------------------ helpers
static int bitrate_for(int q) { return q == Q_144 ? 150 : 340; }

// -------------------------------------------------------------------- logic
void app_init(App *a, Canvas *top) {
    memset(a, 0, sizeof(*a));
    a->screen = SCREEN_BOOT;
    a->quality = Q_AUTO;
    a->buffer = 0.0f;
    a->switch_timer = 2.0f;
    a->loading = 1;
    a->load_t = 0.0f;
    a->loaded_index = -1;
    logo3d_init(&a->logo, top);
}

void app_free(App *a) {
    logo3d_free(&a->logo);
}

static void start_post(App *a, int delta) {
    a->index = (a->index + delta + feed_post_count) % feed_post_count;
    a->t = 0.0f;
    a->buffer = 0.0f;
    a->stalled = 1;
    a->loading = 1;
    a->load_t = 0.0f;
    a->loaded_index = -1;
    a->ended = 0;
    toast(a, "video %d/%d - loading", a->index + 1, feed_post_count);
}

void app_input(App *a, Input in) {
    unsigned k = in.pressed;
    if (!k) return;
    if (a->screen == SCREEN_BOOT) {
        if (k & (BTN_A | BTN_START)) {
            a->screen = SCREEN_FEED;
            a->boot_t = 2.6f;
            a->stalled = 1;
        }
        return;
    }
    if (a->screen == SCREEN_FEED) {
        if (k & BTN_DOWN) start_post(a, 1);
        if (k & BTN_UP) start_post(a, -1);
        if (k & BTN_A) { a->screen = SCREEN_COMMENTS; a->menu_sel = 0; }
        if (k & BTN_X) { a->screen = SCREEN_QUALITY; a->menu_sel = a->quality; }
        if (k & BTN_Y) { a->screen = SCREEN_DETAILS; }
        if (k & (BTN_LEFT | BTN_RIGHT)) {
            a->likes_tapped++;
            toast(a, "view only - no likes or shares");
        }
        if (k & BTN_L) {
            live_start();
            a->screen = SCREEN_LIVE;
            return;
        }
        if (k & BTN_B) { }
        return;
    }
    if (a->screen == SCREEN_LIVE) {
        if (k & BTN_B) {
            a->screen = SCREEN_FEED;
            toast(a, "phone host stays on - L to see it");
        }
        return;
    }
    if (a->screen == SCREEN_COMMENTS) {
        if (k & BTN_DOWN) a->menu_sel++;
        if (k & BTN_UP) a->menu_sel--;
        if (k & BTN_B) a->screen = SCREEN_FEED;
        return;
    }
    if (a->screen == SCREEN_QUALITY) {
        if (k & BTN_DOWN) { a->menu_sel = (a->menu_sel + 1) % 3; }
        if (k & BTN_UP) { a->menu_sel = (a->menu_sel + 2) % 3; }
        if (k & BTN_A) {
            a->quality = a->menu_sel;
            toast(a, "quality set to %s", app_quality_name(a->quality));
        }
        if (k & BTN_B) a->screen = SCREEN_FEED;
        return;
    }
    if (a->screen == SCREEN_DETAILS) {
        if (k & BTN_B) a->screen = SCREEN_FEED;
        return;
    }
}

void app_update(App *a, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    a->anim += dt;
    if (a->toast_t > 0) a->toast_t -= dt;

    if (a->screen == SCREEN_BOOT) {
        a->boot_t += dt;
        if (a->boot_t > 3.4f) {
            a->screen = SCREEN_FEED;
            a->stalled = 1;
        }
        return;
    }

    if (a->screen == SCREEN_LIVE) {
        live_update(dt);
        return;
    }

    const Post *p = &feed_posts[a->index];

    // one video at a time: hold here until this clip is ready, then start it
    if (a->loading) {
        a->load_t += dt;
        float need = 1.2f + 0.9f * (float)(a->index % 3);
        if (a->load_t >= need) {
            a->loading = 0;
            a->loaded_index = a->index;
            a->buffer = 0.55f;
            a->stalled = 0;
            a->t = 0.0f;
            toast(a, "video %d/%d ready", a->index + 1, feed_post_count);
        }
        return;
    }

    // clip finished: hold the last frame until the user picks a new one
    if (a->ended) return;

    // simulated network: narrow pipe, so 240p rarely keeps up
    a->net_kbps = 205.0f + 55.0f * sinf(a->anim * 0.37f) + 30.0f * sinf(a->anim * 1.7f);
    if (a->net_kbps < 70.0f) a->net_kbps = 70.0f;

    int q = a->quality == Q_AUTO ? (a->buffer < 0.9f ? Q_144 : Q_240) : a->quality;
    int rate = bitrate_for(q);

    float gain = (a->net_kbps - (float)rate) / (float)rate;   // seconds of video per second
    a->buffer += gain * dt;
    if (a->buffer > 6.0f) a->buffer = 6.0f;
    if (a->buffer < 0.0f) a->buffer = 0.0f;

    if (a->stalled && a->buffer > 0.9f) a->stalled = 0;
    if (!a->stalled) {
        a->t += dt;
        a->buffer -= dt;
        if (a->buffer <= 0.05f) {
            a->buffer = 0.0f;
            a->stalled = 1;
        }
    }

    if (a->quality == Q_AUTO) {
        a->switch_timer -= dt;
        if (a->switch_timer <= 0.0f) {
            int target = a->buffer < 0.9f ? Q_144 : Q_240;
            if (target != a->quality) { }
            a->switch_timer = 2.4f;
        }
    }

    // quality flapping, exactly as requested: most videos change quality
    static float flap = 0.0f;
    flap += dt;
    if (a->quality == Q_AUTO && flap > 8.0f) {
        flap = 0.0f;
        if (a->buffer < 0.85f) {
            a->switches++;
            toast(a, "144p - high quality not available");
            a->shown_warning = 1;
        }
    }

    if (a->t >= p->duration) {
        a->ended = 1;
        a->t = p->duration;
        toast(a, "end of clip - DOWN for next");
    }

    if (a->screen != SCREEN_QUALITY) { /* menus do not stop the clock */ }
}
