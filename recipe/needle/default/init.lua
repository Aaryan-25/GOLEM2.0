-- init.lua: the Needle's config file. It's Lua, so every line can change anything.
-- Save it and run "Core: Restart" (ctrl+shift+r) to see the change. Guide: `help needle` or docs/needle.md.
-- Mods live in ~/.config/shadow/needle/mods/. Switch one off here:  config.plugins.NAME = false
local core = require "core"
local config = require "core.config"
local style = require "core.style"

-- What the Needle opens when you start it without a file: "terminal" or "notepad".
config.plugins.shadow = { start_with = "terminal", folder_tree = false }   -- folder_tree: shown at start?

-- The old-monitor screen (the crt mod) has its own file: crt.conf, next to this one. Saved changes show
-- at once. Presets: palette > crt:preset, or FATE > NEEDLE > CRT screen, or `needle-crt preset amber`.

-- The terminal (the terminal mod). Its shell:
config.plugins.terminal = { shell = os.getenv("SHELL") or "bash" }

-- Notepad basics
config.line_height = 1.25
config.indent_size = 2
config.tab_type = "soft"
config.max_undos = 10000
