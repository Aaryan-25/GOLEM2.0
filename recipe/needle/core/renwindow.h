/* Shadow Lantern's renwindow.h for Lite XL 2.1.8: the original, plus the CRT screen (see renwindow.c). */
#include <SDL3/SDL.h>
#include "renderer.h"

struct RenWindow {
  SDL_Window *window;
  uint8_t *command_buf;
  size_t command_buf_idx;
  size_t command_buf_size;
  float scale_x;
  float scale_y;
#ifdef LITE_USE_SDL_RENDERER
  SDL_Renderer *renderer;
  SDL_Texture *texture;
  RenSurface rensurface;
  SDL_GLContext gl;           /* the CRT screen; NULL means the plain SDL renderer is used */
#endif
};
typedef struct RenWindow RenWindow;

void renwin_init_surface(RenWindow *ren);
void renwin_init_command_buf(RenWindow *ren);
void renwin_clip_to_surface(RenWindow *ren);
void renwin_set_clip_rect(RenWindow *ren, RenRect rect);
void renwin_resize_surface(RenWindow *ren);
void renwin_update_scale(RenWindow *ren);
void renwin_show_window(RenWindow *ren);
void renwin_update_rects(RenWindow *ren, RenRect *rects, int count);
void renwin_free(RenWindow *ren);
RenSurface renwin_get_surface(RenWindow *ren);

/* The CRT screen. renwin_crt_animating(): true while an effect moves by itself (static, flicker, ...),
   so a frame is shown even when nothing in the text changed. */
int renwin_crt_animating(void);
