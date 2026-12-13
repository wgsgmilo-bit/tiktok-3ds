#include "app.h"
#include "feed.h"
#include "live.h"
#include "logo_img.h"
#include "draw.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void draw_note_icon(Canvas *c, int x, int y, uint16_t col) {
    c_rect(c, x + 5, y, 2, 9, col);
    c_rect(c, x + 6, y, 4, 2, col);
    c_rect(c, x + 8, y + 1, 2, 2, col);
    c_disc(c, x + 3, y + 9, 3, col);
}

static void draw_scanlines(Canvas *c, int alpha) {
    for (int y = 1; y < c->h; y += 3)
        c_rect_blend(c, 0, y, c->w, 1, C_BLACK, alpha);
}

// --------------------------------------------------------------------- boot
static void draw_boot(App *a, Canvas *c) {
    c_clear(c, C_BLACK);
    float t = a->boot_t;
    float glow = 0.35f + 0.15f * sinf(t * 3.0f);
    for (int i = 24; i > 0; i--) {
        c_disc(c, c->w / 2, 92, i * 3,
               c_lerp565(C_BLACK, rgb565(30, 60, 90), (int)(glow * 255) * (24 - i) / 24 / 2));
    }
    float angle = t * 1.5f;
    logo3d_draw(&a->logo, c, angle, sinf(t * 0.9f) * 0.26f, 96.0f, c->w / 2, 92, 0.0f);

    c_text_center(c, c->w / 2, 196, "TikTok 3DS", C_WHITE, 2);
    c_text_center(c, c->w / 2, 218, "homebrew feed for the nintendo 3ds", C_GREY, 1);
}

// --------------------------------------------------------------------- feed
static void draw_video(Canvas *c, const Post *p, float t, float anim) {
    c_grad_v(c, 0, 0, c->w, c->h, (uint16_t)p->pal_top, (uint16_t)p->pal_bot);
    uint16_t accent = C_CYAN;
    switch (p->scene) {
    case 0: {   // rising bubbles
        for (int i = 0; i < 26; i++) {
            int seed = i * 37;
            float x = (float)((seed * 13) % c->w);
            float y = c->h - fmodf(t * (18 + (seed % 23)) + (float)(seed % 200), (float)(c->h + 60));
            int r = 3 + (seed % 9);
            c_disc(c, (int)x + (int)(sinf(t + (float)i) * 8), (int)y, r,
                   (uint16_t)((i & 1) ? C_PINK : accent));
        }
        break;
    }
    case 1: {   // rotating rings
        for (int i = 0; i < 5; i++) {
            float ph = t * (0.6f + i * 0.18f);
            int r = 30 + i * 22 + (int)(sinf(ph) * 8);
            c_ring(c, c->w / 2 + (int)(sinf(ph * 0.7f) * 40), c->h / 2, r, 3, (uint16_t)((i & 1) ? C_CYAN : C_PINK));
        }
        break;
    }
    case 2: {   // equaliser bars
        for (int i = 0; i < 40; i++) {
            float v = 0.5f + 0.5f * sinf(t * (2.0f + (i % 7) * 0.7f) + i * 0.4f);
            int h = 12 + (int)(v * 120);
            c_rect(c, i * 10 + 4, c->h - h, 6, h, (uint16_t)((i % 3 == 0) ? C_PINK : C_CYAN));
        }
        break;
    }
    case 3: {   // speed streaks
        for (int i = 0; i < 40; i++) {
            int seed = i * 91;
            float y = (float)((seed * 7) % c->h);
            float x = fmodf(t * (120 + (seed % 90)) + (float)(seed % 400), (float)(c->w + 100)) - 50;
            c_rect(c, (int)x, (int)y, 22 + (seed % 30), 2, (uint16_t)((i & 1) ? C_CYAN : C_WHITE));
        }
        break;
    }
    default: {  // bouncing polygon
        for (int k = 0; k < 3; k++) {
            float ph = t * (0.8f + k * 0.3f) + k;
            int cx = c->w / 2 + (int)(sinf(ph) * 90);
            int cy = c->h / 2 + (int)(cosf(ph * 1.3f) * 60);
            int r = 22 + k * 10;
            int sides = 3 + k * 2;
            for (int s = 0; s < sides; s++) {
                float a0 = ph + (float)s * 6.2832f / sides;
                float a1 = ph + (float)(s + 1) * 6.2832f / sides;
                c_line(c, cx + (int)(cosf(a0) * r), cy + (int)(sinf(a0) * r),
                       cx + (int)(cosf(a1) * r), cy + (int)(sinf(a1) * r),
                       (uint16_t)((k & 1) ? C_PINK : C_CYAN));
            }
        }
        break;
    }
    }
    draw_scanlines(c, 18);
    (void)anim;
}

static void draw_top_chrome(App *a, Canvas *c, const Post *p, int q) {
    // top bar
    c_rect_blend(c, 0, 0, c->w, 22, C_BLACK, 110);
    c_bitmap(c, 4, 2, 18, logo_img24, 24);
    c_text(c, 26, 6, "TikTok 3DS", C_WHITE, 1);

    // phone host address, always on screen: no key hunt, no guessing
    const char *u = live_url();
    char host[48];
    uint16_t hcol = C_CYAN;
    if (live_is_running() && u && strlen(u) > 7) {
        snprintf(host, sizeof(host), "phone host  %s", u + 7);
    } else if (live_is_starting()) {
        snprintf(host, sizeof(host), "phone host  starting...");
    } else {
        snprintf(host, sizeof(host), "phone host  off - press L");
        hcol = C_GREY;
    }
    int hw = c_text_w(host, 1) + 12;
    c_round_rect(c, 6, 26, hw, 14, 4, rgb565(10, 34, 40));
    c_outline(c, 6, 26, hw, 14, 4, hcol);
    c_text(c, 12, 30, host, hcol, 1);

    char qbuf[24];
    snprintf(qbuf, sizeof(qbuf), "%s", app_quality_name(q));
    int w = c_text_w(qbuf, 1) + 12;
    c_round_rect(c, c->w - w - 6, 4, w, 14, 4, rgb565(40, 40, 46));
    c_text(c, c->w - w, 7, qbuf, q == Q_144 ? C_PINK : C_CYAN, 1);

    // right rail: heart, comment, share (numbers only, nothing to press)
    char buf[24];
    c_heart(c, c->w - 26, 96, 20, C_WHITE);
    c_count(buf, sizeof(buf), p->likes);
    c_text_center(c, c->w - 26, 108, buf, C_WHITE, 1);
    c_bubble(c, c->w - 26, 148, 20, C_WHITE);
    c_count(buf, sizeof(buf), p->comments);
    c_text_center(c, c->w - 26, 160, buf, C_WHITE, 1);
    c_share(c, c->w - 26, 198, 20, C_WHITE);
    c_count(buf, sizeof(buf), p->shares);
    c_text_center(c, c->w - 26, 210, buf, C_WHITE, 1);

    // author + caption on the bottom left
    c_rect_blend(c, 0, c->h - 74, c->w, 74, C_BLACK, 130);
    c_text(c, 8, c->h - 68, "@", C_WHITE, 1);
    c_text(c, 16, c->h - 68, p->author, C_WHITE, 1);
    c_text_wrap(c, 8, c->h - 56, c->w - 48, 2, p->caption, C_WHITE, 1);
    draw_note_icon(c, 8, c->h - 34, C_WHITE);
    c_text_clip(c, 22, c->h - 34, c->w - 60, p->music, rgb565(220, 220, 226), 1);

    // progress + buffer
    c_rect(c, 0, c->h - 4, c->w, 4, rgb565(60, 60, 66));
    float dur = p->duration > 0 ? p->duration : 1;
    int buffered = (int)((a->buffer / dur) * c->w);
    if (buffered > c->w) buffered = c->w;
    c_rect(c, 0, c->h - 4, buffered, 4, rgb565(110, 110, 118));
    int played = (int)((a->t / dur) * c->w);
    if (played > c->w) played = c->w;
    c_rect(c, 0, c->h - 4, played, 4, C_PINK);
}

static void draw_stall(App *a, Canvas *c, int q) {
    c_rect_blend(c, 0, 0, c->w, c->h, C_BLACK, 150);
    int cx = c->w / 2, cy = c->h / 2 - 12;
    float spin = a->anim * 220.0f;
    for (int i = 0; i < 8; i++) {
        int a0 = (int)spin + i * 45;
        int rr = 22;
        float rad = (a0 - 90) * 3.14159f / 180.0f;
        int x = cx + (int)(cosf(rad) * rr), y = cy + (int)(sinf(rad) * rr);
        c_rect(c, x - 2, y - 2, 4, 4, i < 3 ? C_WHITE : rgb565(90, 90, 96));
    }
    c_text_center(c, cx, cy + 30, "Buffering", C_WHITE, 1);
    char sub[64];
    int dots = ((int)(a->anim * 3)) % 4;
    snprintf(sub, sizeof(sub), "loading %s %.1fs left%s", app_quality_name(q),
             a->buffer, dots == 1 ? "." : dots == 2 ? ".." : dots == 3 ? "..." : "");
    c_text_center(c, cx, cy + 42, sub, C_GREY, 1);
}

static void draw_loading(App *a, Canvas *c, int q) {
    const Post *p = &feed_posts[a->index];
    c_grad_v(c, 0, 0, c->w, c->h, (uint16_t)p->pal_top, (uint16_t)p->pal_bot);
    draw_scanlines(c, 40);
    c_rect_blend(c, 0, 0, c->w, c->h, C_BLACK, 120);

    int cx = c->w / 2, cy = c->h / 2 - 24;
    float spin = a->anim * 260.0f;
    for (int i = 0; i < 8; i++) {
        float rad = (spin + i * 45.0f - 90.0f) * 3.14159f / 180.0f;
        int x = cx + (int)(cosf(rad) * 20.0f), y = cy + (int)(sinf(rad) * 20.0f);
        c_disc(c, x, y, 3, i < 3 ? C_WHITE : rgb565(80, 80, 86));
    }

    char line[64];
    snprintf(line, sizeof(line), "Loading video %d of %d", a->index + 1, feed_post_count);
    c_text_center(c, cx, cy + 34, line, C_WHITE, 1);
    snprintf(line, sizeof(line), "one video at a time - %s", app_quality_name(q));
    c_text_center(c, cx, cy + 50, line, C_GREY, 1);

    float need = 1.2f + 0.9f * (float)(a->index % 3);
    int w = (int)((a->load_t / need) * (float)c->w);
    if (w > c->w) w = c->w;
    c_rect(c, 0, c->h - 4, c->w, 4, rgb565(60, 60, 66));
    c_rect(c, 0, c->h - 4, w, 4, C_PINK);
}

static void draw_end(Canvas *c) {
    int w = 220, h = 56;
    int x = (c->w - w) / 2, y = c->h / 2 - 40;
    c_round_rect(c, x, y, w, h, 8, rgb565(24, 24, 30));
    c_outline(c, x, y, w, h, 8, C_PINK);
    c_text_center(c, c->w / 2, y + 12, "end of clip", C_WHITE, 1);
    c_text_center(c, c->w / 2, y + 28, "press DOWN for the next", C_GREY, 1);
    c_text_center(c, c->w / 2, y + 40, "UP goes back", C_GREY, 1);
}

static void draw_feed_top(App *a, Canvas *c) {
    const Post *p = &feed_posts[a->index];
    int q = a->quality == Q_AUTO ? (a->buffer < 0.9f ? Q_144 : Q_240) : a->quality;
    if (a->loading) { draw_loading(a, c, q); return; }
    draw_video(c, p, a->t, a->anim);
    draw_top_chrome(a, c, p, q);
    if (a->stalled) draw_stall(a, c, q);
    if (a->ended) draw_end(c);
    if (a->toast_t > 0) {
        int w = c_text_w(a->toast, 1) + 24;
        if (w > c->w - 16) w = c->w - 16;
        c_round_rect(c, (c->w - w) / 2, 34, w, 22, 6, rgb565(32, 32, 38));
        c_outline(c, (c->w - w) / 2, 34, w, 22, 6, C_PINK);
        c_text_clip(c, (c->w - w) / 2 + 10, 41, w - 20, a->toast, C_WHITE, 1);
    }
    char idx[32];
    snprintf(idx, sizeof(idx), "%d / %d", a->index + 1, feed_post_count);
    c_rect_blend(c, c->w - 54, 26, 46, 14, C_BLACK, 110);
    c_text(c, c->w - 48, 29, idx, C_GREY, 1);
}

// ---------------------------------------------------------------- top screen
void app_draw_menu(App *a, Canvas *c);

void app_draw_top(App *a, Canvas *c) {
    switch (a->screen) {
    case SCREEN_BOOT: draw_boot(a, c); break;
    case SCREEN_COMMENTS:
    case SCREEN_QUALITY:
    case SCREEN_DETAILS: app_draw_menu(a, c); break;
    case SCREEN_LIVE: live_draw(c); break;
    default: draw_feed_top(a, c); break;
    }
}
