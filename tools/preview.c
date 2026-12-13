// Desktop preview: runs the real app code and dumps frames as PPM images.
//   ./build/preview shots out/shots   -> one image pair per screen
//   ./build/preview tour  out/tour    -> 12 s of scripted play, every 50 frames
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../source/app.h"
#include "../source/draw.h"

static void write_ppm(const char *path, Canvas *c) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", c->w, c->h);
    for (int i = 0; i < c->w * c->h; i++) {
        unsigned v = c->px[i];
        unsigned r = ((v >> 11) & 31) * 255 / 31;
        unsigned g = ((v >> 5) & 63) * 255 / 63;
        unsigned b = (v & 31) * 255 / 31;
        fputc((int)r, f);
        fputc((int)g, f);
        fputc((int)b, f);
    }
    fclose(f);
}

static void pair(App *a, Canvas *top, Canvas *bot, const char *dir, const char *name) {
    char path[512];
    app_draw_top(a, top);
    app_draw_bottom(a, bot);
    snprintf(path, sizeof(path), "%s/%s_top.ppm", dir, name);
    write_ppm(path, top);
    snprintf(path, sizeof(path), "%s/%s_bot.ppm", dir, name);
    write_ppm(path, bot);
    printf("wrote %s/%s_{top,bot}.ppm\n", dir, name);
}

static void run(App *a, float seconds) {
    int frames = (int)(seconds * 60.0f);
    for (int i = 0; i < frames; i++) app_update(a, 1.0f / 60.0f);
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "shots";
    const char *dir = argc > 2 ? argv[2] : "out/shots";

    Canvas top = { calloc(400 * 240, sizeof(uint16_t)), 400, 240 };
    Canvas bot = { calloc(320 * 240, sizeof(uint16_t)), 320, 240 };
    static App app;

    if (!strcmp(mode, "tour")) {
        app_init(&app, &top);
        char path[512];
        for (int f = 0; f < 900; f++) {
            Input in = { 0 };
            if (f == 180) in.pressed = BTN_A;
            if (f == 400) in.pressed = BTN_DOWN;
            if (f == 520) in.pressed = BTN_X;
            if (f == 600) in.pressed = BTN_Y;
            app_input(&app, in);
            app_update(&app, 1.0f / 60.0f);
            if (f % 50 == 0) {
                snprintf(path, sizeof(path), "%s/f%03d_top.ppm", dir, f);
                write_ppm(path, &top);
                snprintf(path, sizeof(path), "%s/f%03d_bot.ppm", dir, f);
                write_ppm(path, &bot);
            }
            app_draw_top(&app, &top);
            app_draw_bottom(&app, &bot);
        }
        printf("tour frames in %s\n", dir);
        return 0;
    }

    // stable screenshots
    app_init(&app, &top);
    run(&app, 0.55f);
    pair(&app, &top, &bot, dir, "01_boot");

    app.screen = SCREEN_FEED;
    app.index = 1;
    app.t = 3.4f;
    app.buffer = 2.6f;
    app.stalled = 0;
    app.quality = Q_240;
    app.toast_t = 0;
    pair(&app, &top, &bot, dir, "02_feed");

    app.stalled = 1;
    app.buffer = 0.4f;
    app.quality = Q_AUTO;
    app.toast_t = 2.0f;
    snprintf(app.toast, sizeof(app.toast), "144p - high quality not available");
    pair(&app, &top, &bot, dir, "03_buffering");

    app.screen = SCREEN_COMMENTS;
    app.toast_t = 0;
    pair(&app, &top, &bot, dir, "04_comments");

    app.screen = SCREEN_QUALITY;
    app.menu_sel = Q_AUTO;
    pair(&app, &top, &bot, dir, "05_quality");

    app.screen = SCREEN_DETAILS;
    pair(&app, &top, &bot, dir, "06_about");

    app_free(&app);
    return 0;
}
