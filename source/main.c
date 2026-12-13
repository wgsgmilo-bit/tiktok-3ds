#include <3ds.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "app.h"
#include "sound.h"
#include "draw.h"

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

    sound_init();
    log_step("sound ok");

    Canvas top = { top_px, 400, 240 };
    Canvas bot = { bot_px, 320, 240 };

    static App app;
    app_init(&app, &top);
    sound_boot_chime();

    u64 last = osGetTime();
    int logged_frame = 0;
    int last_index = -1;
    int last_screen = app.screen;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) break;

        Input in = { 0 };
        if (down & KEY_DUP) in.pressed |= BTN_UP;
        if (down & KEY_DDOWN) in.pressed |= BTN_DOWN;
        if (down & KEY_DLEFT) in.pressed |= BTN_LEFT;
        if (down & KEY_DRIGHT) in.pressed |= BTN_RIGHT;
        if (down & KEY_A) in.pressed |= BTN_A;
        if (down & KEY_B) in.pressed |= BTN_B;
        if (down & KEY_X) in.pressed |= BTN_X;
        if (down & KEY_Y) in.pressed |= BTN_Y;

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

        uint16_t *tfb = lock_fb(GFX_TOP, GFX_LEFT);
        uint16_t *bfb = lock_fb(GFX_BOTTOM, GFX_LEFT);
        if (tfb && !logged_frame) { log_step("first frame ok"); logged_frame = 1; }
        if (tfb) blit_rotated(top.px, top.w, top.h, tfb);
        if (bfb) blit_rotated(bot.px, bot.w, bot.h, bfb);

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    app_free(&app);
    sound_exit();
    gfxExit();
    return 0;
}
