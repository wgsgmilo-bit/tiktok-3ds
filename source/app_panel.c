#include "app.h"
#include "feed.h"
#include "live.h"
#include "logo_img.h"
#include "draw.h"
#include <stdio.h>
#include <string.h>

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
    const Post *p = &feed_posts[a->index];
    c_clear(c, C_BLACK);
    c_rect(c, 0, 0, c->w, 30, rgb565(18, 18, 22));
    c_text(c, 10, 4, "For You", C_WHITE, 1);
    c_text(c, 10, 16, "real rows, drawn video", C_GREY, 1);
    char idx[24];
    snprintf(idx, sizeof(idx), "%d/%d", a->index + 1, feed_post_count);
    c_text(c, c->w - 10 - c_text_w(idx, 1), 10, idx, C_GREY, 1);

    // author row
    c_bitmap(c, 8, 38, 36, logo_img48, 48);
    c_text(c, 52, 40, "@", C_GREY, 1);
    c_text(c, 60, 40, p->author, C_WHITE, 1);
    c_text(c, 52, 52, "row from the archive", C_GREY, 1);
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
    c_text(c, 8, 210, "UP/DOWN video  A comments  X quality", C_GREY, 1);
    c_text(c, 8, 222, "Y about  B back  L big phone screen", C_GREY, 1);
    char host[44];
    if (live_is_running() && live_url()[0] && strlen(live_url()) > 7) {
        snprintf(host, sizeof(host), "phone host %s", live_url() + 7);
        c_text_clip(c, 8, 234, c->w - 16, host, C_CYAN, 1);
    } else if (live_is_starting()) {
        c_text(c, 8, 234, "phone host starting...", C_CYAN, 1);
    } else {
        c_text(c, 8, 234, "phone host off - press L", C_GREY, 1);
    }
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
    c_text(c, 8, 94, "The 3DS has no video decoder.", C_GREY, 1);
    c_text(c, 8, 108, "Your phone sends the pictures", C_GREY, 1);
    c_text(c, 8, 122, "over Wi-Fi to this app.", C_GREY, 1);
    c_text(c, 8, 136, "Press L to see the address.", C_CYAN, 1);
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
        c_text(c, 48, 24, "v1.8", C_GREY, 1);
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
    case SCREEN_LIVE: live_draw_status(c); break;
    default: draw_bottom_feed(a, c); break;
    }
}
