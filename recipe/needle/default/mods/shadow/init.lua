-- mod-version:3
-- shadow: the Golem look for the Needle, and what it opens at start. Change anything here, or copy it.
local core = require "core"
local common = require "core.common"
local config = require "core.config"
local command = require "core.command"
local style = require "core.style"

config.plugins.shadow = common.merge({ start_with = "terminal", folder_tree = false }, config.plugins.shadow)

-- The shadow realm's colours (from the old Golem): black ground, five greys, white for what's chosen.
local c = common.color
style.background  = { c "#000000" }   -- the page
style.background2 = { c "#050505" }   -- the folder tree
style.background3 = { c "#0a0a0a" }   -- the command line at the bottom
style.text        = { c "#dcdcdc" }
style.caret       = { c "#ffffff" }
style.accent      = { c "#ffffff" }
style.dim         = { c "#8c8c8c" }
style.divider     = { c "#1c1c1c" }
style.selection   = { c "#2a2a2a" }
style.line_number = { c "#3a3a3a" }
style.line_number2 = { c "#8c8c8c" }
style.line_highlight = { c "#0c0c0c" }
style.scrollbar   = { c "#1c1c1c" }
style.scrollbar2  = { c "#8c8c8c" }
style.nagbar      = { c "#961414" }   -- the red alert colour
style.syntax["normal"]   = { c "#dcdcdc" }
style.syntax["symbol"]   = { c "#dcdcdc" }
style.syntax["comment"]  = { c "#5a5a5a" }
style.syntax["keyword"]  = { c "#ffffff" }
style.syntax["keyword2"] = { c "#b4b4b4" }
style.syntax["number"]   = { c "#c8c8c8" }
style.syntax["literal"]  = { c "#c8c8c8" }
style.syntax["string"]   = { c "#a0a0a0" }
style.syntax["operator"] = { c "#ffffff" }
style.syntax["function"] = { c "#f0f0f0" }

-- Letters: Golem Runes for the Needle's own words, a steady monospace for what you write.
local function font(env, size)
  local p = os.getenv(env)
  if p and system.get_file_info(p) then return renderer.font.load(p, size * SCALE) end
end
style.font = font("GOLEM_RUNES", 15) or style.font
style.code_font = font("NEEDLE_MONO", 15) or style.code_font

-- Start: with no file given, open the terminal (or stay a plain notepad).
core.add_thread(function()
  local ok, tree = pcall(require, "plugins.treeview")
  if ok and type(tree) == "table" and config.plugins.shadow.folder_tree == false then tree.visible = false end
  local files = 0
  for i = 2, #ARGS do if ARGS[i]:sub(1, 1) ~= "-" then files = files + 1 end end
  if files == 0 and config.plugins.shadow.start_with == "terminal" and command.map["terminal:open-tab"] then
    command.perform("terminal:open-tab")
  end
end)

-- Keys that work everywhere, the terminal too (its Ctrl+letters belong to the shell):
--   Ctrl+Shift+N a new page · Ctrl+Shift+S save · Ctrl+Shift+O open · Ctrl+Shift+E the terminal's text as a page
local keymap = require "core.keymap"
command.add(nil, {
  ["shadow:new-page"] = function() command.perform("core:new-doc") end,
  ["shadow:open"] = function() command.perform("core:open-file") end,
  ["shadow:save"] = function()
    local v = core.active_view
    if v and v.doc then command.perform("doc:save")
    else core.log("Save: this is the terminal. Ctrl+Shift+E puts its text on a page, then Ctrl+Shift+S saves that.") end
  end,
  ["shadow:terminal-to-page"] = function()
    local v = core.active_view
    if not (v and v.terminal and v.get_text) then core.log("Go to the terminal first (Alt+T), then Ctrl+Shift+E.") return end
    local lim = (v.options and v.options.scrollback_limit) or 10000   -- everything the terminal still remembers
    local ok, text = pcall(v.get_text, v, -lim, 0, v.lines or 200, 100000)
    if not ok or not text or text == "" then ok, text = pcall(v.get_text, v, 1, 0, v.lines or 200, 100000) end
    if not ok or not text then core.error("Couldn't read the terminal's text.") return end
    text = text:gsub("^\n+", ""):gsub("[ \t]+\n", "\n")
    command.perform("core:new-doc")
    local d = core.active_view.doc
    if d then d:insert(1, 1, text) end
    core.log("The terminal's text is on a new page: Ctrl+Shift+S saves it.")
  end,
})
keymap.add({
  ["ctrl+shift+n"] = "shadow:new-page", ["ctrl+shift+s"] = "shadow:save",
  ["ctrl+shift+o"] = "shadow:open", ["ctrl+shift+e"] = "shadow:terminal-to-page",
})
