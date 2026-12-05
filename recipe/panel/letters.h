/* letters.h: GOLEM's letters, shared by the panel (Start panel, FATE, Echo) and GADA's menus.
 *   Latin: Grenze Gotisch Black (OFL).  Hindi/Sanskrit: Golem Jaini Heavy (Ek Type's Jaini, OFL, made
 *   heavier in the kitchen and renamed). Words are shaped by HarfBuzz, so Devanagari letters join.
 *   📝 taken from HarfBuzz (shaping) and stb_truetype (drawing the letters).
 * How they behave (the Council, 3 Dec): silver on black (ink on white in Negative), darker until the
 * cursor light reaches them; a soft breathing aura and a slow writhe; all of it follows the animation
 * levels (Ultra light: still, no aura).
 * Use: L_init(ren, latin.ttf, deva.ttf); each frame set L_fx; L_draw(text, x, top, size, alpha); L_width(). */
#include <hb.h>
#include <math.h>

typedef struct {
    int level;              /* 0 still (Ultra light), 1 light, 2 mid, 3 full */
    float t;                /* seconds */
    float lx, ly, lr;       /* the cursor light: where it is and how far it reaches */
    int negative;           /* ink on white */
    float ring_t, rx, ry;   /* the ring: when Enter or a click sent it (seconds; -1: none) and from where (📝 based on old Golem: realm.py's pulse) */
    float sw;               /* the screen's width (for the sweeping band) */
    float gone;             /* idle: 0 here, 1 blown away (the letters drift off and fade) */
} LFx;
static LFx L_fx = {0, 0, 0, 0, 1e9f, 0, -1, 0, 0, 1, 0};

typedef struct { unsigned char *data; stbtt_fontinfo info; hb_font_t *hb; int upem; } LFont;
static LFont L_font[2];                              /* 0 Latin, 1 Devanagari */
static SDL_Renderer *L_ren;
static SDL_Texture *L_atlas;
#define L_AW 2048
typedef struct { int font, glyph, px; short x, y, w, h, ox, oy; } LGlyph;
static LGlyph *L_cache; static int L_n, L_cap, L_sx, L_sy, L_rowh;

static void L_open(LFont *f, const char *path) {
    FILE *fp = fopen(path, "rb"); if (!fp) { fprintf(stderr, "letters: font missing: %s\n", path); exit(1); }
    fseek(fp, 0, SEEK_END); long n = ftell(fp); fseek(fp, 0, SEEK_SET);
    f->data = malloc(n); if (fread(f->data, 1, n, fp) != (size_t)n) { fprintf(stderr, "letters: can't read %s\n", path); exit(1); }
    fclose(fp);
    stbtt_InitFont(&f->info, f->data, stbtt_GetFontOffsetForIndex(f->data, 0));
    hb_blob_t *b = hb_blob_create((const char *)f->data, n, HB_MEMORY_MODE_READONLY, NULL, NULL);
    hb_face_t *face = hb_face_create(b, 0); f->upem = hb_face_get_upem(face);
    f->hb = hb_font_create(face); hb_font_set_scale(f->hb, f->upem, f->upem);
}
static void L_init(SDL_Renderer *ren, const char *latin, const char *deva) {
    L_ren = ren; L_open(&L_font[0], latin); L_open(&L_font[1], deva);
    L_atlas = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, L_AW, L_AW);
    SDL_SetTextureBlendMode(L_atlas, SDL_BLENDMODE_BLEND);
}
static float L_scale(int font, float size) { return stbtt_ScaleForPixelHeight(&L_font[font].info, size); }

static LGlyph *L_glyph(int font, int glyph, int px) {          /* a letter's picture, made once */
    for (int i = 0; i < L_n; i++) if (L_cache[i].glyph == glyph && L_cache[i].font == font && L_cache[i].px == px) return &L_cache[i];
    int w, h, ox, oy; float s = L_scale(font, px);
    unsigned char *a = stbtt_GetGlyphBitmap(&L_font[font].info, s, s, glyph, &w, &h, &ox, &oy);
    if (L_sx + w + 2 > L_AW) { L_sx = 0; L_sy += L_rowh + 2; L_rowh = 0; }
    if (L_sy + h + 2 > L_AW) { L_n = 0; L_sx = L_sy = L_rowh = 0; }          /* full: start again */
    if (L_n == L_cap) { L_cap = L_cap ? L_cap * 2 : 512; L_cache = realloc(L_cache, L_cap * sizeof *L_cache); }  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    LGlyph *g = &L_cache[L_n++]; *g = (LGlyph){font, glyph, px, L_sx, L_sy, w, h, ox, oy};
    if (w && h) {
        unsigned char *rgba = malloc(w * h * 4);  /* fixed: a buffer or list size (memory, not a choice) */
        for (int i = 0; i < w * h; i++) { rgba[i*4] = rgba[i*4+1] = rgba[i*4+2] = 255; rgba[i*4+3] = a[i]; }  /* fixed: the brightest grey (a pixel's full value) */
        SDL_Rect r = {L_sx, L_sy, w, h}; SDL_UpdateTexture(L_atlas, &r, rgba, w * 4); free(rgba);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    }
    stbtt_FreeBitmap(a, NULL);
    L_sx += w + 2; if (h > L_rowh) L_rowh = h;
    return g;
}

static int L_deva(unsigned c) { return (c >= 0x900 && c <= 0x97F) || (c >= 0xA8E0 && c <= 0xA8FF) || (c >= 0x1CD0 && c <= 0x1CFF) || c == 0x200C || c == 0x200D; }
static unsigned L_next(const char **p) {                       /* one letter from UTF-8 */
    const unsigned char *s = (const unsigned char *)*p; unsigned c = *s++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0; if (more) c &= 0x3F >> more;  /* fixed: UTF-8's own encoding maths */
    while (more-- && (*s & 0xC0) == 0x80) c = (c << 6) | (*s++ & 0x3F);  /* fixed: UTF-8's own encoding maths */
    *p = (const char *)s; return c;
}

/* Walks the text run by run (Latin / Devanagari), shaped; calls back with each letter and where it goes. */
typedef void (*LEach)(int font, int glyph, float x, float y, int i, void *u);
static float L_walk(const char *s, float x, float base, float size, LEach each, void *u) {
    int i = 0;
    while (*s) {
        const char *a = s, *b = s; unsigned c = L_next(&b); int font = L_deva(c);
        const char *e = b;
        while (*e) { const char *n = e; unsigned d = L_next(&n); if (L_deva(d) != font && !(d == ' ' && font)) break; e = n; }
        hb_buffer_t *buf = hb_buffer_create(); hb_buffer_add_utf8(buf, a, e - a, 0, e - a);
        hb_buffer_guess_segment_properties(buf); hb_shape(L_font[font].hb, buf, NULL, 0);
        unsigned n; hb_glyph_info_t *gi = hb_buffer_get_glyph_infos(buf, &n); hb_glyph_position_t *gp = hb_buffer_get_glyph_positions(buf, &n);
        float k = L_scale(font, size) * (font ? 0.98f : 1.0f);                 /* (Jaini a touch smaller, to sit with Grenze) */  /* fixed: Jaini is drawn a touch smaller so it sits with the Latin letters */
        /* small Grenze letters are cramped: a little room between letters and more between words (Council, 3 Dec) */
        float tight = size < 40 ? (40 - size) / 40 : 0, ls = font ? 0 : size * 0.035f * tight, ws = size * (0.12f + 0.18f * tight);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        for (unsigned j = 0; j < n; j++) {
            if (each) each(font, gi[j].codepoint, x + gp[j].x_offset * k, base - gp[j].y_offset * k, i++, u);
            x += gp[j].x_advance * k + (gp[j].x_advance ? ls : 0) + (a[gi[j].cluster] == ' ' ? ws : 0);
        }
        hb_buffer_destroy(buf); s = e;
    }
    return x;
}
static float L_width(const char *s, float size) { return L_walk(s, 0, 0, size, NULL, NULL); }

typedef struct { float size, alpha; } LDraw;
static void L_put(int font, int glyph, float x, float y, int i, void *u) {
    LDraw *d = u; int px = (int)(d->size * (font ? 0.98f : 1.0f) + 0.5f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    LGlyph *g = L_glyph(font, glyph, px); if (!g->w) return;
    float t = L_fx.t, wx = 0, wy = 0, ang = 0;
    if (L_fx.level) {                                       /* the slow writhe: each letter its own way */
        float a = 0.35f * L_fx.level;  /* fixed: the slow writhe of the letters (the look; animations sets how much) */
        wx = a * 0.6f * sinf(t * 0.53f + i * 1.31f); wy = a * sinf(t * 0.71f + i * 0.67f);  /* fixed: the slow writhe of the letters (the look; animations sets how much) */
        if (L_fx.level >= 3) ang = 1.2f * sinf(t * 0.37f + i * 0.9f);  /* fixed: the slow writhe of the letters (the look; animations sets how much) */
    }
    SDL_FRect src = {g->x, g->y, g->w, g->h}, dst = {x + g->ox + wx, y + g->oy + wy, g->w, g->h};
    /* the cursor light: full near it, darker away (still readable) */
    float dx = dst.x - L_fx.lx, dy = dst.y - L_fx.ly, near = expf(-(dx * dx + dy * dy) / (L_fx.lr * L_fx.lr));
    float lit = 0.45f + 0.55f * near;  /* fixed: how bright letters are near the cursor's light and far from it (the look) */
    if (L_fx.level && L_fx.ring_t >= 0) {                   /* the ring rings out from where you chose (📝 old Golem: realm.py) */
        float age = L_fx.t - L_fx.ring_t, rad = age * L_fx.sw * 0.75f;  /* fixed: the ring crosses most of the screen in a second (the look) */
        float qx = dst.x - L_fx.rx, qy = dst.y - L_fx.ry, r0 = sqrtf(qx * qx + qy * qy), band = (r0 - rad) / (L_fx.sw * 0.03f);  /* fixed: the ring's width, 3% of the screen (the look) */
        if (age < 0.6f) { float k = expf(-band * band) * (1 - age / 0.6f); lit += 0.9f * k; dst.x += qx / (r0 + 1) * 4 * k; dst.y += qy / (r0 + 1) * 4 * k; }  /* fixed: the ring lasts 0.6 s, lights and nudges the letters 4 pixels (the look) */
    }
    if (L_fx.level >= 2) {                                  /* a band of light sweeps slowly across the words, again and again (old Golem) */
        float bx = (fmodf(L_fx.t / 7.0f, 1.0f) * 1.2f - 0.1f) * L_fx.sw, q = (dst.x - bx) / (L_fx.sw * 0.04f);  /* fixed: once every 7 seconds, 4% of the screen wide (the look) */
        lit += 0.35f * expf(-q * q);  /* fixed: how bright the sweeping band is (the look) */
    }
    if (lit > 1) lit = 1;
    if (L_fx.gone > 0) { dst.x += L_fx.gone * L_fx.gone * L_fx.sw * 0.25f * (0.5f + 0.5f * sinf(i * 2.39f)); dst.y -= L_fx.gone * 20 * sinf(i * 1.7f); }  /* fixed: idle: each letter blows off its own way, up to a quarter of the screen (the look) */
    Uint8 r, gg, b;
    if (L_fx.negative) { r = gg = (Uint8)(150 - 130 * lit); b = (Uint8)(155 - 130 * lit); }      /* ink on white */  /* fixed: the greys of ink on white (face: black-on-white) */
    else { r = (Uint8)(110 + 115 * lit); gg = (Uint8)(112 + 117 * lit); b = (Uint8)(120 + 120 * lit); }  /* silver on black */  /* fixed: the silver greys of letters on black (face: white-on-black) */
    if (L_fx.level) {                                       /* the soft breathing aura */
        float breathe = 0.5f + 0.5f * sinf(t * (0.9f + 0.1f * L_fx.level)), rad = 2.5f + 1.0f * L_fx.level;  /* fixed: the aura's breathing (the look; animations sets how much) */
        SDL_SetTextureColorMod(L_atlas, r, gg, b); SDL_SetTextureAlphaModFloat(L_atlas, d->alpha * (0.02f + 0.035f * breathe) * lit * (1 - L_fx.gone));  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
        for (int k = 0; k < 8; k++) {  /* fixed: the aura is drawn in 8 directions around each letter */
            float a = k * 0.785f; SDL_FRect o = dst; o.x += cosf(a) * rad; o.y += sinf(a) * rad;  /* fixed: 8 directions: a full turn in steps of 45 degrees */
            SDL_RenderTextureRotated(L_ren, L_atlas, &src, &o, ang, NULL, SDL_FLIP_NONE);
        }
    }
    SDL_SetTextureColorMod(L_atlas, r, gg, b); SDL_SetTextureAlphaModFloat(L_atlas, d->alpha * (1 - L_fx.gone));
    if (ang != 0) SDL_RenderTextureRotated(L_ren, L_atlas, &src, &dst, ang, NULL, SDL_FLIP_NONE);
    else SDL_RenderTexture(L_ren, L_atlas, &src, &dst);
}
/* Draws text with its top-left at (x, top). */
static float L_draw(const char *s, float x, float top, float size, float alpha) {
    LDraw d = {size, alpha};
    return L_walk(s, x, top + size * 0.8f, size, L_put, &d);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}
/* The light moves gently toward where the cursor is (still on Ultra light: it jumps). */
static void L_light_to(float x, float y, float reach) {
    if (L_fx.lr > 1e8f || !L_fx.level) { L_fx.lx = x; L_fx.ly = y; }
    else { L_fx.lx += (x - L_fx.lx) * 0.18f; L_fx.ly += (y - L_fx.ly) * 0.18f; }  /* fixed: how quickly the light follows the cursor (the look) */
    L_fx.lr = reach;
}
