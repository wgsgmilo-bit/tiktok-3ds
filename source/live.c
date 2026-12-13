#include "live.h"
#include "app.h"
#include <3ds.h>
#include <turbojpeg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define MAX_JPEG (160 * 1024)

#include "cast_page.h"

static struct {
    int up;
    int running;
    volatile int starting;
    int shown;
    int serial;      // pictures received, so the decoder knows when to work
    int img_w, img_h;
    float fps;
    char err[64];
    char url[32];
} S;

static u32 *soc_buf;
static int srv_fd = -1;
static Thread srv_thread;
static volatile int srv_stop;
static LightLock frame_lock;
static unsigned char frame[MAX_JPEG];
static int frame_len;
static unsigned char rgb[400 * 240 * 3];
static tjhandle tj;

static void set_err(const char *s) {
    snprintf(S.err, sizeof(S.err), "%s", s);
    S.up = 0;
    S.starting = 0;
}

// The address can take a moment after socInit. Wait for it, and say so when
// Wi-Fi is off instead of showing 0.0.0.0 to the user.
static const char *lan_ip(void) {
    static char text[20];
    u32 ip = 0;
    for (int i = 0; i < 12; i++) {
        ip = gethostid();
        const unsigned char *b = (const unsigned char *)&ip;
        if ((b[0] | b[1] | b[2] | b[3]) != 0 && b[0] != 127) break;
        svcSleepThread(200 * 1000 * 1000LL);
    }
    const unsigned char *b = (const unsigned char *)&ip;
    if ((b[0] | b[1] | b[2] | b[3]) == 0 || b[0] == 127) return NULL;
    struct in_addr a;
    a.s_addr = ip;
    snprintf(text, sizeof(text), "%s", inet_ntoa(a));
    return text;
}

// ------------------------------------------------------------------- requests
static int read_request(int fd, char *head, int cap, int *head_len) {
    int got = 0;
    while (got < cap - 1) {
        int n = recv(fd, head + got, cap - 1 - got, 0);
        if (n <= 0) return -1;
        got += n;
        head[got] = 0;
        if (strstr(head, "\r\n\r\n")) break;
    }
    *head_len = got;
    return got > 0 ? 0 : -1;
}

static int header_int(const char *head, const char *name) {
    const char *p = strstr(head, name);
    if (!p) return -1;
    p += strlen(name);
    while (*p == ' ' || *p == '\t') p++;
    return atoi(p);
}

static void reply(int fd, const char *type, const char *body, int len) {
    char head[160];
    int n = snprintf(head, sizeof(head),
                     "HTTP/1.0 200 OK\r\nContent-Type: %s\r\nContent-Length: %d\r\n"
                     "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
                     type, len);
    send(fd, head, n, 0);
    if (body && len > 0) send(fd, body, len, 0);
}

static void reply_empty(int fd) {
    const char *r = "HTTP/1.0 200 OK\r\nContent-Length: 0\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";
    send(fd, r, strlen(r), 0);
}

static void serve_one(int fd) {
    char head[1024];
    int head_len = 0;
    if (read_request(fd, head, sizeof(head), &head_len) < 0) { close(fd); return; }

    int is_post = strncmp(head, "POST", 4) == 0;
    int is_frame = strncmp(head, "POST /f", 7) == 0 || strncmp(head, "PUT /f", 6) == 0;

    if (is_frame && is_post) {
        int want = header_int(head, "Content-Length:");
        char *body = strstr(head, "\r\n\r\n");
        int have = body ? head_len - (int)((body + 4) - head) : 0;
        if (have < 0) have = 0;
        if (want <= 0 || want > MAX_JPEG) { reply_empty(fd); close(fd); return; }

        static unsigned char tmp[MAX_JPEG];
        if (have > want) have = want;
        memcpy(tmp, body + 4, have);
        while (have < want) {
            int n = recv(fd, tmp + have, want - have, 0);
            if (n <= 0) break;
            have += n;
        }
        if (have == want) {
            LightLock_Lock(&frame_lock);
            memcpy(frame, tmp, want);
            frame_len = want;
            S.shown++;
            S.serial++;
            LightLock_Unlock(&frame_lock);
        }
        reply_empty(fd);
        close(fd);
        return;
    }

    if (!is_post) {
        reply(fd, "text/html; charset=utf-8", cast_page, (int)sizeof(cast_page) - 1);
        close(fd);
        return;
    }

    reply_empty(fd);
    close(fd);
}

static void server_main(void *arg) {
    (void)arg;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { set_err("no socket"); return; }

    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons(PORT);
    sa.sin_addr.s_addr = INADDR_ANY;

    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) { close(fd); set_err("cannot open port 8080"); return; }
    if (listen(fd, 4) < 0) { close(fd); set_err("cannot listen"); return; }
    srv_fd = fd;
    S.running = 1;
    S.starting = 0;

    while (!srv_stop) {
        struct sockaddr_in from;
        socklen_t fl = sizeof(from);
        int c = accept(fd, (struct sockaddr *)&from, &fl);
        if (c < 0) {
            if (srv_stop) break;
            continue;
        }
        serve_one(c);
    }

    close(fd);
    srv_fd = -1;
    S.running = 0;
    S.starting = 0;
}

// ---------------------------------------------------------------------- draw
static unsigned char work[MAX_JPEG];

static int decode_frame(void) {
    int len;
    LightLock_Lock(&frame_lock);
    len = frame_len;
    if (len > 0) memcpy(work, frame, len);
    LightLock_Unlock(&frame_lock);
    if (len <= 0) return 0;

    int w = 0, h = 0, sub = 0, cs = 0;
    if (tjDecompressHeader3(tj, work, (unsigned long)len, &w, &h, &sub, &cs) < 0) { set_err("not a jpeg"); return 0; }
    if (w <= 0 || h <= 0 || w > 400 || h > 300) { set_err("picture too big"); return 0; }
    if (tjDecompress2(tj, work, (unsigned long)len, rgb, w, 0, h, TJPF_RGB, TJFLAG_FASTDCT) < 0) { set_err("cannot decode"); return 0; }
    S.img_w = w;
    S.img_h = h;
    return 1;
}

static void blit_frame(Canvas *c) {
    int w = S.img_w, h = S.img_h;
    if (w <= 0 || h <= 0) return;

    float scale = (float)c->w / (float)w;
    float sy = (float)c->h / (float)h;
    if (sy < scale) scale = sy;
    int dw = (int)(w * scale), dh = (int)(h * scale);
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    int ox = (c->w - dw) / 2, oy = (c->h - dh) / 2;

    for (int y = 0; y < dh; y++) {
        int src_y = (int)(y / scale);
        if (src_y >= h) src_y = h - 1;
        const unsigned char *row = rgb + (src_y * w) * 3;
        uint16_t *dst = c->px + (oy + y) * c->w + ox;
        for (int x = 0; x < dw; x++) {
            int src_x = (int)(x / scale);
            const unsigned char *p = row + src_x * 3;
            dst[x] = (uint16_t)(((p[0] >> 3) << 11) | ((p[1] >> 2) << 5) | (p[2] >> 3));
        }
    }
}

void live_draw(Canvas *c) {
    c_clear(c, C_BLACK);
    if (frame_len <= 0 || !tj) return;

    static int decoded_serial = -1;
    if (S.serial != decoded_serial) {
        if (decode_frame()) decoded_serial = S.serial;
    }
    if (S.img_w > 0) blit_frame(c);

    char line[72];
    snprintf(line, sizeof(line), "phone pictures  %dx%d  %d sent", S.img_w, S.img_h, S.shown);
    c_rect_blend(c, 0, 0, c->w, 14, C_BLACK, 170);
    c_text(c, 6, 4, line, C_WHITE, 1);
}

void live_draw_status(Canvas *c) {
    c_clear(c, C_BLACK);
    c_text(c, 8, 8, "Real clips from your phone", C_WHITE, 2);
    if (S.starting) {
        c_text(c, 8, 40, "Starting the phone host...", C_CYAN, 1);
        c_text(c, 8, 56, "This takes a few seconds.", C_GREY, 1);
        c_text(c, 8, 84, "Keep Wi-Fi on and stay on", C_GREY, 1);
        c_text(c, 8, 98, "the same network as the phone.", C_GREY, 1);
        c_text(c, 8, 196, "B back to the feed.", C_GREY, 1);
        return;
    }
    if (!S.running) {
        c_text(c, 8, 36, "Server not started.", C_PINK, 1);
        if (S.err[0]) c_text_clip(c, 8, 52, c->w - 16, S.err, C_GREY, 1);
        c_text(c, 8, 84, "Check that Wi-Fi is on,", C_GREY, 1);
        c_text(c, 8, 98, "then press L again.", C_GREY, 1);
        c_text(c, 8, 130, "B back to the feed.", C_GREY, 1);
        return;
    }
    c_text(c, 8, 34, "Open this in your phone browser:", C_GREY, 1);
    c_round_rect(c, 8, 48, c->w - 16, 26, 6, C_DARK);
    c_outline(c, 8, 48, c->w - 16, 26, 6, C_CYAN);
    c_text(c, 16, 56, S.url, C_CYAN, 2);
    c_text(c, 8, 84, "1. Type the address in the page", C_WHITE, 1);
    c_text(c, 8, 98, "   or in the Android app.", C_WHITE, 1);
    c_text(c, 8, 112, "2. Press Play. The phone gets", C_WHITE, 1);
    c_text(c, 8, 126, "   real clips from Hugging Face.", C_WHITE, 1);
    c_text(c, 8, 148, "The phone does the hard work.", C_GREY, 1);
    c_text(c, 8, 160, "The 3DS only shows pictures,", C_GREY, 1);
    c_text(c, 8, 172, "so the clip is not smooth.", C_GREY, 1);
    char buf[64];
    snprintf(buf, sizeof(buf), "pictures received: %d", S.shown);
    c_text(c, 8, 196, buf, C_PINK, 1);
    c_text(c, 8, 218, "B back to the feed.", C_GREY, 1);
}

// ---------------------------------------------------------------------- api
const char *live_url(void) { return S.url; }

int live_start(void) {
    if (S.running || S.starting) return 1;
    S.starting = 1;
    S.err[0] = 0;
    S.shown = 0;
    S.img_w = 0;
    S.img_h = 0;
    frame_len = 0;

    if (!soc_buf) {
        soc_buf = (u32 *)memalign(0x1000, 0x100000);
        if (!soc_buf) { set_err("no memory"); return 0; }
        if (R_FAILED(socInit(soc_buf, 0x100000))) { free(soc_buf); soc_buf = NULL; set_err("no network"); return 0; }
        LightLock_Init(&frame_lock);
        tj = tjInitDecompress();
        if (!tj) { free(soc_buf); soc_buf = NULL; set_err("no jpeg decoder"); return 0; }
    }

    const char *ip = lan_ip();
    if (!ip) { set_err("no Wi-Fi address - turn on Wi-Fi"); return 0; }

    snprintf(S.url, sizeof(S.url), "http://%s:%d/", ip, PORT);
    S.up = 1;
    srv_stop = 0;
    srv_thread = threadCreate(server_main, NULL, 32 * 1024, 0x30, -2, false);
    if (!srv_thread) { set_err("no thread"); return 0; }
    threadDetach(srv_thread);
    return 1;
}

int live_is_running(void) { return S.running; }
int live_is_starting(void) { return S.starting; }

// Start the host by itself, in the back, so the address is there before the
// user looks for it. The 3DS keeps drawing while socInit runs.
static void boot_host(void *arg) {
    (void)arg;
    live_start();
}

void live_autostart(void) {
    static int tried;
    if (tried) return;
    tried = 1;
    threadCreate(boot_host, NULL, 32 * 1024, 0x30, -2, true);
}

void live_stop(void) {
    srv_stop = 1;
    if (srv_fd >= 0) close(srv_fd);
    S.running = 0;
    S.up = 0;
}

void live_update(float dt) {
    (void)dt;   // the server thread stores pictures; live_draw decodes them
}
