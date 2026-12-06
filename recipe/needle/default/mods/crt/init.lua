-- mod-version:3
-- crt: the Needle's old-monitor screen. The glass itself (curve, bloom, burn-in, static, colour bleed,
-- jitter, sync, flicker, scanlines or pixels, ambient light, the frame) is drawn by the graphics chip in the
-- Needle's core (renderer.set_crt). This mod reads crt.conf, applies it whenever it's saved, and keeps the
-- screen moving while an effect moves by itself.
-- crt.conf lives next to init.lua. Presets are files in mods/crt/presets/: add your own the same way.
local core = require "core"
local common = require "core.common"
local config = require "core.config"
local command = require "core.command"
local style = require "core.style"
local RootView = require "core.rootview"

local CONF = USERDIR .. PATHSEP .. "crt.conf"
local PRESETS = USERDIR .. PATHSEP .. "mods" .. PATHSEP .. "crt" .. PATHSEP .. "presets"
local NUMBERS = { "saturation", "brightness", "contrast", "curvature", "bloom", "burn_in", "static", "chroma",
                  "jitter", "sync", "flicker", "scanlines", "ambient", "frame" }
local RASTER = { none = 0, scanlines = 1, pixels = 2 }

local crt = { enabled = true }
local gl = false         -- true when the core's CRT screen runs (else a lighter look drawn here)
local seen = nil

local function rgb(hex)
  local r, g, b = (hex or ""):match("^#?(%x%x)(%x%x)(%x%x)$")
  if not r then return nil end
  return { tonumber(r, 16), tonumber(g, 16), tonumber(b, 16) }
end

local function read(path)
  local out = {}
  local f = io.open(path)
  if not f then return nil end
  for line in f:lines() do
    local k, v = line:match("^%s*([%w_]+)%s+([^#]-)%s*$")
    if not k then k, v = line:match("^%s*([%w_]+)%s+(#%x+)") end
    if k and v and v ~= "" then out[k] = v end
  end
  f:close()
  return out
end

local function apply()
  local c = read(CONF)
  if not c then
    local d = read(PRESETS .. PATHSEP .. "shadow.conf")
    if d then
      local src = io.open(PRESETS .. PATHSEP .. "shadow.conf"):read("*a")
      local f = io.open(CONF, "w"); if f then f:write(src); f:close() end
      c = d
    else c = {} end
  end
  local t = { enabled = c.enabled ~= "off" and c.enabled ~= "false" }
  for _, k in ipairs(NUMBERS) do t[k] = tonumber(c[k]) end
  t.raster = RASTER[c.raster or "scanlines"] or 1
  t.phosphor, t.background, t.frame_colour = rgb(c.phosphor), rgb(c.background), rgb(c.frame_colour)
  crt = t
  crt.preset = c.preset
  if renderer.set_crt then gl = renderer.set_crt(t) end
  core.redraw = true
end

-- Without the core's CRT (no graphics chip): a lighter look, drawn over everything.
local draw = RootView.draw
function RootView:draw(...)
  draw(self, ...)
  if gl or not crt.enabled then return end
  local w, h = self.size.x, self.size.y
  local s = crt.scanlines or 0
  if s > 0 and crt.raster ~= 0 then
    local a = math.floor(255 * s * 0.5)
    for y = 0, h, math.max(2, math.floor(3 * SCALE)) do renderer.draw_rect(0, y, w, 1, { 0, 0, 0, a }) end
  end
  local v = crt.curvature or 0
  if v > 0 then
    local steps, band = 12, math.floor(math.min(w, h) * 0.12 / 12)
    for i = 0, steps - 1 do
      local a = math.floor(255 * math.min(1, v * 3) * ((steps - i) / steps) ^ 2 * 0.3)
      local o = i * band
      renderer.draw_rect(o, o, w - 2 * o, band, { 0, 0, 0, a })
      renderer.draw_rect(o, h - o - band, w - 2 * o, band, { 0, 0, 0, a })
      renderer.draw_rect(o, o + band, band, h - 2 * o - 2 * band, { 0, 0, 0, a })
      renderer.draw_rect(w - o - band, o + band, band, h - 2 * o - 2 * band, { 0, 0, 0, a })
    end
  end
  if (crt.static or 0) > 0 then
    local t = style.text
    for _ = 1, math.floor(crt.static * w * h / 3000) do
      renderer.draw_rect(math.random(0, w), math.random(0, h), 1, 1, { t[1], t[2], t[3], math.random(20, 90) })
    end
  end
end

-- Watch crt.conf (FATE and needle-crt change it too) and keep moving effects moving.
core.add_thread(function()
  apply()
  local tick = 0
  while true do
    tick = tick + 1
    if tick % 15 == 0 then
      local info = system.get_file_info(CONF)
      local m = info and info.modified
      if m ~= seen then seen = m; apply() end
    end
    if crt.enabled and ((crt.static or 0) > 0 or (crt.flicker or 0) > 0 or (crt.jitter or 0) > 0
        or (crt.sync or 0) > 0 or (crt.burn_in or 0) > 0) then
      core.redraw = true
    end
    coroutine.yield(1 / 30)
  end
end)

local function presets()
  local out = {}
  for _, f in ipairs(system.list_dir(PRESETS) or {}) do
    local n = f:match("^(.-)%.conf$")
    if n then table.insert(out, n) end
  end
  table.sort(out)
  return out
end

local function set(key, value)
  local lines, done = {}, false
  local f = io.open(CONF)
  if f then
    for line in f:lines() do
      local l = line
      if l:match("^%s*" .. key .. "%s") then l = string.format("%-12s%s", key, value); done = true end
      table.insert(lines, l)
    end
    f:close()
  end
  if not done then table.insert(lines, string.format("%-12s%s", key, value)) end
  f = io.open(CONF, "w"); f:write(table.concat(lines, "\n") .. "\n"); f:close()
  apply()
end

command.add(nil, {
  ["crt:preset"] = function()
    core.command_view:enter("CRT preset", {
      submit = function(name)
        local src = io.open(PRESETS .. PATHSEP .. name .. ".conf")
        if not src then core.error("No preset called %s", name) return end
        local body = src:read("*a"); src:close()
        local f = io.open(CONF, "w"); f:write(body); f:close()
        apply(); core.log("CRT: %s", name)
      end,
      suggest = function(text) return common.fuzzy_match(presets(), text) end,
    })
  end,
  ["crt:set"] = function()
    core.command_view:enter("CRT setting and value (like: curvature 0.3)", {
      submit = function(text)
        local k, v = text:match("^%s*([%w_]+)%s+(%S+)")
        if not k then core.error("Write a setting, a space, then its value") return end
        set(k, v)
      end,
      suggest = function(text)
        local all = { "enabled", "phosphor", "background", "raster", "frame_colour" }
        for _, k in ipairs(NUMBERS) do table.insert(all, k) end
        return common.fuzzy_match(all, text)
      end,
    })
  end,
  ["crt:toggle"] = function() set("enabled", crt.enabled and "off" or "on") end,
  ["crt:edit"] = function() core.root_view:open_doc(core.open_doc(CONF)) end,
})
