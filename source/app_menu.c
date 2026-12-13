#include "app.h"
#include "feed.h"
#include "logo_img.h"
#include "draw.h"
#include <stdio.h>
#include <string.h>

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
    const Post *p = &feed_posts[a->index];
    c_clear(c, C_PANEL);
    c_rect(c, 0, 0, c->w, 26, C_BLACK);
    char head[64];
    snprintf(head, sizeof(head), "%ld comments", p->comments);
    c_text(c, 8, 9, head, C_WHITE, 1);
    c_text(c, c->w - 92, 9, "view only", C_GREY, 1);

    int ncom = (int)(sizeof(comment_text) / sizeof(comment_text[0]));
    int start = a->menu_sel % ncom;
    if (start < 0) start += ncom;
    for (int i = 0; i < 5; i++) {
        int ci = (start + i) % ncom;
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


void app_draw_menu(App *a, Canvas *c) {
    switch (a->screen) {
    case SCREEN_COMMENTS: draw_comments(a, c); break;
    case SCREEN_QUALITY: draw_quality(a, c); break;
    case SCREEN_DETAILS: draw_details(a, c); break;
    default: break;
    }
}
