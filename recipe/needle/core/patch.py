#!/usr/bin/env python3
"""patch.py LITE_XL_SOURCE: turns Lite XL 2.1.8's source into the Needle's core (the CRT screen).
Copies renwindow.c/.h in, opens the window for OpenGL, shows a frame while CRT effects move, adds
renderer.set_crt, links OpenGL, and lets SDL3 link the normal way. Build afterwards with -Drenderer=true."""
import os, shutil, sys
src = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
for f in ("renwindow.c", "renwindow.h"):
    shutil.copy(os.path.join(here, f), os.path.join(src, "src", f))
def edit(path, old, new):
    p = os.path.join(src, path)
    s = open(p).read()
    if new in s:
        return
    if old not in s:
        sys.exit(f"patch.py: {path} isn't Lite XL 2.1.8's (can't find: {old.strip()[:60]})")
    open(p, "w").write(s.replace(old, new, 1))
edit("src/main.c", "SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN",
     "SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL")
edit("src/rencache.c", "  if (rect_count > 0) {", "  if (rect_count > 0 || renwin_crt_animating()) {")
edit("src/api/renderer.c", '#include "../rencache.h"', '#include "../rencache.h"\nint f_set_crt(lua_State *L);')
edit("src/api/renderer.c", '  { "show_debug",         f_show_debug         },',
     '  { "show_debug",         f_show_debug         },\n  { "set_crt",            f_set_crt            },')
edit("src/meson.build", "lite_deps = [lua_dep, sdl_dep,", "lite_deps = [lua_dep, sdl_dep, dependency('gl'),")
edit("src/meson.build", "dependency('sdl3', static: true)", "dependency('sdl3', static: false)")
print("patched", src)
