# Settings book
Where am I: GOLEM2.0's guides > Settings book. Back: [Start here](start.md). Words: [Glossary](glossary.md).
Every setting of GOLEM2.0: its starting value, its safe range, and what it does. Change one on TRUE NAME > Settings: AREA (R sets it back), or `golem-setting set NAME VALUE`. Your values live in /etc/golem/settings.conf and are kept by updates. Mods can't change the guards' settings (lantern_, mask_, asus_, update_, parts_send, cloud_autostart) nor the never-hang ones (the speed area).

## Contents
- [look](#look)
- [alerts](#alerts)
- [power](#power)
- [keys](#keys)
- [lantern](#lantern)
- [mask](#mask)
- [echo](#echo)
- [lab](#lab)
- [gada](#gada)
- [terminal](#terminal)
- [mods](#mods)
- [speed](#speed)

## look
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| animations | auto | auto,ultra-light,light,mid,full | How much moves: sand, drift, the letters' aura and writhe (Ultra light: still). |
| face | white-on-black | white-on-black,black-on-white | Silver letters on black, or ink on white (Negative). |
| textsize | normal | small,normal,big,huge | How big the letters are in FATE and the Start panel. |
| nightlight | off | off,soft,strong | A warm veil in the evening (grey with the black-and-white filter). |
| bw | off | off,on | The black-and-white filter for the text screens too. |
| red_alert | dark-red | dark-red,black-and-white | The Red alert: dark red (the one colour in GOLEM2.0, because it is an alert) or black and white. |
| look_pack | none | text | Which imported look pack is used (MIMIC > Import look). |
| letters_light_reach | 35 | 10-90 | How far the cursor light reaches, as a share of the screen's width. |
| pointer_speed | 5 | 1-10 | How fast the touchpad or mouse moves the lamp (the cursor) in the Start panel and FATE. |
| start_idle_seconds | 60 | 0-600 | Seconds without a key or the touchpad before the Start panel's words blow away like sand (any touch brings them back; 0: never). |
| sand_grains_light | 1200 | 0-4000 | Grains of sand on a page change, at the Light level. |
| sand_grains_mid | 4000 | 0-8000 | Grains of sand on a page change, at the Mid level. |
| sand_grains_full | 10000 | 0-20000 | Grains of sand on a page change, at the Full level. |

## alerts
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| alert_battery | 10 | 1-50 | The battery level (%) that raises a Red alert. |
| battery_worn_percent | 40 | 5-90 | Below this much of its first capacity, the battery page says it's worn out and should be replaced. |
| alert_disk | 90 | 50-99 | How full (%) a disk may get before a Red alert. |
| alert_usb | on | on,off | A Red alert when a new USB device asks to come in. |
| alert_presses | 3 | 1-10 | How many Space presses dismiss a Red alert. |

## power
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| idle_dim | 2 | 1-60,never | Minutes without a key before the screen dims. |
| idle_lock | 5 | 1-120,never | Minutes without a key before the screen locks. |
| sound_step | 5 | 1-25 | How much louder or quieter one press makes the sound, in percent (WEAVE > Sound). |
| brightness_steps | 10 | 2-50 | How many steps the screen's brightness has from dark to brightest (WEAVE > Brightness). |
| charge_stop | 80 | 50-100 | Where "stop charging" stops the battery, in percent (on laptops that allow it; WEAVE > Battery). |

## keys
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| key_repeat | normal | slow,normal,fast | How soon and how quickly a held key repeats. |

## lantern
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| lantern_blocklist | on | on,off | Trackers and ads from the blocklist answer nowhere. |
| lantern_lookup_first | on | on,off | No lookup, no connection: only addresses the Lantern looked up (and your own network) can be reached, so no hidden lookup server can be used by its bare address. |
| cloud_autostart | on | on,off | On the laptop you made the cloud: the cloud starts by itself each time the Lantern is lit (the Lantern still starts dark). |
| lantern_lookup_hours | 24 | 1-168 | How long an address the Lantern looked up stays reachable (hours). |
| asus_sync_minutes | 5 | 1-120 | How often the chosen folders sync with the Asus. |
| parts_send | off | off,ask,auto | The laptop's part list: off (it goes only when you send it: doas report parts), ask on a new laptop, or sent by itself when GOLEM2.0 goes online. |
| bt_scan_seconds | 10 | 5-60 | How long Bluetooth looks around when you press Scan. |

## mask
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| mask_ransom_files | 150 | 20-2000 | How many of my files a program may change... |
| mask_ransom_seconds | 10 | 2-120 | ...in this many seconds before it's paused (the ransomware stop). |
| mask_ransom_scrambled_files | 20 | 5-500 | Slow ransomware: how many of your files one program may scramble (random-looking, not a packed kind like .zip or .jpg) before it is paused. |
| mask_ransom_slow_minutes | 60 | 5-1440 | Slow ransomware: the window in which those scrambled files are counted (minutes). |
| mask_law_quiet_seconds | 30 | 5-600 | How long the map's guard waits before saying again that the same program was stopped. |
| mask_check_ms | 2000 | 200-10000 | The longest the map's guard spends checking one program (thousandths of a second); after it, it follows the map's last answer for that file and writes it in the truth log, so nothing ever freezes. |
| mask_stuck_seconds | 10 | 5-60 | If the map's guard gives no sign of life this long, the memory guard restarts it (truth log and Red alert), so it can never hold the laptop. |
| mask_outside_minutes | 5 | 1-120 | How often the Asus and the pendrive check each other's fingerprints. |

## echo
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| echo_diary_lines | 30 | 0-500 | How many past lines of its diary an Echo reads before answering. |
| echo_notes_chars | 6000 | 0-100000 | How much of its notes folder an Echo reads (letters). |
| echo_samples_chars | 2400 | 0-20000 | How much of its fed messages an Echo reads to copy how the person talks (letters). |
| echo_remembered_max | 50 | 1-500 | How many lines an Echo's remembered list keeps (the oldest go first). |
| echo_ext_seconds | 120 | 5-3600 | How long an extension an Echo uses may work before it's stopped. |
| echo_ext_output | 2000 | 100-20000 | How much of an extension's answer an Echo gets back (letters). |
| echo_creativity | 0.7 | 0-2 | A new Echo's creativity (0: always the same answer; higher: more surprising). |
| echo_length | 200 | 10-4000 | How long a new Echo's answers may be (pieces of words). |
| echo_remember_tokens | 2048 | 256-32768 | How much a new Echo can hold in mind at once (pieces of words). |

## lab
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| lab_steps | 500 | 1-1000000 | How many steps a new Lab run learns for. |
| lab_seed | 1 | 0-999999 | A new Lab run's seed (the same seed gives the same result). |
| lab_card_gb | 4 | 1-48 | The memory of the graphics card the Lab plans for (GB; the Asus has 4). |
| practice_memory_mb | 2048 | 1024-8192 | The practice room's memory (a whole GOLEM2.0 inside a pretend computer, for the learning corner); it starts only on a laptop with 3 times this. |
| practice_disk_mb | 4096 | 2048-32768 | The practice room's disk size (its own copy of GOLEM2.0 and an empty data room). |

## gada
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| gada_autosave_ms | 2000 | 500-60000 | How long after my last key GADA saves by itself (milliseconds). |
| gada_undo | 40 | 5-500 | How many steps Ctrl+Z can go back. |
| gada_suggest_after | 3 | 1-10 | How many letters before GADA offers words from my files. |
| gada_panel_width | 35 | 15-70 | How wide an extension's panel is, as a share of the screen. |
| gada_panel_max_lines | 2000 | 10-100000 | How many lines of the open file GADA sends to a panel. |
| gada_echo | (empty) | text | Which Echo the Echo panel talks to (empty: the first one). |
| gada_letters_per_height | 46 | 20-80 | Letter size: the screen's height divided by this (smaller number: bigger letters). |
| paste_outside_lines | 5 | 1-1000 | Pasting more lines than this into a file in GADA marks the file as from outside: it is asked about (a room suggested) instead of going on the map as Trusted by itself. |
| gada_tab_width | 4 | 2-8 | How many columns a Tab takes in GADA. |
| gada_recent | 20 | 5-100 | How many recently opened files GADA remembers (the dashboard shows the newest). |
| gada_suggestions | 5 | 0-9 | How many word suggestions GADA shows while typing (0: none). |
| gada_message_seconds | 4 | 1-30 | How long a message stays on GADA's bottom line, in seconds. |
| gada_cursor_blink_ms | 500 | 0-2000 | How fast GADA's cursor blinks, in thousandths of a second (0: it doesn't blink). |
| gada_page_lines | 30 | 5-200 | How many lines Page Up and Page Down move in GADA. |
| gada_crt | soft | off,soft,strong | GADA's CRT screen: an old tube's curved glass, glowing letters, scanlines and darker edges (Ctrl+Shift+L goes through them). |
| gada_crt_lines | 3 | 2-8 | The CRT look's scanlines: one dark line every this many pixels. |
| gada_terms_save_ms | 3000 | 500-60000 | How often GADA writes down its terminals' tabs and folders (so they come back), in thousandths of a second. |

## terminal
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| hindi_typing | phonetic | phonetic,inscript | How Alt+H types Hindi: phonetic (type how it sounds: namaste, नमस्ते) or InScript (India's standard keyboard). |
| terminal_shell | bash | bash,toolbox | The terminal's shell: bash (blocks, ✓/✗, prompt pieces) or the toolbox's sh. |
| terminal_scrollback | 10000 | 500-200000 | How many lines each terminal keeps to scroll back to. |
| terminal_history | 10000 | 100-1000000 | How many past commands are kept for searching and suggestions. |
| terminal_drawer_rows | 14 | 4-60 | How tall GADA's drawer terminal is (lines). |
| terminal_suggestions | on | on,off | Faint suggestions from history while typing (Right takes one). |
| terminal_dim_older | on | on,off | Older commands' output gets dimmer. |
| terminal_careful | on | on,off | A warning before commands that can erase a disk or the system. |
| terminal_graveyard | on | on,off | rm moves things to the graveyard (restorable) instead of deleting. |
| terminal_long_seconds | 10 | 1-3600 | A note on the bottom line when a command that took longer than this ends. |
| terminal_watch_seconds | 2 | 1-3600 | How often watch runs its command again. |
| terminal_explainer_echo | (empty) | text | An Echo that explains failed commands (after your y); empty: plain words only. |
| terminal_wheel_lines | 3 | 1-20 | How many lines one turn of the mouse wheel scrolls in the terminal. |

## mods
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| mods_safe_key | on | on,off | The safe-mode entry in the start menu (GOLEM2.0 with every mod off). |

## speed
| Setting | Start | Safe range | What it does |
|---|---|---|---|
| zram_percent | 50 | 0-150 | Compressed memory (squeezed with zstd, used before anything freezes), as a share of the memory; 0 switches it off. Used from the next start. |
| guard_warn_percent | 10 | 3-40 | Memory left (in %) when the guard writes a warning in the truth log. |
| guard_stop_percent | 4 | 1-20 | Memory left (in %) when the guard stops the biggest greedy thing (heavy jobs first) so nothing freezes. |
| guard_stall_percent | 40 | 10-90 | If every program waited for memory this much of the last 10 seconds, the guard steps in too. |
| first_priority | 8 | 0-15 | How far ahead of everything else my keys, FATE, the Start panel, GADA and the terminal go (higher = further ahead). |
| heavy_cpu_weight | 10 | 1-100 | The share of the processor the heavy jobs (Echo, the Lab, cages, Asus sync, Mask scans) get when something else wants it (everything else: 100). |
| heavy_memory_percent | 60 | 20-90 | The most memory each heavy job's group may use. Used from the next start. |
| room_memory_percent | 80 | 20-95 | The most memory each room (Trusted, Private, Online, and the mods' programs in them) may use. Used from the next start. |
| pids_max | 4096 | 256-32768 | The most programs each room, cage or heavy job may run at once (stops a runaway that keeps starting copies of itself). |
| rescue_key | on | on,off | Ctrl+Alt+Backspace: the rescue key (every heavy job stopped at once, stuck screens ended); works even when the screen is stuck. |
