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
