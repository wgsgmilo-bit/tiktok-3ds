#include "logo3d.h"
#include "logo_mesh.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define ZFAR 6.0f

int logo3d_init(LogoRenderer *r, Canvas *c) {
    r->w = c->w;
    r->h = c->h;
    r->zbuf = (float *)malloc(sizeof(float) * (size_t)(c->w * c->h));
    if (!r->zbuf) return 0;
    r->light[0] = 0.34f;
    r->light[1] = -0.42f;
    r->light[2] = -0.84f;
    return 1;
}

void logo3d_free(LogoRenderer *r) {
    free(r->zbuf);
    r->zbuf = NULL;
}

typedef struct { float x, y, z; } V3;

static inline V3 rot_y(V3 p, float a) {
    float s = sinf(a), c = cosf(a);
    return (V3){ p.x * c + p.z * s, p.y, -p.x * s + p.z * c };
}

static inline V3 rot_x(V3 p, float a) {
    float s = sinf(a), c = cosf(a);
    return (V3){ p.x, p.y * c - p.z * s, p.y * s + p.z * c };
}

static void pass(Canvas *c, LogoRenderer *r, float angle, float tilt, float scale,
                 float ox, float oy, float depth_bias, uint16_t base_color, int bias_pixels_x,
                 int bias_pixels_y) {
    static V3 view[LOGO_VERT_COUNT];
    static float sx[LOGO_VERT_COUNT], sy[LOGO_VERT_COUNT], sz[LOGO_VERT_COUNT];

    float cx = c->w / 2.0f + ox + bias_pixels_x;
    float cy = c->h / 2.0f + oy + bias_pixels_y;
    float fov = 520.0f;

    for (int i = 0; i < LOGO_VERT_COUNT; i++) {
        V3 p = { logo_verts[i][0], -logo_verts[i][1], logo_verts[i][2] };
        p = rot_y(p, angle);
        p = rot_x(p, tilt);
        p.z += 3.4f + depth_bias;                    // camera distance
        view[i] = p;
        float iz = 1.0f / (p.z > 0.05f ? p.z : 0.05f);
        sx[i] = cx + p.x * scale * fov * iz * 0.01f;
        sy[i] = cy + p.y * scale * fov * iz * 0.01f;
        sz[i] = iz;
    }

    V3 L = { r->light[0], r->light[1], r->light[2] };

    for (int t = 0; t < LOGO_TRI_COUNT; t++) {
        int ia = logo_tris[t][0], ib = logo_tris[t][1], ic = logo_tris[t][2];
        float ax = sx[ia], ay = sy[ia], bx = sx[ib], by = sy[ib], cx2 = sx[ic], cy2 = sy[ic];

        // no winding cull: the z-buffer resolves front and back, so a mesh with
        // either winding still renders correctly
        float area = (bx - ax) * (cy2 - ay) - (by - ay) * (cx2 - ax);
        if (fabsf(area) < 0.01f) continue;

        // normal in view space for shading
        V3 e1 = { view[ib].x - view[ia].x, view[ib].y - view[ia].y, view[ib].z - view[ia].z };
        V3 e2 = { view[ic].x - view[ia].x, view[ic].y - view[ia].y, view[ic].z - view[ia].z };
        V3 n = { e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x };
        float len = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len < 1e-6f) continue;
        n.x /= len; n.y /= len; n.z /= len;
        if (n.z > 0) { n.x = -n.x; n.y = -n.y; n.z = -n.z; }

        float d = n.x * L.x + n.y * L.y + n.z * L.z;
        if (d < 0) d = 0;
        float lit = 0.62f + 0.55f * d;
        if (lit > 1.0f) lit = 1.0f;

        int ar = (base_color >> 11) & 31, ag = (base_color >> 5) & 63, ab = base_color & 31;
        int rr = (int)(ar * lit); if (rr > 31) rr = 31;
        int rg = (int)(ag * lit); if (rg > 63) rg = 63;
        int rb = (int)(ab * lit); if (rb > 31) rb = 31;
        uint16_t color = (uint16_t)((rr << 11) | (rg << 5) | rb);

        int minx = (int)fminf(ax, fminf(bx, cx2));
        int maxx = (int)ceilf(fmaxf(ax, fmaxf(bx, cx2)));
        int miny = (int)fminf(ay, fminf(by, cy2));
        int maxy = (int)ceilf(fmaxf(ay, fmaxf(by, cy2)));
        if (minx < 0) minx = 0;
        if (miny < 0) miny = 0;
        if (maxx >= c->w) maxx = c->w - 1;
        if (maxy >= c->h) maxy = c->h - 1;
        if (minx > maxx || miny > maxy) continue;

        float inv = 1.0f / (area == 0 ? 1e-6f : area);
        for (int y = miny; y <= maxy; y++) {
            for (int x = minx; x <= maxx; x++) {
                float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((bx - px) * (cy2 - py) - (by - py) * (cx2 - px)) * inv;
                float w1 = ((cx2 - px) * (ay - py) - (cy2 - py) * (ax - px)) * inv;
                float w2 = 1.0f - w0 - w1;
                if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                float z = w0 * sz[ia] + w1 * sz[ib] + w2 * sz[ic];
                int idx = y * c->w + x;
                if (z > r->zbuf[idx]) {
                    r->zbuf[idx] = z;
                    c->px[idx] = color;
                }
            }
        }
    }
}

void logo3d_draw(LogoRenderer *r, Canvas *c, float angle, float tilt, float scale,
                 int cx, int cy, float alpha_glow) {
    if (r->w != c->w || r->h != c->h) {
        free(r->zbuf);
        r->w = c->w;
        r->h = c->h;
        r->zbuf = (float *)malloc(sizeof(float) * (size_t)(c->w * c->h));
    }
    int n = c->w * c->h;
    for (int i = 0; i < n; i++) r->zbuf[i] = 0.0f;

    (void)alpha_glow;
    // cyan and pink copies sit slightly behind and offset: the glitch look
    pass(c, r, angle, tilt, scale, (float)cx - c->w / 2.0f, (float)cy - c->h / 2.0f, 0.10f, C_CYAN, -3, 2);
    pass(c, r, angle, tilt, scale, (float)cx - c->w / 2.0f, (float)cy - c->h / 2.0f, 0.08f, C_PINK, 3, -2);
    pass(c, r, angle, tilt, scale, (float)cx - c->w / 2.0f, (float)cy - c->h / 2.0f, 0.0f, rgb565(250, 250, 252), 0, 0);
}
