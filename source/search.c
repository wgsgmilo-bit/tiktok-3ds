#include "search.h"
#include <3ds.h>
#include <stdio.h>
#include <string.h>

// The feed lives in app.c. This copy must stay in the same order as app.c.
static const char *const s_author[] = {
    "daily3ds", "catwithdrum", "pixel.pantry", "street.static", "midnightcap",
    "blue.crt", "soapseller", "tinyguitar", "lorekeeper", "flashcardz",
};
static const char *const s_caption[] = {
    "this took me 4 hours in MS Paint and i would do it again",
    "my cat when the drum sample hits #fyp",
    "cooking a 3 course meal in a 240p kitchen",
    "pov: you found the good taco place (turn sound on)",
    "rating 3DS themes until i fall asleep",
    "the exact moment the bus does not come",
    "asmr: cutting soap about a very small problem",
    "guitar riff but every note is a system beep",
    "3DS lore nobody asked for (part 7 of 40)",
    "cleaning my sd card live. it is 4gb. it is full.",
};
#define SEARCH_POSTS ((int)(sizeof(s_author) / sizeof(s_author[0])))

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
    for (int i = 1; i <= SEARCH_POSTS; i++) {
        int cur = (app->index + i) % SEARCH_POSTS;
        if (holds(s_author[cur], text) || holds(s_caption[cur], text)) {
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
    snprintf(app->toast, sizeof(app->toast), "found @%s", s_author[hit]);
    app->toast_t = 2.6f;
    return 1;
}
