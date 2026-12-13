// Software rasteriser for the extruded TikTok note. No GPU needed.
#pragma once
#include "draw.h"

typedef struct {
    float *zbuf;      // depth buffer, canvas w*h
    int w, h;
    float light[3];
} LogoRenderer;

int logo3d_init(LogoRenderer *r, Canvas *c);

// angle in radians (Y axis), tilt for the X axis, scale in pixels per model unit
void logo3d_draw(LogoRenderer *r, Canvas *c, float angle, float tilt, float scale,
                 int cx, int cy, float alpha_glow);

void logo3d_free(LogoRenderer *r);
