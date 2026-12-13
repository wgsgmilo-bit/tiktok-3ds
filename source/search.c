#include "search.h"
#include "feed.h"
#include <3ds.h>
#include <stdio.h>
#include <string.h>

static int lower(int c) {
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static int holds(const char *hay, const char *needle) {
    if (!needle[0]) return 1;
    for (const char *p = hay; *p; p++) {
        const char *a = p, *b = needle;
        while (*a && *b && lower((unsigned char)*a) == lower((unsigned char)*b)) {
            a++;
            b++;
        }
        if (!*b) return 1;
    }
    return 0;
}

int search_posts(App *app) {
    SwkbdState kb;
    char text[40];
    text[0] = 0;

    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, 32);
    swkbdSetHintText(&kb, "Search posts");
    swkbdSetButton(&kb, SWKBD_BUTTON_LEFT, "Cancel", false);
    swkbdSetButton(&kb, SWKBD_BUTTON_RIGHT, "Search", true);
    if (swkbdInputText(&kb, text, sizeof(text)) != SWKBD_BUTTON_RIGHT) return 0;
    if (!text[0]) return 0;

    int hit = -1;
    for (int i = 1; i <= feed_post_count; i++) {
        int cur = (app->index + i) % feed_post_count;
        if (holds(feed_posts[cur].caption, text) || holds(feed_posts[cur].author, text)) {
            hit = cur;
            break;
        }
    }

    if (hit < 0) {
        snprintf(app->toast, sizeof(app->toast), "no post says \"%s\"", text);
        app->toast_t = 2.6f;
        return -1;
    }

    app->screen = SCREEN_FEED;
    app->index = hit;
    app->t = 0.0f;
    app->buffer = 0.0f;
    app->stalled = 1;
    app->loading = 1;
    app->load_t = 0.0f;
    app->loaded_index = -1;
    snprintf(app->toast, sizeof(app->toast), "found post %d", hit + 1);
    app->toast_t = 2.6f;
    return 1;
}
