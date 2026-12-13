#include <3ds.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "app.h"
#include "sound.h"
#include "draw.h"
#include "search.h"
#include "live.h"

static uint16_t top_px[400 * 240];
static uint16_t bot_px[320 * 240];

// The 3DS screens are portrait panels turned 90 degrees. The framebuffer is
// 240 pixels wide and 400 (top) or 320 (bottom) tall, so each screen column
// goes into one buffer row, bottom pixel first. Same mapping as libctru's
// console: buffer[x * 240 + (239 - y)].
static void blit_rotated(const uint16_t *src, int w, int h, uint16_t *fb) {
    for (int x = 0; x < w; x++) {
        const uint16_t *col = src + x;
        uint16_t *dst = fb + x * 240;
        for (int y = 0; y < h; y++)
            dst[239 - y] = col[y * w];
    }
}

// small note on the SD card, so a crash still leaves a trace of the last step
static void log_step(const char *s) {
    FILE *f = fopen("sdmc:/3ds/TikTok3DS-log.txt", "a");
    if (!f) return;
    fprintf(f, "%s\n", s);
    fclose(f);
}

static uint16_t *lock_fb(gfxScreen_t screen, gfx3dSide_t side) {
    uint16_t *fb = NULL;
    for (int attempt = 0; attempt < 3 && !fb; attempt++) {
        fb = (uint16_t *)gfxGetFramebuffer(screen, side, NULL, NULL);
        if (!fb) gspWaitForVBlank();
    }
    return fb;
}

static void present(const Canvas *top, const Canvas *bot);

// Write the name of the next step on both screens. If the app stops, the last
// label stays visible, so the fault point can be seen without the log file.
static void step(const Canvas *top, const Canvas *bot, const char *label) {
    Canvas t = *top, b = *bot;
    c_text_center(&t, 200, 150, label, C_GREY, 1);
    c_text_center(&b, 160, 130, label, C_GREY, 1);
    present(&t, &b);
}

static volatile int sound_up;

// The DSP can take a long time, or never answer. Do the sound work in its own
// thread, so the picture and the buttons keep working either way.
static void sound_thread(void *arg) {
    (void)arg;
    sound_up = sound_init();
}

// Shown when the sound chip did not start: the DSP firmware dump is missing.
static void draw_sound_hint(Canvas *c) {
    int y = c->h - 46;
    c_rect_blend(c, 0, y, c->w, 46, C_BLACK, 215);
    c_text(c, 8, y + 4, "No sound? Turn it on once:", C_PINK, 1);
    c_text(c, 8, y + 15, "Rosalina: L + Down + Select", C_WHITE, 1);
    c_text(c, 8, y + 26, "Misc. options -> Dump DSP firmware", C_WHITE, 1);
    c_text(c, 8, y + 37, "Then open this app again.", C_GREY, 1);
}

static void present(const Canvas *top, const Canvas *bot) {
    uint16_t *tfb = lock_fb(GFX_TOP, GFX_LEFT);
    uint16_t *bfb = lock_fb(GFX_BOTTOM, GFX_LEFT);
    if (tfb) blit_rotated(top->px, top->w, top->h, tfb);
    if (bfb) blit_rotated(bot->px, bot->w, bot->h, bfb);
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    log_step("start");
    gfxInitDefault();
    gfxSetScreenFormat(GFX_TOP, GSP_RGB565_OES);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGB565_OES);
    gfxSwapBuffersGpu();
    gspWaitForVBlank();
    log_step("graphics ok");

    Canvas top = { top_px, 400, 240 };
    Canvas bot = { bot_px, 320, 240 };

    static App app;

    // plain frame first: if the screen stays black, the fault is here
    c_clear(&top, rgb565(10, 10, 12));
    c_text_center(&top, 200, 96, "TikTok 3DS", C_WHITE, 2);
    c_text_center(&top, 200, 120, "screen test 3", C_CYAN, 1);
    c_clear(&bot, rgb565(10, 10, 12));
    c_text_center(&bot, 160, 100, "starting up", C_GREY, 1);
    present(&top, &bot);
    log_step("test frame ok");

    step(&top, &bot, "step 1: app init");
    app_init(&app, &top);
    log_step("app init ok");

    step(&top, &bot, "step 2: first frame");
    app_draw_top(&app, &top);
    app_draw_bottom(&app, &bot);
    present(&top, &bot);
    log_step("app frame ok");

    // phone host starts in the back, before anyone presses a key
    live_autostart();
    log_step("phone host ask");

    threadCreate(sound_thread, NULL, 32 * 1024, 0x30, -2, true);
    log_step("sound thread started");

    u64 last = osGetTime();
    int last_index = -1;
    int last_screen = app.screen;

    while (aptMainLoop()) {
        static int chimed = 0;
        if (!chimed && sound_up) {
            sound_boot_chime();
            chimed = 1;
        }
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) break;

        if (down & KEY_SELECT) search_posts(&app);

        static u64 start_ms = 0;
        if (!start_ms) start_ms = osGetTime();
        u64 up_ms = osGetTime() - start_ms;
        int show_hint = !sound_up && up_ms > 4000 && up_ms < 12000;

        Input in = { 0 };
        if (down & KEY_DUP) in.pressed |= BTN_UP;
        if (down & KEY_DDOWN) in.pressed |= BTN_DOWN;
        if (down & KEY_DLEFT) in.pressed |= BTN_LEFT;
        if (down & KEY_DRIGHT) in.pressed |= BTN_RIGHT;
        if (down & KEY_A) in.pressed |= BTN_A;
        if (down & KEY_B) in.pressed |= BTN_B;
        if (down & KEY_X) in.pressed |= BTN_X;
        if (down & KEY_Y) in.pressed |= BTN_Y;
        if (down & KEY_L) in.pressed |= BTN_L;

        u64 now = osGetTime();
        float dt = (float)(now - last) / 1000.0f;
        last = now;
        if (dt <= 0.0f) dt = 1.0f / 60.0f;

        int was_screen = app.screen;
        app_input(&app, in);
        app_update(&app, dt);

        if (app.index != last_index && last_index >= 0) sound_swipe();
        if (app.screen != was_screen) sound_click();
        if (app.screen == SCREEN_FEED && was_screen == SCREEN_BOOT) sound_click();
        last_index = app.index;
        (void)last_screen;

        app_draw_top(&app, &top);
        app_draw_bottom(&app, &bot);
        if (show_hint) draw_sound_hint(&bot);
        present(&top, &bot);
    }

    app_free(&app);
    sound_exit();
    gfxExit();
    return 0;
}
