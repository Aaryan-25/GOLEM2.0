/* Shadow Lantern's renwindow.c for Lite XL 2.1.8 (MIT, like Lite XL).
 *
 * Lite XL draws everything in software into one surface. Here that surface goes to the screen through an
 * old monitor: two OpenGL passes, written for the Needle.
 *   1. phosphor: the new frame, plus what's left of the last one fading (burn-in).
 *   2. screen: curved glass, jitter, horizontal sync, colour bleed, bloom, phosphor colour, brightness and
 *      contrast, scanlines or a pixel grid, static, flicker, ambient light, and the frame around the glass.
 * The settings come from Lua: renderer.set_crt{ ... } (the crt mod). If OpenGL can't start, the plain SDL
 * renderer is used, exactly as in Lite XL.
 * Built with -Drenderer=true (LITE_USE_SDL_RENDERER).
 */
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "renwindow.h"
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <lua.h>
#include <lauxlib.h>

/* ------------------------------------------------------------------ the CRT's settings */
enum { C_ON, C_CURVE, C_BLOOM, C_BURN, C_STATIC, C_CHROMA, C_JITTER, C_SYNC, C_FLICKER, C_SCAN, C_RASTER,
       C_AMBIENT, C_FRAME, C_BRIGHT, C_CONTRAST, C_SAT, C_PR, C_PG, C_PB, C_GR, C_GG, C_GB, C_FR, C_FG, C_FB, C_N };
static const char *crt_names[C_N] = {
  "enabled", "curvature", "bloom", "burn_in", "static", "chroma", "jitter", "sync", "flicker", "scanlines",
  "raster", "ambient", "frame", "brightness", "contrast", "saturation",
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
static float crt[C_N] = {
  0, 0.12f, 0.35f, 0.25f, 0.08f, 0.15f, 0.05f, 0.05f, 0.08f, 0.45f, 1, 0.25f, 0.35f, 0.5f, 0.5f, 0,
  0.95f, 0.94f, 0.91f,  0.01f, 0.01f, 0.012f,  0.08f, 0.08f, 0.08f };

static int gl_ok = 0, gl_tried = 0;
static GLuint prog_burn, prog_screen, vao, tex_src, tex_ph[2], fbo_ph[2];
static int ph = 0, tex_w = 0, tex_h = 0;
static Uint64 t_start = 0, t_last = 0;

int renwin_crt_animating(void) {
  return gl_ok && crt[C_ON] > 0.5f &&
    (crt[C_STATIC] > 0 || crt[C_FLICKER] > 0 || crt[C_JITTER] > 0 || crt[C_SYNC] > 0 || crt[C_BURN] > 0);
}

static const char *VS =
  "#version 330 core\n"
  "const vec2 P[4] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(-1,1), vec2(1,1));\n"
  "void main() { gl_Position = vec4(P[gl_VertexID], 0.0, 1.0); }\n";

/* pass 1: phosphor. Kept the same way up as the surface (row 0 = top). */
static const char *FS_BURN =
  "#version 330 core\n"
  "uniform sampler2D src, prev; uniform vec2 size; uniform float keep; out vec4 o;\n"
  "void main() {\n"
  "  vec2 uv = gl_FragCoord.xy / size;\n"
  "  vec3 now = texture(src, uv).rgb;\n"
  "  vec3 old = texture(prev, uv).rgb * keep;\n"
  "  o = vec4(max(now, old), 1.0);\n"
  "}\n";

/* pass 2: the glass. */
static const char *FS_SCREEN =
  "#version 330 core\n"
  "uniform sampler2D ph; uniform vec2 size; uniform float t;\n"
  "uniform float curvature, bloom, noise, chroma, jitter, sync, flicker, scan, raster, ambient, frame;\n"
  "uniform float brightness, contrast, saturation; uniform vec3 phosphor, ground, framec;\n"
  "out vec4 o;\n"
  "float rnd(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }\n"
  "vec2 bend(vec2 uv) {\n"                                 /* barrel: the glass bulges toward you */
  "  vec2 c = uv - 0.5; float d = dot(c, c) * curvature;\n"
  "  c = c * (1.0 + (1.0 + d) * d);\n"
  "  float e = 0.25 * curvature;\n"                         /* scaled back so the middle of each edge stays on the glass */
  "  c /= 1.0 + e + e * e;\n"
  "  float m = (curvature > 0.0 || frame > 0.0) ? 0.03 : 0.0;\n"  /* a thin margin of frame all round */
  "  return 0.5 + c * (1.0 + m);\n"
  "}\n"
  "vec3 look(vec2 uv) { return texture(ph, uv).rgb; }\n"
  "vec3 glow(vec2 uv) {\n"                                 /* a cheap wide blur for bloom and the frame */
  "  vec3 s = vec3(0.0); vec2 px = 1.0 / size;\n"
  "  for (int i = 0; i < 12; i++) {\n"
  "    float a = float(i) * 0.5236; vec2 d = vec2(cos(a), sin(a));\n"
  "    s += look(uv + d * px * 3.0) + look(uv + d * px * 7.0);\n"
  "  }\n"
  "  return s / 24.0;\n"
  "}\n"
  "void main() {\n"
  "  vec2 uv0 = vec2(gl_FragCoord.x / size.x, 1.0 - gl_FragCoord.y / size.y);\n"
  "  vec2 uv = bend(uv0);\n"
  "  float tf = floor(t * 30.0);\n"
  "  uv += (vec2(rnd(vec2(tf, 1.0)), rnd(vec2(tf, 2.0))) - 0.5) * jitter * 0.0025;\n"
  "  float band = exp(-pow((uv.y - fract(t * 0.21)) * 9.0, 2.0));\n"
  "  uv.x += sync * 0.018 * band * sin(uv.y * 140.0 + t * 25.0);\n"
  "  bool outside = uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0;\n"
  "  if (outside) {\n"                                      /* the frame: dark plastic, lit a little by the glass */
  "    vec2 m = clamp(uv, 0.0, 1.0); vec2 r = m + (m - uv) * 0.6;\n"
  "    float lit = dot(glow(clamp(r, 0.0, 1.0)), vec3(0.33));\n"
  "    float edge = 1.0 - clamp(length(uv - m) * 25.0, 0.0, 1.0);\n"
  "    o = vec4(framec * (0.35 + 0.65 * frame) + phosphor * lit * frame * 0.35 * edge, 1.0);\n"
  "    return;\n"
  "  }\n"
  "  float dx = chroma * 0.0025;\n"
  "  vec3 c = vec3(look(uv + vec2(dx, 0.0)).r, look(uv).g, look(uv - vec2(dx, 0.0)).b);\n"
  "  c += glow(uv) * bloom * 1.4;\n"
  "  float lum = dot(c, vec3(0.299, 0.587, 0.114));\n"
  "  vec3 tinted = ground + phosphor * lum;\n"
  "  c = mix(tinted, c, saturation);\n"
  "  c *= 0.4 + brightness * 1.2;\n"
  "  c = (c - 0.5) * (0.5 + contrast) + 0.5;\n"
  "  if (raster > 0.5) {\n"                                 /* scanlines: one bright line, one dark, every 3 pixels */
  "    float line = 0.5 + 0.5 * cos(6.2831853 * gl_FragCoord.y / 3.0);\n"
  "    c *= mix(1.0, 0.45 + 0.55 * line, scan);\n"
  "    if (raster > 1.5) {\n"                               /* pixels: the red, green, blue stripes of the mask */
  "      int k = int(mod(gl_FragCoord.x, 3.0));\n"
  "      vec3 mask = k == 0 ? vec3(1.0, 0.6, 0.6) : k == 1 ? vec3(0.6, 1.0, 0.6) : vec3(0.6, 0.6, 1.0);\n"
  "      c *= mix(vec3(1.0), mask, scan);\n"
  "    }\n"
  "  }\n"
  "  c += (rnd(uv0 * size + vec2(t * 61.0, t * 17.0)) - 0.5) * noise * 0.35 * (0.4 + phosphor);\n"
  "  c *= 1.0 - flicker * 0.25 * rnd(vec2(tf, 7.0));\n"
  "  vec2 cc = uv - 0.5;\n"
  "  c += phosphor * ambient * 0.12 * (1.0 - smoothstep(0.0, 0.5, length(cc)));\n"
  "  float edge = smoothstep(0.0, 0.003, 0.5 - abs(uv.x - 0.5)) * smoothstep(0.0, 0.003, 0.5 - abs(uv.y - 0.5));\n"
  "  c *= edge * (1.0 - 0.5 * curvature * dot(cc, cc) * 4.0);\n"
  "  o = vec4(clamp(c, 0.0, 1.0), 1.0);\n"
  "}\n";

static GLuint shader(GLenum kind, const char *src) {
  GLuint s = glCreateShader(kind);
  glShaderSource(s, 1, &src, NULL);
  glCompileShader(s);
  GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { char log[2048]; glGetShaderInfoLog(s, sizeof(log), NULL, log); fprintf(stderr, "needle crt: %s\n", log); return 0; }
  return s;
}

static GLuint program(const char *fs) {
  GLuint v = shader(GL_VERTEX_SHADER, VS), f = shader(GL_FRAGMENT_SHADER, fs);
  if (!v || !f) return 0;
  GLuint p = glCreateProgram();
  glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
  GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
  return ok ? p : 0;
}

static void make_texture(GLuint t, int w, int h) {
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

static void gl_size(RenWindow *ren, int w, int h) {
  if (w == tex_w && h == tex_h) return;
  tex_w = w; tex_h = h;
  make_texture(tex_src, w, h);
  for (int i = 0; i < 2; i++) {
    make_texture(tex_ph[i], w, h);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_ph[i]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_ph[i], 0);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  /* the whole surface goes up once at the new size */
  SDL_Surface *s = ren->rensurface.surface;
  glBindTexture(GL_TEXTURE_2D, tex_src);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, s->pitch / 4);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, s->pixels);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
}

static int gl_start(RenWindow *ren) {
  gl_tried = 1;
  if (getenv("NEEDLE_NO_CRT")) return 0;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  ren->gl = SDL_GL_CreateContext(ren->window);
  if (!ren->gl) { fprintf(stderr, "needle crt: no OpenGL (%s); plain screen\n", SDL_GetError()); return 0; }
  SDL_GL_MakeCurrent(ren->window, ren->gl);
  const char *who = (const char *) glGetString(GL_RENDERER);   /* the processor drawing (no graphics driver): too slow */
  if (who && (strstr(who, "softpipe") || strstr(who, "llvmpipe")) && !getenv("NEEDLE_CRT_ANYWAY")) {
    fprintf(stderr, "needle crt: %s draws with the processor; plain screen (NEEDLE_CRT_ANYWAY=1 to keep the CRT)\n", who);
    SDL_GL_DestroyContext(ren->gl); ren->gl = NULL; return 0;
  }
  SDL_GL_SetSwapInterval(0);
  prog_burn = program(FS_BURN);
  prog_screen = program(FS_SCREEN);
  if (!prog_burn || !prog_screen) { SDL_GL_DestroyContext(ren->gl); ren->gl = NULL; return 0; }
  glGenVertexArrays(1, &vao);
  glGenTextures(1, &tex_src); glGenTextures(2, tex_ph); glGenFramebuffers(2, fbo_ph);
  t_start = t_last = SDL_GetTicks();
  return 1;
}

#define U(p, n) glGetUniformLocation(p, n)

static void gl_present(RenWindow *ren, RenRect *rects, int count) {
  SDL_Surface *s = ren->rensurface.surface;
  const int scale = ren->rensurface.scale;
  SDL_GL_MakeCurrent(ren->window, ren->gl);
  gl_size(ren, s->w, s->h);
  glBindTexture(GL_TEXTURE_2D, tex_src);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, s->pitch / 4);
  for (int i = 0; i < count; i++) {
    int x = rects[i].x * scale, y = rects[i].y * scale, w = rects[i].width * scale, h = rects[i].height * scale;
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > s->w) w = s->w - x; if (y + h > s->h) h = s->h - y;
    if (w <= 0 || h <= 0) continue;
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_BGRA, GL_UNSIGNED_BYTE,
                    (uint8_t *) s->pixels + y * s->pitch + x * 4);
  }
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  glBindVertexArray(vao);
  Uint64 now = SDL_GetTicks();
  float dt = (now - t_last) / 1000.0f, t = (now - t_start) / 1000.0f;
  t_last = now;
  int on = crt[C_ON] > 0.5f;

  /* pass 1: phosphor (burn-in). keep: how much of the old frame is left after dt seconds */
  int nx = 1 - ph;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo_ph[nx]);
  glViewport(0, 0, s->w, s->h);
  glUseProgram(prog_burn);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex_src);
  glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tex_ph[ph]);
  glUniform1i(U(prog_burn, "src"), 0); glUniform1i(U(prog_burn, "prev"), 1);
  glUniform2f(U(prog_burn, "size"), s->w, s->h);
  float keep = (on && crt[C_BURN] > 0) ? expf(-dt / (0.03f + 0.6f * crt[C_BURN] * crt[C_BURN])) : 0.0f;
  glUniform1f(U(prog_burn, "keep"), keep);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  ph = nx;

  /* pass 2: the glass */
  int ww, wh;
  SDL_GetWindowSizeInPixels(ren->window, &ww, &wh);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(0, 0, ww, wh);
  glUseProgram(prog_screen);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex_ph[ph]);
  GLuint p = prog_screen;
  glUniform1i(U(p, "ph"), 0);
  glUniform2f(U(p, "size"), ww, wh);
  glUniform1f(U(p, "t"), t);
  #define F(name, i) glUniform1f(U(p, name), on ? crt[i] : 0.0f)
  F("curvature", C_CURVE); F("bloom", C_BLOOM); F("noise", C_STATIC); F("chroma", C_CHROMA);
  F("jitter", C_JITTER); F("sync", C_SYNC); F("flicker", C_FLICKER); F("scan", C_SCAN);
  F("raster", C_RASTER); F("ambient", C_AMBIENT); F("frame", C_FRAME);
  #undef F
  glUniform1f(U(p, "brightness"), on ? crt[C_BRIGHT] : 0.5f);
  glUniform1f(U(p, "contrast"), on ? crt[C_CONTRAST] : 0.5f);
  glUniform1f(U(p, "saturation"), on ? crt[C_SAT] : 1.0f);
  glUniform3f(U(p, "phosphor"), crt[C_PR], crt[C_PG], crt[C_PB]);
  glUniform3f(U(p, "ground"), crt[C_GR], crt[C_GG], crt[C_GB]);
  glUniform3f(U(p, "framec"), crt[C_FR], crt[C_FG], crt[C_FB]);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  SDL_GL_SwapWindow(ren->window);
}

/* renderer.set_crt{ enabled=, curvature=, ..., phosphor={r,g,b}, background={r,g,b}, frame_colour={r,g,b} }
   Numbers 0..1 (raster: 0 none, 1 scanlines, 2 pixels; colours 0..255). Returns true if the CRT screen runs. */
static void colour(lua_State *L, const char *key, int at) {
  lua_getfield(L, 1, key);
  if (lua_istable(L, -1))
    for (int i = 0; i < 3; i++) { lua_rawgeti(L, -1, i + 1); if (lua_isnumber(L, -1)) crt[at + i] = lua_tonumber(L, -1) / 255.0f; lua_pop(L, 1); }
  lua_pop(L, 1);
}

int f_set_crt(lua_State *L) {
  if (lua_istable(L, 1)) {
    for (int i = 0; i < C_N; i++) {
      if (!crt_names[i]) continue;
      lua_getfield(L, 1, crt_names[i]);
      if (lua_isboolean(L, -1)) crt[i] = lua_toboolean(L, -1) ? 1 : 0;
      else if (lua_isnumber(L, -1)) crt[i] = lua_tonumber(L, -1);
      lua_pop(L, 1);
    }
    colour(L, "phosphor", C_PR); colour(L, "background", C_GR); colour(L, "frame_colour", C_FR);
  }
  lua_pushboolean(L, gl_ok);
  return 1;
}

/* ------------------------------------------------------------------ Lite XL's own window code */
static int query_surface_scale(RenWindow *ren) {
  int w_pixels, h_pixels;
  int w_points, h_points;
  SDL_GetWindowSizeInPixels(ren->window, &w_pixels, &h_pixels);
  SDL_GetWindowSize(ren->window, &w_points, &h_points);
  if (w_points <= 0 || h_points <= 0) return 1;
  int s = w_pixels / w_points;
  return s > 0 ? s : 1;
}

static void setup_renderer(RenWindow *ren, int w, int h) {
  if (!gl_tried) gl_ok = gl_start(ren);
  if (!gl_ok) {
    if (!ren->renderer) ren->renderer = SDL_CreateRenderer(ren->window, NULL);
    if (ren->texture) SDL_DestroyTexture(ren->texture);
    ren->texture = SDL_CreateTexture(ren->renderer, ren->rensurface.surface->format, SDL_TEXTUREACCESS_STREAMING, w, h);
  }
  ren->rensurface.scale = query_surface_scale(ren);
}

void renwin_init_surface(RenWindow *ren) {
  ren->scale_x = ren->scale_y = 1;
  if (ren->rensurface.surface) SDL_DestroySurface(ren->rensurface.surface);
  int w, h;
  SDL_GetWindowSizeInPixels(ren->window, &w, &h);
  /* always 4 bytes a pixel, B G R A in memory: what the CRT screen uploads */
  ren->rensurface.surface = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_BGRA32);
  if (!ren->rensurface.surface) {
    fprintf(stderr, "Error creating surface: %s", SDL_GetError());
    exit(1);
  }
  setup_renderer(ren, w, h);
}

void renwin_init_command_buf(RenWindow *ren) {
  ren->command_buf = NULL;
  ren->command_buf_idx = 0;
  ren->command_buf_size = 0;
}

static RenRect scaled_rect(const RenRect rect, const int scale) {
  return (RenRect) {rect.x * scale, rect.y * scale, rect.width * scale, rect.height * scale};
}

void renwin_clip_to_surface(RenWindow *ren) {
  SDL_SetSurfaceClipRect(renwin_get_surface(ren).surface, NULL);
}

void renwin_set_clip_rect(RenWindow *ren, RenRect rect) {
  RenSurface rs = renwin_get_surface(ren);
  RenRect sr = scaled_rect(rect, rs.scale);
  SDL_SetSurfaceClipRect(rs.surface, &(SDL_Rect){.x = sr.x, .y = sr.y, .w = sr.width, .h = sr.height});
}

RenSurface renwin_get_surface(RenWindow *ren) {
  return ren->rensurface;
}

void renwin_resize_surface(RenWindow *ren) {
  int new_w, new_h, new_scale;
  SDL_GetWindowSizeInPixels(ren->window, &new_w, &new_h);
  new_scale = query_surface_scale(ren);
  if (new_scale != ren->rensurface.scale ||
      new_w != ren->rensurface.surface->w ||
      new_h != ren->rensurface.surface->h) {
    renwin_init_surface(ren);
    renwin_clip_to_surface(ren);
    setup_renderer(ren, new_w, new_h);
  }
}

void renwin_update_scale(RenWindow *ren) {
  (void) ren;
}

void renwin_show_window(RenWindow *ren) {
  SDL_ShowWindow(ren->window);
}

void renwin_update_rects(RenWindow *ren, RenRect *rects, int count) {
  if (gl_ok) { gl_present(ren, rects, count); return; }
  const int scale = ren->rensurface.scale;
  for (int i = 0; i < count; i++) {
    const RenRect *r = &rects[i];
    const int x = scale * r->x, y = scale * r->y;
    const int w = scale * r->width, h = scale * r->height;
    const SDL_Rect sr = {.x = x, .y = y, .w = w, .h = h};
    uint8_t *pixels = ((uint8_t *) ren->rensurface.surface->pixels) + y * ren->rensurface.surface->pitch + x * SDL_BYTESPERPIXEL(ren->rensurface.surface->format);
    SDL_UpdateTexture(ren->texture, &sr, pixels, ren->rensurface.surface->pitch);
  }
  SDL_RenderTexture(ren->renderer, ren->texture, NULL, NULL);
  SDL_RenderPresent(ren->renderer);
}

void renwin_free(RenWindow *ren) {
  if (ren->gl) { SDL_GL_DestroyContext(ren->gl); ren->gl = NULL; }
  if (ren->texture) SDL_DestroyTexture(ren->texture);
  if (ren->renderer) SDL_DestroyRenderer(ren->renderer);
  SDL_DestroySurface(ren->rensurface.surface);
  SDL_DestroyWindow(ren->window);
  ren->window = NULL;
}
