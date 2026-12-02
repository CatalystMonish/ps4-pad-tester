// PAD TESTER - DualShock 4 tester homebrew for PS4 (OpenOrbis toolchain).
//
// Copyright (C) 2026 PS4 Pad Tester contributors. Licensed under GPL-3.0 (see LICENSE).
//
// Shows: both sticks (live dot, trail, deadzone, circularity outline, raw + centre offset),
// L2/R2 analog bars, a 16-button checklist, touchpad fingers, motion sensors.
// Rumble: hold L1+R1 and squeeze L2 (big motor) / R2 (small motor).
// Hold OPTIONS 2 s to reset the checklist, trails and circularity.
// Exit with the PS button like any app.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sstream>

#include <orbis/Pad.h>
#include <orbis/UserService.h>

#include "openorbis/graphics.h"
#include "openorbis/log.h"

#define W 1920
#define H 1080

std::stringstream debugLogStream;

static Scene2D *g;

// ---------------------------------------------------------------- drawing

static const Color BG = {16, 18, 24};
static const Color PANEL = {28, 32, 42};
static const Color LINE = {60, 68, 86};
static const Color DIM = {120, 128, 146};
static const Color TEXT = {226, 230, 238};
static const Color ACCENT = {64, 140, 255};
static const Color GOOD = {70, 214, 120};
static const Color WARN = {255, 190, 60};
static const Color BAD = {240, 80, 80};

static inline void px(int x, int y, Color c)
{
    if (x >= 0 && y >= 0 && x < W && y < H)
        g->DrawPixel(x, y, c);
}

static void rect(int x, int y, int w, int h, Color c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    if (w > 0 && h > 0)
        g->DrawRectangle(x, y, w, h, c);
}

static void frame(int x, int y, int w, int h, int t, Color c)
{
    rect(x, y, w, t, c);
    rect(x, y + h - t, w, t, c);
    rect(x, y, t, h, c);
    rect(x + w - t, y, t, h, c);
}

static void disc(int cx, int cy, int r, Color c)
{
    for (int dy = -r; dy <= r; dy++) {
        int dx = (int)sqrtf((float)(r * r - dy * dy));
        rect(cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}

static void ring(int cx, int cy, int r, int t, Color c)
{
    int ro = r * r, ri = (r - t) * (r - t);
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= ro && d >= ri)
                px(cx + dx, cy + dy, c);
        }
}

static void line(int x0, int y0, int x1, int y1, int t, Color c)
{
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int n = dx > dy ? dx : dy;
    if (n == 0) n = 1;
    for (int i = 0; i <= n; i++) {
        int x = x0 + (x1 - x0) * i / n, y = y0 + (y1 - y0) * i / n;
        rect(x - t / 2, y - t / 2, t, t, c);
    }
}

// 5x7 bitmap font, one byte per row, low 5 bits used.
static const uint8_t *glyph(char ch)
{
    static const uint8_t blank[7] = {0};
    static const struct { char c; uint8_t r[7]; } F[] = {
        {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}}, {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
        {'2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}}, {'3', {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}},
        {'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}}, {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
        {'6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}}, {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
        {'8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}}, {'9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
        {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
        {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}}, {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
        {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}}, {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
        {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}}, {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}}, {'J', {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}},
        {'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}}, {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
        {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}}, {'N', {0x11,0x11,0x19,0x15,0x13,0x11,0x11}},
        {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
        {'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}}, {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
        {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}}, {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
        {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
        {'W', {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}}, {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
        {'Y', {0x11,0x11,0x11,0x0A,0x04,0x04,0x04}}, {'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},
        {':', {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}}, {'.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}},
        {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}}, {'/', {0x01,0x01,0x02,0x04,0x08,0x10,0x10}},
        {'%', {0x18,0x19,0x02,0x04,0x08,0x13,0x03}}, {'(', {0x02,0x04,0x08,0x08,0x08,0x04,0x02}},
        {')', {0x08,0x04,0x02,0x02,0x02,0x04,0x08}}, {'+', {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}},
        {'=', {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}}, {',', {0x00,0x00,0x00,0x00,0x0C,0x04,0x08}},
        {'>', {0x08,0x04,0x02,0x01,0x02,0x04,0x08}}, {'<', {0x02,0x04,0x08,0x10,0x08,0x04,0x02}},
        {'!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04}}, {'|', {0x04,0x04,0x04,0x04,0x04,0x04,0x04}},
    };
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    for (unsigned i = 0; i < sizeof(F) / sizeof(F[0]); i++)
        if (F[i].c == ch) return F[i].r;
    return blank;
}

static int text(int x, int y, int s, Color c, const char *str)
{
    for (; *str; str++, x += 6 * s) {
        const uint8_t *r = glyph(*str);
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (r[row] & (0x10 >> col))
                    rect(x + col * s, y + row * s, s, s, c);
    }
    return x;
}

static int textw(int s, const char *str) { return (int)strlen(str) * 6 * s - s; }

static void textc(int cx, int y, int s, Color c, const char *str) { text(cx - textw(s, str) / 2, y, s, c, str); }

static void panel(int x, int y, int w, int h, const char *title)
{
    rect(x, y, w, h, PANEL);
    frame(x, y, w, h, 2, LINE);
    if (title) text(x + 20, y + 18, 3, DIM, title);
}

// ---------------------------------------------------------------- stick state

#define TRAIL 90
#define BUCKETS 64

struct StickView {
    int tx[TRAIL], ty[TRAIL], head;
    float maxR[BUCKETS];  // furthest normalised radius seen per angle bucket
    float idleMax;        // largest centre offset seen while "released" (drift indicator)
    void reset() { head = 0; for (int i = 0; i < TRAIL; i++) tx[i] = ty[i] = 128; for (int i = 0; i < BUCKETS; i++) maxR[i] = 0; idleMax = 0; }
};

static void drawStick(StickView &v, int cx, int cy, const char *name, stick s, int deadzone, bool pressed)
{
    const int R = 230;
    char buf[96];

    panel(cx - R - 40, cy - R - 90, 2 * R + 80, 2 * R + 230, name);

    float nx = (s.x - 127.5f) / 127.5f, ny = (s.y - 127.5f) / 127.5f;
    float r = sqrtf(nx * nx + ny * ny);
    if (r > 1.5f) r = 1.5f;

    v.tx[v.head] = s.x; v.ty[v.head] = s.y; v.head = (v.head + 1) % TRAIL;
    if (r > 0.05f) {
        int b = (int)((atan2f(ny, nx) + (float)M_PI) / (2 * (float)M_PI) * BUCKETS) % BUCKETS;
        if (r > v.maxR[b]) v.maxR[b] = r;
    }

    // base
    disc(cx, cy, R, BG);
    ring(cx, cy, R, 3, LINE);
    rect(cx - R, cy, 2 * R, 1, LINE);
    rect(cx, cy - R, 1, 2 * R, LINE);
    int dz = deadzone > 0 ? deadzone * R / 128 : 0;
    if (dz > 0) ring(cx, cy, dz, 2, WARN);

    // circularity outline
    int pxp = 0, pyp = 0, fx = 0, fy = 0, seen = 0;
    float sum = 0;
    for (int i = 0; i <= BUCKETS; i++) {
        int b = i % BUCKETS;
        if (v.maxR[b] <= 0) { pxp = 0; continue; }
        float a = ((b + 0.5f) / BUCKETS) * 2 * (float)M_PI - (float)M_PI;
        int x = cx + (int)(cosf(a) * v.maxR[b] * R), y = cy + (int)(sinf(a) * v.maxR[b] * R);
        if (i < BUCKETS) { sum += v.maxR[b]; seen++; }
        if (pxp) line(pxp, pyp, x, y, 2, ACCENT);
        if (i == 0) { fx = x; fy = y; }
        pxp = x; pyp = y;
    }
    (void)fx; (void)fy;

    // trail + dot
    for (int i = 0; i < TRAIL; i++) {
        int k = (v.head + i) % TRAIL;
        int x = cx + (v.tx[k] - 128) * R / 128, y = cy + (v.ty[k] - 128) * R / 128;
        uint8_t f = (uint8_t)(40 + i * 120 / TRAIL);
        rect(x - 2, y - 2, 4, 4, Color{(uint8_t)(f / 3), (uint8_t)(f / 2), f});
    }
    int dx = cx + (s.x - 128) * R / 128, dy = cy + (s.y - 128) * R / 128;
    line(cx, cy, dx, dy, 3, DIM);
    disc(dx, dy, 18, pressed ? GOOD : TEXT);

    // numbers
    int ty = cy + R + 30;
    snprintf(buf, sizeof buf, "RAW X %3d  Y %3d", s.x, s.y);
    textc(cx, ty, 3, TEXT, buf);
    snprintf(buf, sizeof buf, "OFFSET %+4d %+4d   %3d%%", s.x - 128, s.y - 128, (int)(r * 100));
    textc(cx, ty + 36, 3, TEXT, buf);

    if (r < 0.25f && r > v.idleMax) v.idleMax = r;
    Color dc = v.idleMax < 0.06f ? GOOD : v.idleMax < 0.12f ? WARN : BAD;
    snprintf(buf, sizeof buf, "REST DRIFT %d%%", (int)(v.idleMax * 100));
    text(cx - R - 10, ty + 80, 3, dc, buf);
    if (seen > 8) {
        snprintf(buf, sizeof buf, "CIRCLE %d%%", (int)(sum / seen * 100));
        text(cx + 40, ty + 80, 3, ACCENT, buf);
    } else {
        text(cx + 40, ty + 80, 3, DIM, "SPIN STICK");
    }
}

// ---------------------------------------------------------------- buttons

struct Btn { uint32_t mask; const char *name; };
static const Btn BTNS[] = {
    {ORBIS_PAD_BUTTON_UP, "UP"}, {ORBIS_PAD_BUTTON_DOWN, "DOWN"}, {ORBIS_PAD_BUTTON_LEFT, "LEFT"}, {ORBIS_PAD_BUTTON_RIGHT, "RIGHT"},
    {ORBIS_PAD_BUTTON_TRIANGLE, "TRIANGLE"}, {ORBIS_PAD_BUTTON_CIRCLE, "CIRCLE"}, {ORBIS_PAD_BUTTON_CROSS, "CROSS"}, {ORBIS_PAD_BUTTON_SQUARE, "SQUARE"},
    {ORBIS_PAD_BUTTON_L1, "L1"}, {ORBIS_PAD_BUTTON_R1, "R1"}, {ORBIS_PAD_BUTTON_L2, "L2"}, {ORBIS_PAD_BUTTON_R2, "R2"},
    {ORBIS_PAD_BUTTON_L3, "L3"}, {ORBIS_PAD_BUTTON_R3, "R3"}, {ORBIS_PAD_BUTTON_OPTIONS, "OPTIONS"}, {ORBIS_PAD_BUTTON_TOUCH_PAD, "TOUCHPAD"},
};
#define NBTN (int)(sizeof(BTNS) / sizeof(BTNS[0]))

static void hsv(float h, uint8_t *r, uint8_t *gg, uint8_t *b)
{
    float x = 1 - fabsf(fmodf(h / 60.0f, 2) - 1);
    float rr = 0, g2 = 0, bb = 0;
    if (h < 60) { rr = 1; g2 = x; } else if (h < 120) { rr = x; g2 = 1; } else if (h < 180) { g2 = 1; bb = x; }
    else if (h < 240) { g2 = x; bb = 1; } else if (h < 300) { rr = x; bb = 1; } else { rr = 1; bb = x; }
    *r = (uint8_t)(rr * 255); *gg = (uint8_t)(g2 * 255); *b = (uint8_t)(bb * 255);
}

// ---------------------------------------------------------------- main

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    g = new Scene2D(W, H, 4);
    if (!g->Init(0xC000000, 2)) for (;;);

    if (scePadInit() != 0) for (;;);
    OrbisUserServiceInitializeParams up;
    up.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    sceUserServiceInitialize(&up);
    int user = -1;
    sceUserServiceGetInitialUser(&user);
    int pad = scePadOpen(user, 0, 0, NULL);

    OrbisPadInformation info;
    memset(&info, 0, sizeof info);
    if (pad >= 0) scePadGetControllerInformation(pad, &info);
    int touchW = info.touchResolutionX ? info.touchResolutionX : 1920;
    int touchH = info.touchResolutionY ? info.touchResolutionY : 943;

    StickView L, Rv;
    L.reset(); Rv.reset();
    uint32_t tested = 0;
    int optionsHeld = 0, frameID = 0;
    float hue = 0;
    bool rumbling = false;
    char buf[128];

    for (;;) {
        OrbisPadData d;
        memset(&d, 0, sizeof d);
        if (pad >= 0) scePadReadState(pad, &d);

        uint32_t bt = d.buttons;
        for (int i = 0; i < NBTN; i++) if (bt & BTNS[i].mask) tested |= (1u << i);

        // hold OPTIONS ~2 s to reset
        optionsHeld = (bt & ORBIS_PAD_BUTTON_OPTIONS) ? optionsHeld + 1 : 0;
        if (optionsHeld == 120) { L.reset(); Rv.reset(); tested = 0; }

        // rumble: L1+R1 held, triggers set motor strength
        bool wantRumble = (bt & ORBIS_PAD_BUTTON_L1) && (bt & ORBIS_PAD_BUTTON_R1);
        if (pad >= 0 && (wantRumble || rumbling)) {
            OrbisPadVibeParam vp;
            vp.lgMotor = wantRumble ? d.analogButtons.l2 : 0;
            vp.smMotor = wantRumble ? d.analogButtons.r2 : 0;
            scePadSetVibration(pad, &vp);
            rumbling = wantRumble;
        }

        // light bar: follows finger on touchpad, otherwise slow rainbow
        OrbisPadColor lc;
        if (d.touch.fingers > 0) hue = (float)d.touch.touch[0].x / touchW * 359.0f;
        else hue = fmodf(hue + 0.6f, 360.0f);
        hsv(hue, &lc.r, &lc.g, &lc.b);
        lc.a = 255;
        if (pad >= 0 && (frameID % 4) == 0) scePadSetLightBar(pad, &lc);

        // ------------------------------------------------ draw
        g->FrameBufferFill(BG);

        text(60, 40, 6, TEXT, "PAD TESTER");
        Color lcC = {lc.r, lc.g, lc.b};
        rect(60, 100, 120, 10, lcC);
        if (pad < 0) {
            snprintf(buf, sizeof buf, "NO CONTROLLER (SCEPADOPEN %d)", pad);
            text(520, 52, 4, BAD, buf);
        } else {
            snprintf(buf, sizeof buf, "%s  %s  DEADZONE L%d R%d  TOUCH %dX%d",
                     d.connected ? "CONNECTED" : "DISCONNECTED",
                     info.connectionType == 2 ? "REMOTE" : "LOCAL",
                     info.stickDeadzoneL, info.stickDeadzoneR, touchW, touchH);
            text(520, 58, 3, d.connected ? GOOD : BAD, buf);
        }

        drawStick(L, 330, 470, "LEFT STICK", d.leftStick, info.stickDeadzoneL, bt & ORBIS_PAD_BUTTON_L3);
        drawStick(Rv, 1590, 470, "RIGHT STICK", d.rightStick, info.stickDeadzoneR, bt & ORBIS_PAD_BUTTON_R3);

        // centre column: triggers
        int cx0 = 640, cw = 640;
        panel(cx0, 150, cw, 300, "TRIGGERS");
        const uint8_t tv[2] = {d.analogButtons.l2, d.analogButtons.r2};
        const char *tn[2] = {"L2", "R2"};
        for (int i = 0; i < 2; i++) {
            int bx = cx0 + 40, by = 210 + i * 110, bw = cw - 80;
            text(bx, by, 3, TEXT, tn[i]);
            snprintf(buf, sizeof buf, "%3d", tv[i]);
            text(bx + bw - textw(3, buf), by, 3, TEXT, buf);
            rect(bx, by + 34, bw, 36, BG);
            rect(bx, by + 34, bw * tv[i] / 255, 36, tv[i] == 255 ? GOOD : ACCENT);
            frame(bx, by + 34, bw, 36, 2, LINE);
        }

        // buttons checklist
        int cnt = 0;
        for (int i = 0; i < NBTN; i++) if (tested & (1u << i)) cnt++;
        panel(cx0, 470, cw, 330, NULL);
        snprintf(buf, sizeof buf, "BUTTONS  %d/%d TESTED", cnt, NBTN);
        text(cx0 + 20, 488, 3, cnt == NBTN ? GOOD : DIM, buf);
        for (int i = 0; i < NBTN; i++) {
            int col = i % 4, row = i / 4;
            int bw = 140, bh = 56, bx = cx0 + 20 + col * (bw + 10), by = 530 + row * (bh + 8);
            bool down = bt & BTNS[i].mask, done = tested & (1u << i);
            rect(bx, by, bw, bh, down ? GOOD : BG);
            frame(bx, by, bw, bh, 2, done ? ACCENT : LINE);
            textc(bx + bw / 2, by + 21, 2, down ? BG : (done ? TEXT : DIM), BTNS[i].name);
        }

        // touchpad
        panel(cx0, 820, cw, 230, "TOUCHPAD");
        int tpx = cx0 + 40, tpy = 860, tpw = cw - 80, tph = tpw * touchH / touchW;
        if (tph > 170) tph = 170;
        rect(tpx, tpy, tpw, tph, (bt & ORBIS_PAD_BUTTON_TOUCH_PAD) ? Color{30, 60, 40} : BG);
        frame(tpx, tpy, tpw, tph, 2, LINE);
        for (int i = 0; i < d.touch.fingers && i < ORBIS_PAD_MAX_TOUCH_NUM; i++) {
            OrbisPadTouch &t = d.touch.touch[i];
            int fx = tpx + t.x * tpw / touchW, fy = tpy + t.y * tph / touchH;
            disc(fx, fy, 12, i == 0 ? ACCENT : WARN);
            snprintf(buf, sizeof buf, "%d,%d", t.x, t.y);
            text(fx + 18, fy - 8, 2, TEXT, buf);
        }

        // motion
        int my = 1000;
        snprintf(buf, sizeof buf, "ACCEL %+.2f %+.2f %+.2f", d.acell.x, d.acell.y, d.acell.z);
        text(60, my, 2, DIM, buf);
        snprintf(buf, sizeof buf, "GYRO %+.2f %+.2f %+.2f", d.vel.x, d.vel.y, d.vel.z);
        text(60, my + 24, 2, DIM, buf);
        snprintf(buf, sizeof buf, "ORIENT %+.2f %+.2f %+.2f %+.2f", d.quat.x, d.quat.y, d.quat.z, d.quat.w);
        text(60, my + 48, 2, DIM, buf);

        // help
        text(1330, 1000, 2, wantRumble ? GOOD : DIM, "RUMBLE: HOLD L1+R1, SQUEEZE L2/R2");
        if (optionsHeld > 0 && optionsHeld < 120) {
            snprintf(buf, sizeof buf, "RESET IN %d.%d S", (120 - optionsHeld) / 60, ((120 - optionsHeld) % 60) / 6);
            text(1330, 1024, 2, WARN, buf);
        } else {
            text(1330, 1024, 2, DIM, "HOLD OPTIONS 2S: RESET");
        }
        text(1330, 1048, 2, DIM, "PS BUTTON: EXIT");

        g->SubmitFlip(frameID);
        g->FrameWait(frameID);
        g->FrameBufferSwap();
        frameID++;
    }
}
