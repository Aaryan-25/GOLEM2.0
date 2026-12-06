# fate.conf reference

`~/.config/shadow/fate.conf` is FATE. Save it and FATE redraws itself at once, wherever you are in it.
`fate check` lists every mistake with its line. A mistake never stops FATE: the rest still works, and a
**MISTAKES** tab (in red) shows what's wrong.

## The shape
```
look                        FATE's own look (MIMIC writes here too)
  face   shadow
keys                        shortcuts for the whole system
  bind   Super+Return  needle
include  fate.d/*.conf      more files, read as if they were written here
tab WEAVE                   a big word along the top
  page Sound                a page inside it
    about  Volume and mute.
    choice Volume           a row: its kind, then its name
      read    pamixer --get-volume
      set     pamixer --set-volume {value}
      choices 0 25 50 75 100
      marks   · __ ____ ______ ________
      help    How loud everything is.
```
- The **first word** of each line says what it is. Indentation is only for reading.
- `#` starts a note when it stands alone: `# like this`. `#1c1c1c`, `a#b` and quoted `"#"` are not notes.
- Tabs and pages appear in the order written. The same tab name in two places (or two files) is one tab.
- **MIMIC** (FATE's look) is always added after WEAVE, or at the end if there's no WEAVE.

## Rows
| Kind | Shows | ←→ | Enter | Needs |
|---|---|---|---|---|
| `action` | its name | | runs `run` | `run` |
| `toggle` | on · off | pick | applies (with nothing picked, flips) | `set` (`read` to show the state) |
| `choice` | every choice in a line | pick | applies | `set`, `choices` |
| `slider` | a bar and the number | step by `range`'s step | applies | `set`, `range` |
| `text` | the value | | type in place, Enter keeps, Esc cancels | `set` |
| `show` | the value | | reads it again | `read` |
| `link` | › | | opens another page | `to` |

## Row lines
| Line | Meaning |
|---|---|
| `read COMMAND` | prints the value now. Run when the page opens and after every change |
| `set COMMAND` | changes it. `{value}` becomes the picked value, safely quoted |
| `run COMMAND` | what an action does |
| `help TEXT` | shown at the bottom while the row is chosen |
| `choices A B C` | a choice's (or toggle's) values. Quotes keep words together: `choices "very low" low` |
| `marks A B C` | draw these instead of the choices, one for one: `marks _ __ ___` |
| `style bars` | draw a choice as growing bars ▮ ▮▮ ▮▮▮ (no marks needed) |
| `range LOW HIGH [STEP]` | a slider's ends and step (step 1 if left out) |
| `every SECONDS` | read again every so often (battery, memory) |
| `admin` | runs as the system. No password is asked on Shadow Lantern |
| `secret` | a text row whose typing shows as dots. Its value reaches the command only as `$FATE_VALUE`, never in the command line |
| `to TAB / PAGE` | where a link goes |

**How values are read.** A toggle counts `on`, `yes`, `true`, `1`, `enabled` as on. A slider takes the first
number in the output. A choice matches a choice by name (ignoring case), or the nearest number if all choices
are numbers. A show row shows the whole output on one line.

**What a command gets.** Commands run with `sh -c`, so pipes, `&&` and scripts work. The picked value is in
`{value}` and also in `$FATE_VALUE`. A command's last line of output is shown when it succeeds; when it fails,
its error is shown in red. A read may take 8 seconds, a change 60, then it's stopped.

## Look
Under `look`, one line per setting: `face`, `animations`, `drift`, `dust`, `transitions`, `transition_speed`,
`lamp`, `lamp_size`, `lamp_glow`, `lamp_speed`, `ring`, `shine`, `diamond`, `picture`, `idle`, `waking`,
`night_light`, `sounds`, `sound_volume`, `red_alert`, `smoothness`, `font`, `font_size`, and the colours
`void`, `shade`, `mist`, `text`, `pale` (`#rrggbb`). The MIMIC tab lists every choice; see [fate.md](fate.md).

## Keys
```
keys
  bind  Super              menu          # a tap of the Windows key alone
  bind  Super+Return       needle
  bind  Ctrl+Alt+t         needle
  bind  XF86AudioMute      pamixer -t
```
`Super` (or `Win`), `Ctrl`, `Alt`, `Shift` joined with `+`, then a key name (`Return`, `BackSpace`, `space`,
`a`, `F5`, `XF86AudioRaiseVolume`, ...). The command can be anything; `menu`, `slumber`, `hide` mean FATE's.
Saved changes work at once.

## Your own settings store
`shadow-set KEY VALUE` and `shadow-get KEY [DEFAULT]` keep simple values in `~/.config/shadow/settings`.
Use them for rows that have no tool of their own:
```
    toggle  Focus mode
      read   shadow-get focus off
      set    shadow-set focus {value} && ~/scripts/focus {value}
```

## Examples
A whole page for a script of yours:
```
tab MINE
  page Backups
    about   My backup script.
    show    Last backup
      read   cat ~/.last-backup
    action  Back up now
      run    ~/scripts/backup.sh
      help   Copies ~/notes to the USB drive called BACKUP.
    choice  Keep
      read   shadow-get backups_keep 7
      set    shadow-set backups_keep {value}
      choices 3 7 14 30
```
A row that opens another page: `link Battery settings` + `to WEAVE / Battery`.

## Splitting it up
`include ~/.config/shadow/fate.d/*.conf` reads every file there, in name order, as if written in place. A tab
can live in its own file and be shared like a mod.
