# FATE Handbook

FATE is a looks program: a game menu with the old Golem's look, and a settings panel that draws whatever
`fate.conf` says. FATE itself knows nothing about Wi-Fi or sound: every value comes from a command, and every
change runs one. So anything a command can do can be a row.

## The menu
The Windows key opens it from anywhere. **FATE**, **NEEDLE**, **SLUMBER** (and **INSTALL** on the pendrive).
↑↓ move (the diamond flies to the chosen word), **Enter** chooses, **Esc** goes back to what you were doing.
SLUMBER turns into SLEEP, RESTART, SWITCH OFF, BACK.

## The panel
Across the top: the tabs (SPELL, WEAVE, MIMIC, MEMORIES, TRUE NAME, and any you write). Left: the tab's pages.
Right: the page's rows. Bottom: what the chosen row does, or what just happened.

| Key | Does |
|---|---|
| Q / E (or Page Up / Down) | tab before / after |
| ↑ ↓ | move |
| → or Enter (on a page) | go into its rows |
| ← → (on a row) | pick a value. Nothing changes yet |
| **Enter** | **apply** the picked value. One press, always |
| Esc (or ← on a row that isn't a choice) | back: rows → pages → menu |

Values are shown on the row itself, never in a drop-down. All choices are in a line: the picked one is
bright, and the one in force now is underlined. A slider shows a bar and a mark where the value in force is.
Text rows are typed in place (Enter keeps, Esc cancels). Secret rows show dots.

If a command fails, its error shows at the bottom in red and the row keeps its value. FATE never crashes over
a row.

## MIMIC: FATE's own look
Always there, whatever `fate.conf` says. Its values are saved in `fate.conf` under `look`.

| Setting | Choices |
|---|---|
| Face | shadow (light on black) · negative (ink on white paper) |
| Colours | background, chosen row, dim, text, bright: any `#rrggbb` |
| Night light | off · warm · warmer |
| Red alert colour | dark-red · black-and-white |
| Animations | auto (high on the charger, light on battery) · ultra-light (no sand at all) · light · high |
| Drift | how much sand lets go of the menu words: off · gentle · strong |
| Dust in the air | off · sparse · normal · dense |
| Between pages | on/off: the page melts into sand and gathers into the next |
| Transition speed | slow · normal · fast |
| Smoothness | 60 or 30 frames a second |
| Waking up | gather (the words gather out of sand) · appear |
| Idle blow-away | after 1–30 minutes the menu words blow away; any key brings them back. Or never |
| Lamp cursor | on/off, size, glow, speed (how quickly it follows) |
| Ring when choosing | a ring of light rolls out on Enter |
| Letters shine near the lamp | on/off |
| Diamond mark | on/off |
| Font, text size | Golem Runes or any font name or file; small · normal · big · huge |
| Start picture | `moon`, or the path of your own picture |
| Menu sounds | on/off, volume |

## The starter panel
New accounts get a `fate.conf` with the old Golem's settings: SPELL (power and idle times, update, running
programs, startup, storage, about), WEAVE (Wi-Fi, Bluetooth, sound with volume as bars, screen, keyboard,
touchpad, drivers on/off, battery), MEMORIES (red alert), TRUE NAME (laptop name, time, keys). Change any of
it: it's yours. [fate-conf.md](fate-conf.md) explains every line.

## From the command line (and from the Needle)
| Command | Does |
|---|---|
| `fate` | open FATE |
| `fate menu` / `fate slumber` | open the menu / at SLUMBER |
| `fate WEAVE / Sound` | open FATE at a page |
| `fate check` | every mistake in fate.conf, with its line |
| `fate keys` | every shortcut |
| `fate get Volume` | a row's value |
| `fate set Brightness 40` | change a row without opening FATE |
| `fate alert "text"` | a red alert |

In the Needle: **ctrl+alt+f** opens fate.conf; saving it checks it, and FATE redraws itself at once.
