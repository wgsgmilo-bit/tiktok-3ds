#include <3ds.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "app.h"
#include "sound.h"
#include "draw.h"

static uint16_t top_px[400 * 240];
static uint16_t bot_px[320 * 240];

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

    gfxInitDefault();
    gfxSetScreenFormat(GFX_TOP, GSP_RGB565_OES);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGB565_OES);

    sound_init();

    Canvas top = { top_px, 400, 240 };
    Canvas bot = { bot_px, 320, 240 };

    static App app;
    app_init(&app, &top);
    sound_boot_chime();

    u64 last = osGetTime();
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
        if (tfb) memcpy(tfb, top.px, sizeof(top_px));
        if (bfb) memcpy(bfb, bot.px, sizeof(bot_px));

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    app_free(&app);
    sound_exit();
    gfxExit();
    return 0;
}
