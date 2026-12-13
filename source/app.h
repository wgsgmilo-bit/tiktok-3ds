#pragma once
#include "draw.h"
#include "logo3d.h"

#define BTN_UP    0x001
#define BTN_DOWN  0x002
#define BTN_LEFT  0x004
#define BTN_RIGHT 0x008
#define BTN_A     0x010
#define BTN_B     0x020
#define BTN_X     0x040
#define BTN_Y     0x080
#define BTN_START 0x100
#define BTN_L     0x200

typedef struct {
    unsigned pressed;   // BTN_* bits, this frame
} Input;

enum { SCREEN_BOOT = 0, SCREEN_FEED, SCREEN_COMMENTS, SCREEN_QUALITY, SCREEN_DETAILS, SCREEN_LIVE };

enum { Q_240 = 0, Q_144 = 1, Q_AUTO = 2 };

typedef struct {
    const char *author;
    const char *caption;
    const char *music;
    long likes, comments, shares;
    int pal_top, pal_bot;
    int scene;
    float duration;
} Post;

typedef struct {
    int screen;
    int quality;          // Q_*
    int index;            // current post
    int menu_sel;

    float anim;           // global seconds
    float boot_t;
    float t;              // playback position in current clip
    float buffer;         // seconds of video in the buffer
    float net_kbps;
    float switch_timer;
    float toast_t;
    char toast[64];
    int stalled;
    int ended;            // 1 when this clip reached its end; waits for DOWN
    int loading;          // 1 while the current video is being prepared
    float load_t;
    int loaded_index;     // post that is fully loaded, -1 if none
    int switches;
    int likes_tapped;
    int shown_warning;
    float fade;

    LogoRenderer logo;
} App;

void app_init(App *a, Canvas *top);
void app_input(App *a, Input in);
void app_update(App *a, float dt);
void app_draw_top(App *a, Canvas *c);
void app_draw_bottom(App *a, Canvas *c);
void app_free(App *a);
const char *app_quality_name(int q);
