#pragma once
#include "draw.h"

// The 3DS serves a small page over Wi-Fi. The phone opens it, picks a video,
// and the phone browser sends pictures back. The 3DS only shows the pictures.
int live_start(void);
void live_stop(void);
void live_update(float dt);
void live_draw(Canvas *c);
void live_draw_status(Canvas *c);
const char *live_url(void);
int live_is_running(void);
int live_is_starting(void);
void live_autostart(void);
