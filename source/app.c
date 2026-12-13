#include "app.h"
#include "logo_img.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------- feed data
static const Post posts[] = {
    { "daily3ds", "this took me 4 hours in MS Paint and i would do it again",
      "original sound - daily3ds", 128400, 3120, 940, 0x18E3, 0xF800, 0, 8.0f },
    { "catwithdrum", "my cat when the drum sample hits #fyp",
      "drum loop - unknown", 892100, 20443, 12030, 0x0010, 0x0310, 1, 7.0f },
    { "pixel.pantry", "cooking a 3 course meal in a 240p kitchen",
      "kitchen asmr - pixel.pantry", 45620, 1204, 388, 0x4800, 0x9000, 2, 9.0f },
    { "street.static", "pov: you found the good taco place (turn sound on)",
      "street noise - street.static", 1900000, 88211, 44001, 0x6000, 0x2000, 3, 6.0f },
    { "midnightcap", "rating 3DS themes until i fall asleep",
      "sleepy piano - midnightcap", 77100, 990, 452, 0x0810, 0x1808, 4, 10.0f },
    { "blue.crt", "the exact moment the bus does not come",
      "original sound - blue.crt", 330400, 5112, 1200, 0x0014, 0x4000, 1, 7.0f },
    { "soapseller", "asmr: cutting soap about a very small problem",
      "soap - soapseller", 2040000, 12000, 30500, 0x5009, 0x2808, 2, 8.0f },
    { "tinyguitar", "guitar riff but every note is a system beep",
      "beep - tinyguitar", 66500, 801, 2200, 0x1880, 0x00A0, 0, 9.0f },
    { "lorekeeper", "3DS lore nobody asked for (part 7 of 40)",
      "original sound - lorekeeper", 15220, 402, 99, 0x3004, 0x5008, 3, 11.0f },
    { "flashcardz", "cleaning my sd card live. it is 4gb. it is full.",
      "original sound - flashcardz", 4510, 72, 15, 0x0840, 0x1002, 4, 6.0f },
};
#define POST_COUNT ((int)(sizeof(posts) / sizeof(posts[0])))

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

static void draw_feed_top(App *a, Canvas *c) {
    const Post *p = &posts[a->index];
    int q = a->quality == Q_AUTO ? (a->buffer < 0.9f ? Q_144 : Q_240) : a->quality;
    draw_video(c, p, a->t, a->anim);
    draw_top_chrome(a, c, p, q);
    if (a->stalled) draw_stall(a, c, q);
    if (a->toast_t > 0) {
        int w = c_text_w(a->toast, 1) + 24;
        if (w > c->w - 16) w = c->w - 16;
        c_round_rect(c, (c->w - w) / 2, 34, w, 22, 6, rgb565(32, 32, 38));
        c_outline(c, (c->w - w) / 2, 34, w, 22, 6, C_PINK);
        c_text_clip(c, (c->w - w) / 2 + 10, 41, w - 20, a->toast, C_WHITE, 1);
    }
    char idx[32];
    snprintf(idx, sizeof(idx), "%d / %d", a->index + 1, POST_COUNT);
    c_rect_blend(c, c->w - 54, 26, 46, 14, C_BLACK, 110);
    c_text(c, c->w - 48, 29, idx, C_GREY, 1);
}

// ----------------------------------------------------------------- comments
static const char *const comment_authors[] = { "3dsfan2007", "mika.codes", "gregg", "sdcard.enjoyer", "violet", "no.1.taco" };
static const char *const comment_text[] = {
    "the 144p is part of the charm",
    "it buffered for 40 seconds and i loved it",
    "my old 3ds is running this better than my phone",
    "why is the like button read only lol",
    "quality dropped 3 times in 5 seconds. art.",
    "downloading the cia on my 3ds right now",
};

static void draw_comments(App *a, Canvas *c) {
    const Post *p = &posts[a->index];
    c_clear(c, C_PANEL);
    c_rect(c, 0, 0, c->w, 26, C_BLACK);
    char head[64];
    snprintf(head, sizeof(head), "%ld comments", p->comments);
    c_text(c, 8, 9, head, C_WHITE, 1);
    c_text(c, c->w - 92, 9, "view only", C_GREY, 1);

    int start = a->menu_sel;
    for (int i = 0; i < 5; i++) {
        int ci = (start + i) % (int)(sizeof(comment_text) / sizeof(comment_text[0]));
        int y = 34 + i * 40;
        c_disc(c, 18, y + 12, 12, (uint16_t)(ci & 1 ? C_CYAN : C_PINK));
        c_text(c, 36, y + 2, comment_authors[ci], rgb565(200, 200, 206), 1);
        c_text_clip(c, 36, y + 14, c->w - 76, comment_text[ci], C_WHITE, 1);
        c_text(c, c->w - 30, y + 14, "0", C_GREY, 1);
    }
    (void)p;
}

// ------------------------------------------------------------------ quality
static void draw_quality(App *a, Canvas *c) {
    c_clear(c, C_PANEL);
    c_rect(c, 0, 0, c->w, 26, C_BLACK);
    c_text(c, 8, 9, "Playback quality", C_WHITE, 1);
    const char *labels[] = { "240p  low", "144p  very low", "Auto  (recommended)" };
    for (int i = 0; i < 3; i++) {
        int y = 40 + i * 44;
        int sel = i == a->quality;
        c_round_rect(c, 8, y, c->w - 16, 36, 6, sel ? rgb565(38, 38, 44) : C_DARK);
        if (sel) c_outline(c, 8, y, c->w - 16, 36, 6, C_PINK);
        c_text(c, 20, y + 8, labels[i], sel ? C_WHITE : C_GREY, 1);
        c_text(c, 20, y + 20, i == 0 ? "340 kbps" : i == 1 ? "150 kbps" : "switches by itself", C_GREY, 1);
    }
}

// ------------------------------------------------------------------ details
static void draw_details(App *a, Canvas *c) {
    (void)a;
    c_clear(c, C_PANEL);
    c_rect(c, 0, 0, c->w, 26, C_BLACK);
    c_text(c, 8, 9, "About", C_WHITE, 1);
    c_bitmap(c, 12, 40, 48, logo_img48, 48);
    c_text(c, 70, 42, "TikTok 3DS", C_WHITE, 2);
    c_text(c, 70, 62, "homebrew build", C_GREY, 1);
    c_text(c, 70, 76, "by wsgmilo-bit", C_CYAN, 1);
    c_text(c, 12, 104, "Videos play at low quality on purpose:", C_WHITE, 1);
    c_text(c, 12, 118, "high quality is often not available,", C_WHITE, 1);
    c_text(c, 12, 132, "so the feed keeps changing quality", C_WHITE, 1);
    c_text(c, 12, 146, "and buffers slowly.", C_WHITE, 1);
    char buf[64];
    snprintf(buf, sizeof(buf), "quality changes this session: %d", a->switches);
    c_text(c, 12, 170, buf, C_GREY, 1);
    snprintf(buf, sizeof(buf), "view only taps: %d", a->likes_tapped);
    c_text(c, 12, 184, buf, C_GREY, 1);
}

// ---------------------------------------------------------------- top screen
void app_draw_top(App *a, Canvas *c) {
    switch (a->screen) {
    case SCREEN_BOOT: draw_boot(a, c); break;
    case SCREEN_COMMENTS: draw_comments(a, c); break;
    case SCREEN_QUALITY: draw_quality(a, c); break;
    case SCREEN_DETAILS: draw_details(a, c); break;
    default: draw_feed_top(a, c); break;
    }
}

// ------------------------------------------------------------- bottom screen
static void stat_box(Canvas *c, int x, int y, int w, int kind, long n, int highlight) {
    c_round_rect(c, x, y, w, 38, 6, highlight ? rgb565(44, 26, 34) : C_DARK);
    uint16_t col = highlight ? C_PINK : C_WHITE;
    if (kind == 0) c_heart(c, x + 16, y + 14, 16, col);
    else if (kind == 1) c_bubble(c, x + 16, y + 15, 16, col);
    else c_share(c, x + 16, y + 16, 16, col);
    char buf[16];
    c_count(buf, sizeof(buf), n);
    c_text(c, x + 30, y + 10, buf, col, 1);
    c_text(c, x + 30, y + 22, kind == 0 ? "likes" : kind == 1 ? "comments" : "shares", C_GREY, 1);
}

static void draw_bottom_feed(App *a, Canvas *c) {
    const Post *p = &posts[a->index];
    c_clear(c, C_BLACK);
    c_rect(c, 0, 0, c->w, 30, rgb565(18, 18, 22));
    c_text(c, 10, 4, "For You", C_WHITE, 1);
    c_text(c, 10, 16, "tiktok feed, adapted", C_GREY, 1);
    char idx[24];
    snprintf(idx, sizeof(idx), "%d/%d", a->index + 1, POST_COUNT);
    c_text(c, c->w - 10 - c_text_w(idx, 1), 10, idx, C_GREY, 1);

    // author row
    c_bitmap(c, 8, 38, 36, logo_img48, 48);
    c_text(c, 52, 40, "@", C_GREY, 1);
    c_text(c, 60, 40, p->author, C_WHITE, 1);
    c_text(c, 52, 52, "3ds homebrew creator", C_GREY, 1);
    c_round_rect(c, 52, 63, 58, 14, 4, C_PINK);
    c_text_center(c, 81, 66, "Follow", C_WHITE, 1);

    // caption
    c_text_wrap(c, 8, 84, c->w - 16, 2, p->caption, rgb565(228, 228, 232), 1);

    // stats (view only)
    int w = (c->w - 32) / 3;
    stat_box(c, 8, 108, w, 0, p->likes, a->likes_tapped > 0);
    stat_box(c, 16 + w, 108, w, 1, p->comments, 0);
    stat_box(c, 24 + w * 2, 108, w, 2, p->shares, 0);
    c_text(c, c->w - 8 - c_text_w("view only", 1), 148, "view only", C_GREY, 1);

    // warning
    c_round_rect(c, 8, 160, c->w - 16, 42, 6, rgb565(38, 20, 26));
    c_outline(c, 8, 160, c->w - 16, 42, 6, C_PINK);
    c_text(c, 16, 166, "Some videos in high quality", C_WHITE, 1);
    c_text(c, 16, 178, "may not be available.", C_WHITE, 1);
    c_text(c, 16, 190, "Quality changes. Playback is slow.", C_PINK, 1);

    // controls
    c_text(c, 8, 210, "UP/DOWN video   A comments   X quality", C_GREY, 1);
    c_text(c, 8, 222, "Y about   LEFT/RIGHT view only   B back", C_GREY, 1);
}

static void draw_bottom_comments(App *a, Canvas *c) {
    (void)a;
    c_clear(c, C_BLACK);
    c_text(c, 8, 8, "Comments", C_WHITE, 2);
    c_text(c, 8, 30, "You can read them, you cannot post.", C_GREY, 1);
    c_text(c, 8, 46, "This build is a viewer, not a client.", C_GREY, 1);
    c_round_rect(c, 8, 72, c->w - 16, 30, 6, C_DARK);
    c_text(c, 16, 82, "comment box is disabled", C_GREY, 1);
    c_text(c, 8, 120, "UP/DOWN scroll", C_GREY, 1);
    c_text(c, 8, 134, "B back to the feed", C_GREY, 1);
    c_bitmap_scaled(c, c->w - 76, 160, 64, 64, logo_img48, 48);
    c_text(c, 8, c->h - 20, "TikTok 3DS", C_CYAN, 1);
}

static void draw_bottom_quality(App *a, Canvas *c) {
    c_clear(c, C_BLACK);
    c_text(c, 8, 8, "Quality", C_WHITE, 2);
    c_text(c, 8, 30, "The warning is not a bug:", C_GREY, 1);
    c_text(c, 8, 44, "some videos in high quality", C_GREY, 1);
    c_text(c, 8, 58, "may not be available.", C_GREY, 1);
    c_text(c, 8, 80, "Auto drops to 144p when the", C_GREY, 1);
    c_text(c, 8, 94, "buffer runs low, then climbs", C_GREY, 1);
    c_text(c, 8, 108, "back to 240p when it can.", C_GREY, 1);
    char buf[64];
    snprintf(buf, sizeof(buf), "quality changes: %d", a->switches);
    c_text(c, 8, 132, buf, C_PINK, 1);
    snprintf(buf, sizeof(buf), "buffer: %.1f s", a->buffer);
    c_text(c, 8, 146, buf, C_GREY, 1);
    c_text(c, 8, 176, "A select", C_GREY, 1);
    c_text(c, 8, 190, "B back", C_GREY, 1);
}

static void draw_bottom_details(App *a, Canvas *c) {
    (void)a;
    c_clear(c, C_BLACK);
    c_text(c, 8, 8, "About", C_WHITE, 2);
    c_text(c, 8, 34, "TikTok 3DS", C_WHITE, 1);
    c_text(c, 8, 46, "made by wsgmilo-bit", C_CYAN, 1);
    c_text(c, 8, 58, "github.com/wsgmilo-bit", C_GREY, 1);
    c_text(c, 8, 80, "Built with devkitARM + libctru.", C_GREY, 1);
    c_text(c, 8, 94, "No video decoder: clips are", C_GREY, 1);
    c_text(c, 8, 108, "animated stand-ins, so the", C_GREY, 1);
    c_text(c, 8, 122, "3ds never has to drop frames", C_GREY, 1);
    c_text(c, 8, 136, "it cannot decode anyway.", C_GREY, 1);
    c_text(c, 8, 158, "CIA installs with FBI QR scan.", C_WHITE, 1);
    c_text(c, 8, 172, "3DSX runs from the Homebrew", C_WHITE, 1);
    c_text(c, 8, 186, "Launcher.", C_WHITE, 1);
    c_text(c, 8, 208, "B back", C_GREY, 1);
}

void app_draw_bottom(App *a, Canvas *c) {
    switch (a->screen) {
    case SCREEN_BOOT: {
        c_clear(c, C_BLACK);
        c_bitmap(c, 8, 8, 32, logo_img48, 48);
        c_text(c, 48, 12, "TikTok 3DS", C_WHITE, 1);
        c_text(c, 48, 24, "v1.0", C_GREY, 1);
        c_text(c, 8, 60, "starting the feed...", C_GREY, 1);
        int w = (int)((a->boot_t / 2.6f) * (float)(c->w - 16));
        if (w > c->w - 16) w = c->w - 16;
        c_round_rect(c, 8, 76, c->w - 16, 6, 3, C_DARK);
        c_round_rect(c, 8, 76, w, 6, 3, C_PINK);
        c_text(c, 8, 100, "Warning:", C_PINK, 1);
        c_text(c, 8, 114, "some videos in high quality", C_WHITE, 1);
        c_text(c, 8, 128, "may not be available.", C_WHITE, 1);
        c_text(c, 8, 142, "Playback is slow on purpose.", C_GREY, 1);
        c_text(c, 8, 180, "wsgmilo-bit", C_GREY, 1);
        break;
    }
    case SCREEN_COMMENTS: draw_bottom_comments(a, c); break;
    case SCREEN_QUALITY: draw_bottom_quality(a, c); break;
    case SCREEN_DETAILS: draw_bottom_details(a, c); break;
    default: draw_bottom_feed(a, c); break;
    }
}

// -------------------------------------------------------------------- logic
void app_init(App *a, Canvas *top) {
    memset(a, 0, sizeof(*a));
    a->screen = SCREEN_BOOT;
    a->quality = Q_AUTO;
    a->buffer = 0.35f;
    a->switch_timer = 2.0f;
    logo3d_init(&a->logo, top);
}

void app_free(App *a) {
    logo3d_free(&a->logo);
}

static void start_post(App *a, int delta) {
    a->index = (a->index + delta + POST_COUNT) % POST_COUNT;
    a->t = 0.0f;
    a->buffer = 0.25f;
    a->stalled = 1;
    toast(a, "video %d/%d - buffering", a->index + 1, POST_COUNT);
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
        if (k & BTN_B) { }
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

    const Post *p = &posts[a->index];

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
    if (a->quality == Q_AUTO && flap > 3.0f) {
        flap = 0.0f;
        if (a->buffer < 0.85f) {
            a->switches++;
            toast(a, "144p - high quality not available");
        } else if (a->buffer > 1.4f && a->switches > 0) {
            a->switches++;
            toast(a, "back to 240p - might stall again");
        }
        if (a->switches % 4 == 0) a->shown_warning = 1;
    }

    if (a->t >= p->duration) start_post(a, 1);

    if (a->screen != SCREEN_QUALITY) { /* menus do not stop the clock */ }
}
