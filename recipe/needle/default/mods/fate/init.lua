-- mod-version:3
-- fate: edit FATE from the Needle. fate.conf is FATE: save it here and FATE redraws itself.
local core = require "core"
local command = require "core.command"
local keymap = require "core.keymap"
local Doc = require "core.doc"

local CONF = (os.getenv("FATE_CONF") or ((os.getenv("XDG_CONFIG_HOME") or (HOME .. "/.config")) .. "/shadow/fate.conf"))

local function run(cmd)
  local f = io.popen(cmd .. " 2>&1")
  if not f then return "" end
  local out = f:read("*a") or ""
  f:close()
  return out
end

local function check(show_ok)
  local out = run("fate check")
  local bad = out:find("✗")
  for line in out:gmatch("[^\n]+") do
    if line:find("✗") then core.error("fate.conf %s", line:gsub("^%s*✗%s*", "")) end
  end
  if not bad and show_ok then core.log("fate.conf: no mistakes. %s", (out:match("^[^\n]+") or "")) end
end

command.add(nil, {
  ["fate:edit"] = function() core.root_view:open_doc(core.open_doc(CONF)) end,
  ["fate:check"] = function() check(true) end,
  ["fate:open"] = function() system.exec("fate") end,
  ["fate:keys"] = function() core.log("%s", run("fate keys")) end,
  ["fate:set"] = function()
    core.command_view:enter("FATE row and value (like: Brightness 40)", {
      submit = function(text)
        local row, value = text:match("^(.-)%s+(%S+)$")
        if not row then core.error("Write the row's name, a space, then the value") return end
        core.log("%s", run(string.format("fate set %q %q", row, value)))
      end,
    })
  end,
})

-- Saving fate.conf checks it at once; FATE itself reloads by itself.
local save = Doc.save
function Doc:save(...)
  local r = save(self, ...)
  if self.abs_filename and self.abs_filename == system.absolute_path(CONF) then check(true) end
  return r
end

keymap.add({ ["ctrl+alt+f"] = "fate:edit" })
