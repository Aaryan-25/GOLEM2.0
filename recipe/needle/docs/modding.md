# Modding the Needle

The Needle is Lite XL: a small C core (draws, reads keys, files and programs) and everything else written in
Lua, including the editor itself. **A mod is Lua code that runs inside the Needle with the same power as
the Needle's own code.** It can replace any function of the editor or of any other mod, draw anything, react
to every key and event, run programs, read and write any file you can, and drive FATE. Nothing is off limits;
a mod runs as you, so anything needing the system itself goes through `sudo` like in a terminal.

The five mods it comes with (`terminal`, `shadow`, `crt`, `fate`, `mods`) are ordinary mods: open them in
`~/.config/shadow/needle/mods/` and read them. They're the worked examples for everything below.

## Your first mod, in 10 minutes
1. Palette (ctrl+shift+p) → **mods:new** → type `hello`. A folder `mods/hello/` with `init.lua` opens.
2. It already works: restart (ctrl+shift+r), press **ctrl+alt+h**, and "hello from hello" appears at the bottom.
3. Change it. Make it insert the date where the cursor is:
```lua
-- mod-version:3
local core = require "core"
local command = require "core.command"
local keymap = require "core.keymap"

command.add("core.docview", {          -- only when a document has focus
  ["hello:date"] = function(dv)
    dv.doc:text_input(os.date("%d %B %Y"))
  end,
})
keymap.add({ ["ctrl+alt+d"] = "hello:date" })
```
4. Save, ctrl+shift+r, ctrl+alt+d. That's a mod.

The first line `-- mod-version:3` is required: it says which Lite XL plugin version the mod is written for
(2.1.x). A mod is either a folder with `init.lua` (plus anything else: scripts, pictures, `.so` libraries) or a
single `NAME.lua` in `mods/`.

## How mods load
1. The Needle starts, reads `init.lua` (your config), then loads every mod in `mods/`, by name.
2. `config.plugins.NAME = false` in init.lua stops a mod from loading (`mods:switch-off` writes that line).
3. A mod that errors is skipped; the error is in the log (palette → **core:open-log**). The Needle keeps running.
4. A mod that must load before or after another: `-- mod-version:3 --priority:10` on the first line (lower
   loads first; the default is 100).

## The four ways a mod changes things
**1. Add commands and keys.** Commands are named `mod:verb`; they appear in the palette.
```lua
command.add(predicate, { ["mine:do-it"] = function(...) end })
keymap.add({ ["ctrl+alt+x"] = "mine:do-it" })
```
`predicate` is `nil` (always), a view class name like `"core.docview"`, or a function returning true when the
command may run.

**2. Change settings.** Every mod keeps its settings in `config.plugins.NAME`; init.lua sets them first, the
mod merges its own defaults under them:
```lua
config.plugins.mine = common.merge({ speed = 3 }, config.plugins.mine)
```

**3. Replace or wrap any function.** This is the heart of modding. Keep the old one, put yours in its place:
```lua
local DocView = require "core.docview"
local draw_line_text = DocView.draw_line_text
function DocView:draw_line_text(line, x, y)
  local h = draw_line_text(self, line, x, y)          -- the original draws the line
  if self.doc.lines[line]:find("TODO") then           -- then we add a mark
    renderer.draw_rect(x - 6, y, 3, h, style.accent)
  end
  return h
end
```
This works on *any* function: the core's, Lite XL's built-in mods', or other mods'. Load order decides who
wraps whom. Want the Needle to stop doing something altogether? Replace the function with one that doesn't.
The crt mod wraps `RootView.draw`; the fate mod wraps `Doc.save`.

**4. Draw and add views.** Make a new kind of page by extending `View`:
```lua
local View = require "core.view"
local Clock = View:extend()
function Clock:get_name() return "Clock" end
function Clock:update() core.redraw = true; Clock.super.update(self) end
function Clock:draw()
  self:draw_background(style.background)
  renderer.draw_text(style.big_font, os.date("%H:%M:%S"),
    self.position.x + 40, self.position.y + 40, style.text)
end
command.add(nil, { ["clock:open"] = function()
  core.root_view:get_active_node_default():add_view(Clock())
end })
```
This is how the terminal mod works: a View that draws a grid of characters and sends keys to a shell.

## API reference (what the Needle gives a mod)
Load modules with `require`. The ones that matter most:

| Module | What it holds |
|---|---|
| `core` | `core.log(fmt, ...)`, `core.error(...)`, `core.add_thread(fn)` (a coroutine; `coroutine.yield(seconds)` waits), `core.open_doc(path)`, `core.root_view`, `core.active_view`, `core.set_active_view(v)`, `core.command_view:enter(label, {submit=, suggest=})`, `core.redraw = true`, `core.project_dir` |
| `core.command` | `command.add(pred, map)`, `command.perform(name, ...)`, `command.map` |
| `core.keymap` | `keymap.add(map, overwrite)`, `keymap.get_binding(cmd)` |
| `core.config` | every setting (`config.line_height`, `config.plugins.X`, ...) |
| `core.style` | colours and fonts: `style.text`, `style.background`, `style.accent`, `style.font`, `style.code_font`, `style.syntax[...]`. A colour is `{r, g, b, a}`; `common.color "#rrggbb"` makes one |
| `core.common` | `common.merge`, `common.color`, `common.fuzzy_match`, `common.path_suggest`, `common.basename`, `common.dirname` |
| `core.doc` | a document: `doc.lines`, `doc:get_text(l1,c1,l2,c2)`, `doc:insert(l,c,text)`, `doc:remove(...)`, `doc:text_input(t)`, `doc:get_selection()`, `doc:set_selection(...)`, `doc:save(path)`, `doc.filename` |
| `core.docview` | the view showing a doc: `dv.doc`, drawing functions to wrap |
| `core.view`, `core.rootview`, `core.statusview` | build views; the window's layout; add items to the status bar with `core.status_view:add_item{...}` |
| `core.syntax` | add a language: `syntax.add{ files = {"%.ext$"}, patterns = {...}, symbols = {...} }` |
| `core.process` | `process.start({"cmd", "arg"}, opts)` → `proc:read_stdout()`, `proc:write(s)`, `proc:running()`, `proc:wait(t)`: talk to any program |

The C core's globals: `renderer` (`draw_rect`, `draw_text`, `font.load(path, size)`), `system`
(`exec(cmd)`, `list_dir`, `get_file_info`, `mkdir`, `get_time`, `get_clipboard`/`set_clipboard`,
`absolute_path`, `sleep`), and `ARGS`, `USERDIR`, `DATADIR`, `HOME`, `PATHSEP`, `SCALE`, `PLATFORM`.
Plain Lua's `io` and `os` work too (`io.popen` for a command's output).

Native code: a mod can ship a `.so` written in C and `require` it (see `mods/terminal/`: `libterminal.so`
from `needle/vendor/terminal/src`, built against `lite_xl_plugin_api.h`).

The full Lite XL documentation: lite-xl.com/en/documentation. Hundreds of ready mods: github.com/lite-xl/lite-xl-plugins
(drop one into `mods/`).

## Driving FATE from a mod
FATE is a text file and a command, so:
```lua
system.exec("fate set Brightness 40")                         -- change a row
local f = io.popen("fate get Volume"); local v = f:read("*l"); f:close()
core.open_doc(HOME .. "/.config/shadow/fate.conf")           -- edit it: FATE redraws on save
system.exec("fate WEAVE / Sound")                            -- open FATE at a page
```

## Sharing a mod
A mod is a folder: zip it or put it in a Git repo. To add someone's: copy it into `mods/` (or
`git clone URL ~/.config/shadow/needle/mods/NAME`) and restart. Read it first: it can do anything you can.

## When something goes wrong
- palette → **core:open-log**: every error, with the file and line.
- `mods:switch-off` the suspect, restart.
- `needle --safe`: no mods of yours at all.
