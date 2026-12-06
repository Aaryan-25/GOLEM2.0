# Needle Handbook

The Needle is a plain notepad (Lite XL underneath) whose mods can change anything in it. It comes with a
**terminal** mod, so it opens as a terminal. Switch that mod off and it's only a notepad.

Open it: **Windows + Enter**, NEEDLE in the menu, or `needle FILE`. `needle --safe` starts it with no mods of
yours (to fix one that broke something).

## Keys (the most used)
| Key | Does |
|---|---|
| ctrl+shift+p | the **palette**: type any command's name (every mod's commands are there) |
| ctrl+p | open a file by typing part of its name |
| ctrl+o / ctrl+s / ctrl+shift+s | open / save / save as |
| ctrl+n / ctrl+w | new page / close page |
| ctrl+tab | next page |
| ctrl+z / ctrl+y | undo / redo |
| ctrl+f / ctrl+r | find / find and replace |
| ctrl+shift+f | find in a whole folder |
| ctrl+\ | the folder tree |
| ctrl+shift+\` | a new terminal page; **shift+alt+t** shows or hides the terminal drawer at the bottom; **alt+t** swaps it with the page |
| ctrl+alt+f | edit fate.conf |
| ctrl+shift+r | restart the Needle (after changing init.lua or a mod) |
| ctrl+= / ctrl+- | bigger / smaller |

In a terminal page, **shift+ctrl+KEY** sends ctrl+KEY to the Needle instead of the shell (shift+ctrl+w closes it).

## The mods it comes with
| Mod | What it does | Its commands |
|---|---|---|
| **terminal** | a real terminal (xterm-256color) in a page or a drawer | `terminal:open-tab`, `terminal:toggle-drawer` |
| **shadow** | the Golem look (black, five greys, Golem Runes) and what opens at start | |
| **crt** | the old-monitor look | `crt:preset`, `crt:toggle` |
| **fate** | edit FATE from here; saving fate.conf checks it | `fate:edit`, `fate:check`, `fate:set`, `fate:keys`, `fate:open` |
| **mods** | the mod manager | `mods:list`, `mods:new`, `mods:edit`, `mods:switch-off`, `mods:switch-on`, `mods:open-folder`, `mods:reload` |
| treeview | the folder tree (built into Lite XL) | |
| projectsearch | find in a whole folder | |
| workspace | reopens what you had open | |
| autoreload, autocomplete, macro, linewrapping, scale, ... | Lite XL's own | |

## The config file: init.lua
`~/.config/shadow/needle/init.lua`. It's Lua, so a line can change anything. Restart (ctrl+shift+r) to see it.
```lua
config.plugins.shadow = { start_with = "notepad" }   -- open as a notepad instead of a terminal
config.plugins.crt.colour = "amber"                  -- white, amber, green, none
config.plugins.terminal = false                      -- switch a mod off
config.line_height = 1.4
style.caret = { common.color "#ff8800" }
```

## The CRT screen
The Needle shows everything through an old monitor, drawn by the graphics chip in the Needle's own core (like
cool-retro-term): the frame goes through two passes, phosphor (burn-in) and glass (everything else).

Its settings live in `~/.config/shadow/needle/crt.conf`. Save it and the screen changes at once. Three other
ways in: **FATE → NEEDLE → CRT screen** (every setting, as bars), the palette (`crt:preset`, `crt:set`,
`crt:toggle`, `crt:edit`), or `needle-crt` in any terminal or script.

| Setting | Meaning |
|---|---|
| `enabled` | `on` / `off` (off: the plain screen) |
| `phosphor` | the colour the letters glow in: `#ffb000` amber, `#33ff66` green, ... |
| `background` | the glass's colour when dark |
| `saturation` | 0: everything in the phosphor's one colour; 1: the Needle's own colours |
| `brightness`, `contrast` | 0.5 is normal |
| `curvature` | how much the glass bulges toward you |
| `bloom` | bright letters glow into the dark around them |
| `burn_in` | what moves leaves a fading trail |
| `static` | grains of noise |
| `chroma` | colour bleed: red and blue slip apart at the edges |
| `jitter` | the picture trembles |
| `sync` | a horizontal-sync wave rolls down now and then |
| `flicker` | the light pulses |
| `raster` | `none`, `scanlines`, or `pixels` (the tube's red, green and blue stripes too) |
| `scanlines` | how strong the lines (or pixels) are |
| `ambient` | a soft glow in the middle of the glass |
| `frame`, `frame_colour` | the monitor's frame around the glass, lit by what's on it |

Numbers go from 0 (none) to 1 (strong).

**Presets** are whole crt.conf files in `mods/crt/presets/`: `shadow` (pale light, the default), `amber`,
`green`, `vintage` (an old, tired tube), `dos` (grey on deep blue), `mainframe` (green with a pixel grid),
`futuristic` (cold cyan, flat glass), `clean` (off). Choosing one replaces crt.conf with it. Make your own by
saving a crt.conf you like into that folder under a new name: `needle-crt preset NAME` and FATE find it.

```
needle-crt preset amber          # a whole look
needle-crt set curvature 0.3     # one setting
needle-crt get phosphor
needle-crt presets
```

Notes: moving effects (static, flicker, jitter, sync, burn-in) redraw the screen 30 times a second, which
costs a little battery; `clean` or setting them to 0 stops that. With a strong curvature, a mouse click lands
where the letter is drawn *flat*, not on the curved glass. If the laptop has no OpenGL 3.3, the Needle says so
in its log and draws a lighter look (scanlines, dark edges, static) without the graphics chip.
`NEEDLE_NO_CRT=1 needle` starts it with the plain screen.

## Folders
ctrl+\ shows the tree. In it: Enter opens, and right-click gives new file, new folder, rename and delete.
`needle ~/notes` opens a folder as the project.
