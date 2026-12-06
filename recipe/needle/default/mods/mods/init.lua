-- mod-version:3
-- mods: the Needle's mod manager. List, switch on and off, make a new one, open the folder, reload.
local core = require "core"
local common = require "core.common"
local command = require "core.command"
local config = require "core.config"

local DIR = USERDIR .. PATHSEP .. "mods"
local INIT = USERDIR .. PATHSEP .. "init.lua"

local function names()
  local out = {}
  for _, n in ipairs(system.list_dir(DIR) or {}) do
    local p = DIR .. PATHSEP .. n
    local info = system.get_file_info(p)
    if info then table.insert(out, (n:gsub("%.lua$", ""))) end
  end
  table.sort(out)
  return out
end

local function read(p) local f = io.open(p) if not f then return "" end local s = f:read("*a") f:close() return s end
local function write(p, s) local f = assert(io.open(p, "w")) f:write(s) f:close() end

local function pick(label, fn)
  core.command_view:enter(label, {
    submit = fn,
    suggest = function(text) return common.fuzzy_match(names(), text) end,
  })
end

command.add(nil, {
  ["mods:list"] = function()
    for _, n in ipairs(names()) do
      core.log("%s  %s", config.plugins[n] == false and "off" or "on ", n)
    end
    command.perform("core:open-log")
  end,
  ["mods:switch-off"] = function()
    pick("Switch off which mod?", function(n)
      local s = read(INIT):gsub("\nconfig%.plugins%." .. n .. " = false[^\n]*", "")
      write(INIT, s .. "\nconfig.plugins." .. n .. " = false   -- switched off by mods:switch-off\n")
      core.log("%s will be off after a restart (ctrl+shift+r)", n)
    end)
  end,
  ["mods:switch-on"] = function()
    pick("Switch on which mod?", function(n)
      write(INIT, (read(INIT):gsub("\nconfig%.plugins%." .. n .. " = false[^\n]*", "")))
      core.log("%s will be on after a restart (ctrl+shift+r)", n)
    end)
  end,
  ["mods:new"] = function()
    core.command_view:enter("Name of the new mod", { submit = function(n)
      local d = DIR .. PATHSEP .. n
      if system.get_file_info(d) then core.error("%s already exists", n) return end
      system.mkdir(d)
      write(d .. PATHSEP .. "init.lua", ([[
-- mod-version:3
-- %s: what it does, in one line.
local core = require "core"
local command = require "core.command"
local keymap = require "core.keymap"
local config = require "core.config"
local common = require "core.common"

config.plugins.%s = common.merge({ greeting = "hello" }, config.plugins.%s)

command.add(nil, {
  ["%s:hello"] = function() core.log("%%s from %s", config.plugins.%s.greeting) end,
})
keymap.add({ ["ctrl+alt+h"] = "%s:hello" })
]]):format(n, n, n, n, n, n, n))
      core.root_view:open_doc(core.open_doc(d .. PATHSEP .. "init.lua"))
      core.log("New mod %s: edit it, save, then restart (ctrl+shift+r)", n)
    end })
  end,
  ["mods:open-folder"] = function() system.exec(string.format("needle %q", DIR)) end,
  ["mods:edit"] = function()
    pick("Edit which mod?", function(n)
      local p = DIR .. PATHSEP .. n .. PATHSEP .. "init.lua"
      if not system.get_file_info(p) then p = DIR .. PATHSEP .. n .. ".lua" end
      core.root_view:open_doc(core.open_doc(p))
    end)
  end,
  ["mods:reload"] = function() command.perform("core:restart") end,
})
