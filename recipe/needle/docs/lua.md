# Lua in 30 minutes

Lua is a small language made to live inside programs. Game mods (World of Warcraft, Roblox) and the Needle use it.

## Values and variables
```lua
local name = "Shadow"        -- text (a string)
local n = 42                 -- numbers (whole or not: 3.5)
local ok = true              -- true / false
local nothing = nil          -- "no value"
print(name .. " " .. n)      -- .. joins text
```
Always write `local` for a new variable (without it, it's global and every mod sees it).

## Tables: Lua's one container
```lua
local list = { "a", "b", "c" }          -- a list; list[1] is "a" (lists start at 1)
local look = { colour = "amber", glow = 0.3 }
look.glow = 0.5                         -- same as look["glow"] = 0.5
print(#list)                            -- 3: the length
for i, v in ipairs(list) do print(i, v) end       -- each item of a list
for k, v in pairs(look) do print(k, v) end        -- each key of a table
```

## Decisions and loops
```lua
if n > 40 then print("big") elseif n > 10 then print("medium") else print("small") end
for i = 1, 10 do print(i) end
while n > 0 do n = n - 10 end
```
`~=` means "not equal". `and`, `or`, `not` combine conditions. Only `nil` and `false` count as false (0 is true).

## Functions
```lua
local function add(a, b) return a + b end
local twice = function(f, x) return f(f(x)) end
print(twice(function(x) return x * 2 end, 3))     -- 12
```
A function can return several values: `return a, b`, taken with `local x, y = f()`.

## Methods: the colon
`obj:fn(x)` is the same as `obj.fn(obj, x)`. The Needle uses this everywhere: `doc:insert(1, 1, "hi")`.
Defining one: `function Thing:hello() print(self.name) end`.

## Modules
`local core = require "core"` loads a module (a file that returns a table) once; every later `require` gets
the same table. That's why changing `config.plugins.x` in init.lua is seen by the mod later.

## Text
```lua
local s = "Hello Needle"
s:upper()  s:sub(1, 5)  s:find("Needle")  s:gsub("Needle", "FATE")  s:match("(%a+) (%a+)")
string.format("%s has %d letters", s, #s)
```
Patterns are Lua's small regular expressions: `%a` letter, `%d` digit, `%s` space, `.` any, `+` one or more,
`*` any number, `-` as few as possible, `^`/`$` start/end, `( )` capture.

## Errors
`error("message")` stops; `local ok, err = pcall(f)` runs `f` and catches its error instead of stopping.

That's enough to read every mod the Needle ships with. Next: [modding.md](modding.md).
