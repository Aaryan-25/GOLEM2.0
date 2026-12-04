/* Kitchen only: draws an Echo's starting pictures (black and white, 160x160): a small golem face with
 * one emote each: idle, thinking, speaking, working, refusing. Use: avatar OUTDIR */
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
/* fixed-numbers: the avatar is a drawn picture: these are pixel positions and greys of the stone face in its 160x160 image (a look pack can replace the picture) */
#define S 160
static unsigned char px[S * S];
static void dot(float cx, float cy, float r, int v) { for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) px[y * S + x] = v; }
static void rect(float x0, float y0, float x1, float y1, int v) { for (int y = (int)y0; y < y1; y++) for (int x = (int)x0; x < x1; x++) if (x >= 0 && y >= 0 && x < S && y < S) px[y * S + x] = v; }
static void line(float x0, float y0, float x1, float y1, float w, int v) {
    for (float t = 0; t <= 1; t += 0.002f) dot(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, w, v);
}
int main(int argc, char **argv) {
    const char *E[] = {"idle", "thinking", "speaking", "working", "refusing"};
    for (int e = 0; e < 5; e++) {
        memset(px, 0, sizeof px);
        rect(38, 30, 122, 132, 200); rect(44, 36, 116, 126, 40);            /* a stone head, carved */
        rect(30, 60, 38, 100, 160); rect(122, 60, 130, 100, 160);           /* ears */
        line(80, 36, 80, 50, 2, 200); line(70, 42, 90, 42, 1.5f, 200);      /* a rune on the brow */
        int ey = e == 1 ? 66 : 74;                                          /* eyes (looking up when thinking) */
        if (e == 4) { line(56, 70, 70, 80, 2, 230); line(56, 80, 70, 70, 2, 230); line(90, 70, 104, 80, 2, 230); line(90, 80, 104, 70, 2, 230); }
        else { dot(63, ey, 7, 230); dot(97, ey, 7, 230); dot(63 + (e == 1 ? 2 : 0), ey + (e == 1 ? -2 : 1), 3, 20); dot(97 + (e == 1 ? 2 : 0), ey + (e == 1 ? -2 : 1), 3, 20); }
        if (e == 0) rect(64, 104, 96, 108, 210);                            /* mouth */
        if (e == 1) { rect(70, 104, 90, 107, 210); dot(128, 30, 4, 230); dot(138, 18, 6, 230); dot(150, 6, 8, 230); }
        if (e == 2) { rect(62, 98, 98, 114, 220); rect(66, 102, 94, 110, 20); }
        if (e == 3) { rect(64, 104, 96, 108, 210); for (int k = 0; k < 8; k++) { float a = k * 0.785f; line(136 + 10 * cosf(a), 136 + 10 * sinf(a), 136 + 18 * cosf(a), 136 + 18 * sinf(a), 2, 220); } dot(136, 136, 9, 220); dot(136, 136, 4, 0); }
        if (e == 4) line(62, 110, 98, 104, 2.5f, 210);
        char f[512]; snprintf(f, sizeof f, "%s/%s.png", argc > 1 ? argv[1] : ".", E[e]);
        if (!stbi_write_png(f, S, S, 1, px, S)) return 1;
    }
    return 0;
}
