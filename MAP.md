# MAP: where everything is

Every file in this repo, and where it ends up on the running GOLEM2.0. If a file isn't here, it shouldn't exist.
Written for whoever reads it next: me, a chat, or my own future AI.

## 1. The repo
| File | What it does |
|---|---|
| README.md, PLAN.md, DECISIONS.md, IDEAS.md, CHATS.md, MAP.md | The project's pages (see README) |
| CHAT-PROMPTS.md | The prompt that starts each chat |
| .gitignore | Files the computer makes by itself, kept out of the repo |
| **HANDOVER.md** | Where the Finisher stopped (5 Dec): the state, the open bug fix and update, Aaryan's wishes not built yet |
| **.github/workflows/cook.yml** | The "Cook GOLEM2.0" button: runs recipe/build.sh in a Void kitchen (the toolbox's source kept between cooks, since busybox.net is often down); uploads the pendrive file, the system room and the parts list |
| **.github/workflows/test.yml** | The "Test on a virtual laptop" button: starts the newest cook on a pretend computer, uses it like a person (tests/drive.py), checks the letterbox (and hands the Golem Key app to a second job on GitHub's Windows computer, tests/key-test.ps1); uses the newest cook of the branch it runs on; if everything passes **and it runs on main**, publishes it as a tested version (what `doas update` offers). Other branches only check. |
| tests/key-test.ps1 | The Golem Key app test on GitHub's Windows computer: makes the app's pendrive from the seed, logs in, checks memory, internet off/on, saves (make, list, delete, load = restart into it), proper shutdown, nothing left behind |
| tests/drive.py | The pretend person: types on the text port and checks every answer (also that going online makes the part list, with serials and MAC addresses, and notes it in the diary) |

## 2. The recipe (recipe/)
| File | What it does |
|---|---|
| **build.sh** | The recipe (also takes the starter-pack maker dracut off once the starter pack is made; removes ICU's language data, sound settings, most text converters, the parts-shop records and the unneeded parts of the hardware name list, printing each before/after size and writes who pulls it in into parts-received.txt), in steps: cooking tools → our toolbox → system room → parts → make it light → graphics and panel → our files → you → boot menu + letterbox → system room image → pendrive file |
| **parts.txt** | The strict list of parts asked from Void's shop (their helpers are listed in parts-received.txt after each cook) |
| toolbox.txt, toolbox-settings.txt | Our toolbox (BusyBox from source): only these tools, with these switches |
| firmware-keep.txt | The only firmware kept (Dell graphics, Intel and Realtek Wi-Fi) |
| drivers-remove.txt | Kernel driver folders removed (delete a line to bring one back) |
| graphics.sh | Builds our own Mesa (graphics-drivers.txt), SDL, the font and the Control Panel |
| graphics-drivers.txt | The only graphics drivers built: Intel (iris, crocus) + the fallback (swrast) |
| panel/panel.c | The Control Panel (C + SDL): draws every page from ONE template (rows of label, value, help + choices), F finds, typing, Enter twice for risky ones, the look (Face, text size, night light, filter, animations) at once, red alert overlay |
| panel/start-pages | The Start panel's pages (same template): CONTINUE, GADA, ECHO, FATE, MEMORIES, SLUMBER |
| tools/start, files/profile-start.sh | The Start panel after login on the first text screen (`start` reopens it); FATE opens the Control Panel (password) |
| panel/pages | The panel's pages (one shell file): `pages index`, `pages ID show`, `pages ID do ACTION`, `pages check` (tests) |
| desktop/ | **Lantern, the desktop (v1044)**, from Aaryan-25/lantern: `src/lantern.c` (a Wayland compositor on wlroots 0.19: one program full screen at a time, keys from lantern.conf, the Windows-key tap, lantern.sock), `src/menu.c` + `src/conf.c` (lantern-menu: the old Golem's sand menu, FATE, INFO; live pages), `lantern.conf` (Shadow Lantern's: every page), `docs/` (INFO's Lantern guides), `meson.build`; stb_truetype/stb_image come from the pinned stb |
| needle/ | **The Needle (v1044)**, from Aaryan-25/needle: `core/` (renwindow.c/.h: the CRT screen in Lite XL's core; patch.py), `default/` (init.lua, crt.conf, the mods: shadow, crt, fate, mods, terminal), `vendor/terminal` (adamharrison/lite-xl-terminal, MIT), `bin/` (needle, needle-crt), `docs/` |
| tools/golem-diagnose | WAR > Diagnostics: every test as Lantern live pages (overview, hardware, disks, memory, power, heat, network, drivers, guards, start, logs) |
| tools/golem-graphics | WEAVE > Graphics: the cards, their drivers, NVIDIA's open driver on/off, NVIDIA's own (downloaded on request), offload, power |
| tools/home | The Needle's front door: a numbered list in plain words each time its terminal opens (online, update, install onto this PC, pages, check the laptop, help) |
| tools/golem-clock | Sets the clock from the internet when it is more than 5 minutes wrong (a wrong clock breaks every secure site); the Lantern and update run it |
| tools/golem-system | SPELL > Advanced: the laptop's name, kernel settings, drivers loaded and blocked, hosts, environment, rooms and recovery (live pages); `boot` applies the kept ones at each start |
| tools/golem-set | One setting into /etc/golem/settings.conf (Lantern's rows) |
| panel/golem-input.c | Idle (dim after 2 min, lock after 5), key repeat, the text screens' look (filter, night light), and the Lantern's panic key (Ctrl+Alt+Esc) |
| panel/golem-watch | The red alert: battery low, pendrive almost full, new USB device; `golem-watch alert MSG` |
| unlock/module-setup.sh, golem-unlock.sh | The starter pack's unlock step: asks your password at every start (screen or text port) and opens the locked system room; on the very first start it locks the room with "arise" first |
| tools/golem-autologin | The first screen's login: one password per start (logs in by itself after the unlock; asks after an idle lock) |
| tools/save-pendrive | Game-like saves on the pendrive or an installed PC: a copy of the system room + your files, in /home/.saves (locked); loading goes through the other room and brings your files back on the next start |
| tools/golem-print | Printing without a print system: USB printers, or a network printer on port 9100 (WEAVE > Printing) |
| tools/golem-look | Look packs: checks a pack (grayscale PNG, image strips with timing, short WAV) and imports it into /home/.looks (MIMIC > Import look) |
| tools/golem-passwd | Changes your password everywhere: the login, the rooms' lock and the data room's second key (SPELL > Password uses it) |
| tools/golem-roomheader | Copies the data room's lock header to the start room and GOLEMBOX (opens with your password if the room's own is damaged) |
| tools/box | GOLEMBOX as a folder in my home (doas box open / close), to swap files with Windows |
| tools/stick | A USB stick I let in, as a folder in my home (doas stick open / close), never runnable from there |
| tools/guide | Every guide, one search over every guide, Info page and MAP.md, the offline helper (guide ask) |
| tools/practice | The practice room: a whole copy of GOLEM2.0 in a pretend computer, to learn on (the Asus) |
| docs/ | The guides (Start here, Flashing, Rescue, Handbook, Developer...); also in GOLEMBOX/guides and /usr/local/share/golem/guides |
| tools/bt | Bluetooth: off at every start; keyboards, mice, headphones; nothing pairs without your typed yes (WEAVE > Bluetooth) |
| tools/try | `try FILE`: asks Private, Online or Cage, then runs a file there (GADA's Shift+F5 uses it) |
| tools/golem-pack | Brings Echo's engine or GADA's helpers from GOLEMBOX/packs (fingerprint-checked; no internet needed) |
| files/grub.cfg | The boot menu: uses the disk it was started from (pendrive or a PC it was installed on), starts room A or B by their own IDs (golem/room.cfg in the start room decides which) |
| files/dracut.conf | Settings for the starter pack (works on any PC; can read USB pendrives). Used only while cooking: dracut and this file are taken off the finished system |
| files/inittab | What happens at startup: start script, login screen, text-port login (only if the computer has one), the panel's helpers (golem-input idle, golem-watch), Ctrl+Alt+Del, safe shutdown |
| files/start | The start script: opens the kernel's windows, wakes the hardware, makes/opens the data room, the letterbox (token pickup, boot diary) |
| files/serial-login | Login on the text port, only if the computer has one (the virtual test laptop); sleeps otherwise |
| files/issue | The words above the login screen |
| tools/gada-get | GADA's helpers on first use, after my yes: Git, clangd, gdb (one fingerprint-checked download) |
| gada/build-gada-pack.sh | While cooking: GADA's helpers as a separate download (Git and clangd from Void's signed shop, gdb built from GNU's pinned release without Python) |
| files/gada-run.txt | GADA's F5: how each kind of file runs (ending, then the command) |
| echo/feed.c | `echo-feed`: an Echo's feeding from chats (WhatsApp exports): who's in a chat; one person's messages with what they answered; voice notes to text |
| files/doas.conf | Who may use doas: only me, after my password |
| files/udhcpc.script | Writes down the address a network gives (Wi-Fi or phone) and its lookup servers (only the Lantern's lookup helper asks them); the first time online after each start, it sends the part list (`report parts`) in the background |
| files/github.conf | Which private repo reports and tasks use (golem-reports) |
| tools/wifi, tools/phone | Getting online (only while the Lantern is lit) |
| tools/lantern | The Lantern (WEAVE > Lantern): the firewall (nftables, dark at every start, lit from the panel, your own rules in /etc/golem/lantern/my-rules.nft), the panic (Ctrl+Alt+Esc), every new USB device waiting for your yes, the VPN (WireGuard or OpenVPN files in /etc/golem/lantern/vpn; while on, nothing goes around it), live connections and connection records, the lookup helper with the blocklist, secret lookups (DNS over HTTPS/TLS) stopped, plain records |
| lantern/where.c | `lantern-where`: which company and country an address belongs to (from a small file made while cooking from open, public-domain lists; nothing is asked online), which program owns a connection, and a site name's addresses (for the VPN's server) |
| tools/ask | Online AI through golem-reports (SPELL > Send to Claude): only the words I type go; the answer comes back; both kept in /home/.lantern/ask |
| tools/friend | Inside the Golem Key app: the friend's files (list, copy, change) and the SWAP folder, over the private line (`doas friend ...`) |
| tools/asus | The Asus as my cloud: the private tunnel (tailscale, with my own Headscale on the Asus, no company servers or relays), the folders I choose syncing both ways (rsync), and `asus serve` to be the Asus |
| tools/mask | The Mask: the chained truth log (/home/.mask/truth.log, kept forever), the start check of every system file (list: /usr/local/lib/golem/system.sha256; its fingerprint: golem/a.sum, b.sum in the start room), system files locked (/usr read-only), kernel hardening, verified start with the security chip (TPM) |
| gada/term.h | GADA's own terminal engine: the screen of cells (Hindi letters joined), long scroll-back, the full-screen programs' screen, xterm codes, the mouse, command blocks from the shell's marks (start, end, result, folder, time, memory), recording |
| gada/termui.h | GADA as a very nice terminal: tabs and splits, blocks (+/x, jump, fold, copy, rerun), error lines, history suggestions, completion, clipboard history, search, paths, Hindi keys (InScript), explaining failures (plain words or an Echo after y), spells, watch, recording and playback, the careful warning, long-command notes, Info (Ctrl+I) |
| gada/panels.h | GADA hosts panels: extensions draw beside or below the code by short notes (text, headings, code, a picture); the Echo panel |
| gada/settings.h | GADA reads every number from the settings (gset) |
| files/gada-shellrc | The terminal's bash setup: the invisible marks around each command, the prompt from pieces, the graveyard (rm, grave), j (jump to a folder) |
| files/gada-errors.txt | The terminal's error words (lines with them are highlighted; edit freely) |
| files/gada-explain.txt | Plain-words explanations of common failures (Ctrl+Shift+X; edit freely) |
| files/gada-spells-example.txt | How a spell is written (name|command) |
| tools/golem-ext | One extension system for all of GOLEM2.0: list, switch on (mapped, with its room) and off, add, the guide, the examples |
| tools/golem-ext-run | Starts a switched-on extension in its room, talking by short notes (no password: doas.conf) |
| tools/echo-talk | GADA's Echo panel talks to an Echo (chat only; no password: doas.conf) |
| extensions/guide.md | The extensions' guide (every place it plugs in, the notes both ways, three examples) |
| extensions/clock, extensions/calculator, extensions/markdown-preview | The examples: two for Echo, one for GADA |
| tools/golem-mod | Mods like a game's: add, on/off, load order, clashes, Info, apply (the guards refused), pages and hidden pages, safe mode |
| tools/golem-setting | Every setting: its value, starting value, safe range and what it does; set (inside the range) and reset |
| settings/settings.txt | The list of every setting in GOLEM2.0 (area, key, starting value, safe range, what it does) |
| tools/golem-key | My own update key: made with its own password, backed up, signs; updates are accepted only if signed with it |
| info/make-info.sh, info/components.txt, info/limits.txt | Kitchen only: the Info (key I) for every page, tab and part, simple and deep, made from what's really there |
| echo/recipe.txt | An Echo's starting recipe: what its brain receives, as one plain file |
| echo/avatar.c | Kitchen only: draws an Echo's starting pictures (idle, thinking, speaking, working, refusing) |
| lab/merge.py | The Lab's "Make an Echo from this": the add-on merged in, the brain turned into GGUF (llama.cpp's converter), in the Lab's room |
| mask/law.c | `mask-law` (started at boot, kept running): the map is the law: every program start is checked against the built-in map (every system file's fingerprint) and my map (/home/.mask/map.txt); anything else is stopped first and asked about once (Trusted / Online / Private / Cage / Block), and each program runs only in its room |
| mask/watch.c | `mask-watch` (started at boot, kept running): sees every file written and by which program (guarded files: Red alert), pauses a program changing many of my files fast, Red alert for unknown programs, checks its partner (golem-watch) |
| tools/room | The Mask's rooms (zones, part 1): Trusted, Private (no internet), Online (only its sites, if it has a list); my files hidden in Private and Online; each room a kernel group the Lantern can tell apart |
| tools/cage | The Mask's cages (zones, part 2): whole pretend computers with a tiny Linux for dangerous software; files handed in, nothing comes out; internet off by default; reset to clean |
| cage/build-qemu.sh | While cooking: the cages' engine, our own small QEMU (x86_64 only, no screens), from one pinned commit; kept between cooks |
| cage/build-cage.sh, cage/cage-init | While cooking: the cage's tiny Linux (our kernel, the toolbox, a few drivers) and its first program |
| tools/echoes | Echo (item 5): my own AIs, offline: the engine and brains as fingerprint-checked downloads, Echo cards, chat in its own room, diary memory, rules, notes, permissions, compare, describe, voice notes, extensions, saves and carry, STOP (Ctrl+Alt+End) |
| echo/build-echo.sh | While cooking: Echo's engine (llama.cpp + whisper.cpp, pinned commits, every x86 processor), packed as the separate download echo-pack.tar.xz; its fingerprint goes into the system |
| panel/letters.h | GOLEM's letters for the panel and GADA's menus: Grenze Gotisch Black and Golem Jaini Heavy, joined by HarfBuzz; silver, lit near the cursor, breathing aura and slow writhe by animation level |
| fonts/heavy.pe | Kitchen only (FontForge script): makes Jaini heavier and renames it Golem Jaini Heavy |
| gada/gada.c | GADA (item 6), the editor and terminal: one screen with the sidebar (FILES, SEARCH, GIT, RUN, EXTEND), the code (file tabs, black-and-white colouring, auto-indent, matching brackets), the drawer (a terminal), the bottom line (honest SAVED, the gada's lane); opens the screen as admin then becomes you; the dashboard (today, pinned, recent, last session), word suggestions, spell check (hunspell), F5 by gada-run.txt; GIT tab (changes, commit, push, pull), problems (clangd), debugger (gdb) |
| tools/lab, lab/tiny.py, lab/lora.py, lab/teach.py, lab/mix.py, lab/fit.py, lab/lock.txt | The Lab: runs as folders (every setting, seed, data version, curve, samples, results, notebook), clone-and-change-one-thing, will-it-fit, the overnight queue, compare, inside the brain, say, blind tests, the data lab, thumbs (feedback), teacher → student, mixing; its trainers run only in the Lab's room on the Asus with the Lab's own Python (a separate download: python-build-standalone + every package pinned by fingerprint) |
| files/lantern-dnsmasq.conf | The Lantern's lookup helper (dnsmasq, built while cooking from its pinned 2.93 source with nftset, so every address it looks up goes into the firewall's looked-up list) settings: every site-name lookup, the blocklist, your own blocked sites, the records |
| files/lantern-usb.rules | Tells the Lantern when a new USB device arrives (it arrives switched off and waits); keeps a Bluetooth radio off unless Bluetooth is on |
| files/bt-dbus.conf | D-Bus's rules while Bluetooth is on: admin only, plus the headphones' sound helper |
| tools/report, tools/task | Talking to Claude through golem-reports; `report parts` sends this laptop's part list to parts/LAPTOP.txt (serials and MAC addresses included), only if it changed |
| laptops/*.txt | The laptop cards: how each laptop is recognised (maker and model) and every driver and firmware it needs (Dell Latitude 3180, Asus TUF F15 FX506LH, any other computer). The cook keeps them all and stops if one is missing |
| tools/golem-install | Install onto this PC (SPELL page): erases a disk of this PC (never the pendrive or a USB drive; only after ERASE) and copies the boot menu, this system and your files there |
| tools/laptop | Which laptop this is (from the cards); `laptop check` (tests) |
| tools/update | Updates into the other room (inside the Golem Key app: one automatic save first) |
| tools/save | Game-like saves, inside the Golem Key app only: list, make, load, delete (asks Windows over the private line "golem.key"); also switches the app's internet for `wifi` |
| key/engine.sh | While cooking: gets QEMU for Windows from MSYS2 (pinned keys → signed list → each package's fingerprint), keeps only the engine and the helper files it names; lists every package in engine-received.txt |
| key/key.ps1, key/GOLEM-KEY.cmd | The Golem Key app (Windows side): double-click GOLEM-KEY.cmd; key.ps1 makes the app's pendrive from the seed once, starts QEMU full screen (memory auto, internet off), and serves GOLEM2.0's requests (saves, internet, the friend's files and SWAP) |

## 3. The pendrive
| Room (partition) | Name | What's in it |
|---|---|---|
| 1 | golem-start (FAT, 64 MB) | The boot menu (EFI/BOOT/BOOTX64.EFI), and golem/room.cfg (which room starts) |
| 2 | golem-a (1 GB) | System room A |
| 3 | golem-b (1 GB) | System room B (empty until the first update) |
| 1 | golem-start (FAT, 256 MB) | The boot menu, and each room's kernel and starter pack (golem/a, golem/b): outside the lock, so it can start them; the Mask's fingerprints of each room's system-file list (golem/a.sum, b.sum) |
| 2, 3 | golem-a, golem-b (1 GB each) | The system rooms, **locked with your password** (LUKS2) |
| 4 | golem-box (exFAT, 32 GB) | The letterbox, GOLEMBOX: README.TXT, GOLEM-DIARY.TXT, your token file until it's picked up, and the Golem Key app (GOLEM-KEY.cmd; golem-key/: engine, key.ps1, seed.img until the app's first run, then golem-key.qcow2 with all saves (disk saves), vars.qcow2). In the pendrive file it's a small FAT32 room just big enough for the app; the first start grows it to 32 GB exFAT (half the free space on a smaller pendrive) and makes the app's seed (a copy of the start room and the running system room) |
| 5 | golem-data (the rest) | The data room: /home (made on the first start) |

## 4. On the running system (our files only)
| Where | What |
|---|---|
| /usr/local/bin/busybox (+ init, getty, login, sh, passwd, reboot, poweroff) | Our toolbox |
| /usr/local/bin/wifi, phone, report, task, update, save, save-pendrive, laptop, golem-install, golem-passwd, golem-roomheader, try, golem-pack, bt, box, guide, practice, golem-autologin, golem-print, golem-look, lantern, ask, friend, asus, mask, mask-watch, room, cage, qemu-system-x86_64, echoes, lab, gada, start, panel, golem-input, golem-watch |
| /usr/local/bin/lantern-where, /usr/local/lib/golem/where.db.xz, where.version | Who addresses belong to (sapics/ip-location-db user-country + origin-asn, PDDL, pinned and fingerprint-checked while cooking); unpacked once into /home/.lantern/where.db |
| /usr/local/lib/golem/blocklist.gz | The blocklist (StevenBlack's hosts list, MIT licence, pinned and fingerprint-checked while cooking) |
| /etc/golem/lantern/ | The Lantern: dnsmasq.conf; your blocked sites (block.txt), USB devices allowed every time (usb-always.txt), your own firewall rules (my-rules.nft), your VPN files (vpn/, admin only) |
| /usr/lib/udev/rules.d/90-golem-lantern-usb.rules, /etc/resolv.conf | New USB devices to the Lantern; every lookup asks 127.0.0.1 (the Lantern) |
| /home/.lantern/ | The Lantern's plain readable records (admin only): lookups.txt (every lookup), connections.txt (every connection when it ends: when, program, site, company, country, how long, how much), records.txt (USB, panics), where.db |
| /run/golem/lantern/ | The Lantern now: state (dark/lit), rules.nft, the blocklist unpacked, the network's lookup servers (upstream), USB devices waiting |
| /usr/local/lib/golem/pages, start-pages | The Control Panel's and the Start panel's pages |
| /etc/profile.d/golem-start.sh | Opens the Start panel after login on the first text screen |
| /usr/local/lib/golem/laptops/ | The laptop cards | Our tools and the Control Panel |
| /usr/local/lib/ | Our Mesa and SDL |
| /usr/local/share/golem/ | GOLEM's letters: Grenze Gotisch Black (Omnibus-Type, OFL, pinned at commit 7b5eac16, fingerprint 7b6a7c26…), Golem Jaini Heavy (Ek Type's Jaini, OFL, from google/fonts 659809ed, fingerprint 67224e60…, made heavier in the kitchen and renamed), Cutive Mono for GADA's code (google/fonts 659809ed, fingerprint 96a36a00…); their licences in licences/ |
| /etc/inittab, /etc/issue, /etc/doas.conf | From recipe/files/ |
| /etc/golem/start, serial-login, udhcpc.script, github.conf | From recipe/files/ |
| /etc/golem/version | Which version this is |
| /etc/golem/parts-received.txt | Every part that arrived from Void, with sizes |
| /etc/golem/github-token, wifi.conf, settings.conf | Your token, Wi-Fi network and every Control Panel setting (admin-only; kept by updates) |
| /etc/golem/rooms.key | The room key (random, made on the first start, admin-only, inside the locked system room): opens the data room by itself; lets updates and Install copy the lock |
| /usr/local/lib/golem/system.sha256, system-etc.txt | The Mask's lists: every system file's fingerprint, and every file the cook put in /etc (mask audit) |
| /home/.rooms/trusted, private, online | Each room's own folder (its home inside the room) |
| /etc/golem/lantern/sites-online.txt | The Online room's site list |
| /usr/local/lib/golem/cage-initramfs.img, /usr/local/share/qemu/ | The cage's tiny Linux; the cage engine's three firmware files |
| /usr/local/lib/golem/echo-pack.sha256 | The fingerprint of Echo's engine download |
| /home/.echo/ | Echo: engine/, brains/ (shelf.txt), echos/NAME/ (card, diary, notes), extensions/, saves/ |
| /usr/local/lib/golem/lab/ | The Lab's trainers and its pinned package list (text; they run only with the Lab's own Python) |
| /home/.lab/ | The Lab: engine/ (its Python, only in the Lab's room), runs/, queue.txt |
| /home/.cages/NAME/ | A cage: its disk, files handed in (inbox.tar), its internet switch |
| /etc/golem/mask-allowed.txt | Programs outside the system files allowed to run (mask allow) |
| /home/.mask/ | The Mask: truth.log (chained, kept forever), start-chain.a/b (the good start, as the security chip recorded it) |
| /home/.lantern/asus/ | The tunnel's state, sync records; on the Asus also Headscale and the synced folders |
| /home/.saves/, /home/.looks/ | Your pendrive saves and imported look packs (inside the locked data room) |
| /run/golem/rooms/ | Shortcuts to the rooms of the disk GOLEM2.0 started from (start, a, b, box, data); every tool uses these |
| /run/golem/alert, alerts.log | The red alert showing now, and this start's alerts (gone at power-off) |
| /etc/ld.so.conf.d/golem.conf | Lets programs find /usr/local/lib |
| /home/.update/history.txt | Every update: from which version and room to which |
| /home/.parts-sent/LAPTOP | The fingerprint of the part list last sent for each laptop (so it's sent again only if parts change) |
| /run/parts-result, /tmp/parts.txt | This start's part list and what happened to it (gone at power-off) |

Everything else on the system comes from Void's parts (see /etc/golem/parts-received.txt). **To do (Keeper):** list and explain the Void files that change behaviour: hardware-waker rules, login scripts, PAM settings.

## The machine part (the Mask reads this)
```golem-map
/bin	link:usr/bin	trusted	void:base-files
/lib	link:usr/lib	trusted	void:base-files
/lib32	link:usr/lib32	trusted	void:base-files
/lib64	link:usr/lib	trusted	void:base-files
/sbin	link:usr/bin	trusted	void:base-files
/usr/*	-	auto	cook
/etc/*	-	auto	cook
/boot/*	-	auto	cook
/var/*	-	auto	cook
start:/*	-	start	cook
box:/*	-	windows	cook
repo:.github/workflows/check.yml	-	kitchen	ours
repo:.github/workflows/cook.yml	-	kitchen	ours
repo:.github/workflows/test.yml	-	kitchen	ours
repo:.gitignore	-	kitchen	ours
repo:.shellcheckrc	-	kitchen	ours
repo:CHAT-PROMPTS.md	-	kitchen	ours
repo:CHATS.md	-	kitchen	ours
repo:DECISIONS.md	-	kitchen	ours
repo:HANDOVER.md	-	kitchen	ours
repo:IDEAS.md	-	kitchen	ours
repo:MAP.md	-	kitchen	ours
repo:PLAN.md	-	kitchen	ours
repo:README.md	-	kitchen	ours
repo:recipe/build.sh	-	kitchen	ours
repo:recipe/cage/build-cage.sh	-	kitchen	ours
repo:recipe/cage/build-qemu.sh	-	kitchen	ours
repo:recipe/cage/cage-init	-	kitchen	ours
repo:recipe/desktop/docs/BUILD/lantern-conf.md	-	kitchen	ours
repo:recipe/desktop/docs/LEARN/lantern.md	-	kitchen	ours
repo:recipe/desktop/lantern.conf	-	kitchen	ours
repo:recipe/desktop/meson.build	-	kitchen	ours
repo:recipe/desktop/src/conf.c	-	kitchen	ours
repo:recipe/desktop/src/conf.h	-	kitchen	ours
repo:recipe/desktop/src/lantern.c	-	kitchen	ours
repo:recipe/desktop/src/menu.c	-	kitchen	ours
repo:recipe/desktop/vendor/stb_image.h	-	kitchen	ours
repo:recipe/desktop/vendor/stb_truetype.h	-	kitchen	ours
repo:recipe/docs/backup.md	-	kitchen	ours
repo:recipe/docs/developer.md	-	kitchen	ours
repo:recipe/docs/echo-and-lab.md	-	kitchen	ours
repo:recipe/docs/errors.md	-	kitchen	ours
repo:recipe/docs/extensions-and-mods.md	-	kitchen	ours
repo:recipe/docs/faq.md	-	kitchen	ours
repo:recipe/docs/first-day.md	-	kitchen	ours
repo:recipe/docs/flashing.md	-	kitchen	ours
repo:recipe/docs/glossary.md	-	kitchen	ours
repo:recipe/docs/golem-key.md	-	kitchen	ours
repo:recipe/docs/handbook.md	-	kitchen	ours
repo:recipe/docs/keys.md	-	kitchen	ours
repo:recipe/docs/laptops.md	-	kitchen	ours
repo:recipe/docs/learning.md	-	kitchen	ours
repo:recipe/docs/make-settings.sh	-	kitchen	ours
repo:recipe/docs/porting.md	-	kitchen	ours
repo:recipe/docs/privacy.md	-	kitchen	ours
repo:recipe/docs/rescue.md	-	kitchen	ours
repo:recipe/docs/security.md	-	kitchen	ours
repo:recipe/docs/settings.md	-	kitchen	ours
repo:recipe/docs/start.md	-	kitchen	ours
repo:recipe/docs/truth-log.md	-	kitchen	ours
repo:recipe/drivers-remove.txt	-	kitchen	ours
repo:recipe/echo/avatar.c	-	kitchen	ours
repo:recipe/echo/build-echo.sh	-	kitchen	ours
repo:recipe/echo/feed.c	-	kitchen	ours
repo:recipe/echo/recipe.txt	-	kitchen	ours
repo:recipe/extensions/calculator/card.txt	-	kitchen	ours
repo:recipe/extensions/calculator/run	-	kitchen	ours
repo:recipe/extensions/clock/card.txt	-	kitchen	ours
repo:recipe/extensions/clock/run	-	kitchen	ours
repo:recipe/extensions/guide.md	-	kitchen	ours
repo:recipe/extensions/markdown-preview/card.txt	-	kitchen	ours
repo:recipe/extensions/markdown-preview/run	-	kitchen	ours
repo:recipe/files/bt-dbus.conf	-	kitchen	ours
repo:recipe/files/doas.conf	-	kitchen	ours
repo:recipe/files/dracut.conf	-	kitchen	ours
repo:recipe/files/gada-errors.txt	-	kitchen	ours
repo:recipe/files/gada-explain.txt	-	kitchen	ours
repo:recipe/files/gada-run.txt	-	kitchen	ours
repo:recipe/files/gada-shellrc	-	kitchen	ours
repo:recipe/files/gada-spells-example.txt	-	kitchen	ours
repo:recipe/files/github.conf	-	kitchen	ours
repo:recipe/files/grub.cfg	-	kitchen	ours
repo:recipe/files/grubenv.sh	-	kitchen	ours
repo:recipe/files/inittab	-	kitchen	ours
repo:recipe/files/issue	-	kitchen	ours
repo:recipe/files/lantern-dnsmasq.conf	-	kitchen	ours
repo:recipe/files/lantern-usb.rules	-	kitchen	ours
repo:recipe/files/profile-start.sh	-	kitchen	ours
repo:recipe/files/serial-login	-	kitchen	ours
repo:recipe/files/start	-	kitchen	ours
repo:recipe/files/udhcpc.script	-	kitchen	ours
repo:recipe/firmware-keep.txt	-	kitchen	ours
repo:recipe/fonts/heavy.pe	-	kitchen	ours
repo:recipe/gada/build-gada-pack.sh	-	kitchen	ours
repo:recipe/gada/gada.c	-	kitchen	ours
repo:recipe/gada/panels.h	-	kitchen	ours
repo:recipe/gada/settings.h	-	kitchen	ours
repo:recipe/gada/term.h	-	kitchen	ours
repo:recipe/gada/termui.h	-	kitchen	ours
repo:recipe/graphics-drivers.txt	-	kitchen	ours
repo:recipe/graphics.sh	-	kitchen	ours
repo:recipe/info/components.txt	-	kitchen	ours
repo:recipe/info/limits.txt	-	kitchen	ours
repo:recipe/info/make-info.sh	-	kitchen	ours
repo:recipe/info/pages.txt	-	kitchen	ours
repo:recipe/key/GOLEM-KEY.cmd	-	kitchen	ours
repo:recipe/key/engine.sh	-	kitchen	ours
repo:recipe/key/key.ps1	-	kitchen	ours
repo:recipe/lab/fit.py	-	kitchen	ours
repo:recipe/lab/lock.txt	-	kitchen	ours
repo:recipe/lab/lora.py	-	kitchen	ours
repo:recipe/lab/merge.py	-	kitchen	ours
repo:recipe/lab/mix.py	-	kitchen	ours
repo:recipe/lab/teach.py	-	kitchen	ours
repo:recipe/lab/tiny.py	-	kitchen	ours
repo:recipe/lantern/where.c	-	kitchen	ours
repo:recipe/laptops/any.txt	-	kitchen	ours
repo:recipe/laptops/asus-tuf-fx506lh.txt	-	kitchen	ours
repo:recipe/laptops/dell-latitude-3180.txt	-	kitchen	ours
repo:recipe/map/make-map.sh	-	kitchen	ours
repo:recipe/mask/ask-mask.h	-	kitchen	ours
repo:recipe/mask/law.c	-	kitchen	ours
repo:recipe/mask/patch-runner.sh	-	kitchen	ours
repo:recipe/mask/watch.c	-	kitchen	ours
repo:recipe/needle/bin/needle	-	kitchen	ours
repo:recipe/needle/bin/needle-crt	-	kitchen	ours
repo:recipe/needle/core/patch.py	-	kitchen	ours
repo:recipe/needle/core/renwindow.c	-	kitchen	ours
repo:recipe/needle/core/renwindow.h	-	kitchen	ours
repo:recipe/needle/default/crt.conf	-	kitchen	ours
repo:recipe/needle/default/init.lua	-	kitchen	ours
repo:recipe/needle/default/mods/crt/init.lua	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/amber.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/clean.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/dos.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/futuristic.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/green.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/mainframe.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/shadow.conf	-	kitchen	ours
repo:recipe/needle/default/mods/crt/presets/vintage.conf	-	kitchen	ours
repo:recipe/needle/default/mods/fate/init.lua	-	kitchen	ours
repo:recipe/needle/default/mods/mods/init.lua	-	kitchen	ours
repo:recipe/needle/default/mods/shadow/init.lua	-	kitchen	ours
repo:recipe/needle/default/mods/terminal/init.lua	-	kitchen	ours
repo:recipe/needle/docs/lua.md	-	kitchen	ours
repo:recipe/needle/docs/modding.md	-	kitchen	ours
repo:recipe/needle/docs/needle.md	-	kitchen	ours
repo:recipe/needle/vendor/terminal/LICENSE	-	kitchen	ours
repo:recipe/needle/vendor/terminal/init.lua	-	kitchen	ours
repo:recipe/needle/vendor/terminal/src/libterminal.c	-	kitchen	ours
repo:recipe/needle/vendor/terminal/src/lite_xl_plugin_api.h	-	kitchen	ours
repo:recipe/panel/golem-input.c	-	kitchen	ours
repo:recipe/panel/golem-watch	-	kitchen	ours
repo:recipe/panel/letters.h	-	kitchen	ours
repo:recipe/panel/pages	-	kitchen	ours
repo:recipe/panel/panel.c	-	kitchen	ours
repo:recipe/panel/start-pages	-	kitchen	ours
repo:recipe/parts.txt	-	kitchen	ours
repo:recipe/settings/settings.txt	-	kitchen	ours
repo:recipe/speed/guard.c	-	kitchen	ours
repo:recipe/speed/speed.h	-	kitchen	ours
repo:recipe/toolbox-settings.txt	-	kitchen	ours
repo:recipe/toolbox.txt	-	kitchen	ours
repo:recipe/tools/ask	-	kitchen	ours
repo:recipe/tools/asus	-	kitchen	ours
repo:recipe/tools/box	-	kitchen	ours
repo:recipe/tools/bt	-	kitchen	ours
repo:recipe/tools/cage	-	kitchen	ours
repo:recipe/tools/echo-talk	-	kitchen	ours
repo:recipe/tools/echoes	-	kitchen	ours
repo:recipe/tools/friend	-	kitchen	ours
repo:recipe/tools/gada-get	-	kitchen	ours
repo:recipe/tools/golem-autologin	-	kitchen	ours
repo:recipe/tools/golem-clock	-	kitchen	ours
repo:recipe/tools/golem-diagnose	-	kitchen	ours
repo:recipe/tools/golem-ext	-	kitchen	ours
repo:recipe/tools/golem-ext-run	-	kitchen	ours
repo:recipe/tools/golem-graphics	-	kitchen	ours
repo:recipe/tools/golem-install	-	kitchen	ours
repo:recipe/tools/golem-key	-	kitchen	ours
repo:recipe/tools/golem-look	-	kitchen	ours
repo:recipe/tools/golem-mod	-	kitchen	ours
repo:recipe/tools/golem-pack	-	kitchen	ours
repo:recipe/tools/golem-passwd	-	kitchen	ours
repo:recipe/tools/golem-print	-	kitchen	ours
repo:recipe/tools/golem-roomheader	-	kitchen	ours
repo:recipe/tools/golem-set	-	kitchen	ours
repo:recipe/tools/golem-setting	-	kitchen	ours
repo:recipe/tools/golem-system	-	kitchen	ours
repo:recipe/tools/guide	-	kitchen	ours
repo:recipe/tools/home	-	kitchen	ours
repo:recipe/tools/lab	-	kitchen	ours
repo:recipe/tools/lantern	-	kitchen	ours
repo:recipe/tools/laptop	-	kitchen	ours
repo:recipe/tools/mask	-	kitchen	ours
repo:recipe/tools/phone	-	kitchen	ours
repo:recipe/tools/practice	-	kitchen	ours
repo:recipe/tools/report	-	kitchen	ours
repo:recipe/tools/room	-	kitchen	ours
repo:recipe/tools/save	-	kitchen	ours
repo:recipe/tools/save-pendrive	-	kitchen	ours
repo:recipe/tools/start	-	kitchen	ours
repo:recipe/tools/stick	-	kitchen	ours
repo:recipe/tools/task	-	kitchen	ours
repo:recipe/tools/try	-	kitchen	ours
repo:recipe/tools/update	-	kitchen	ours
repo:recipe/tools/wifi	-	kitchen	ours
repo:recipe/unlock/golem-unlock.sh	-	kitchen	ours
repo:recipe/unlock/module-setup.sh	-	kitchen	ours
repo:tests/board.sh	-	kitchen	ours
repo:tests/decisions.py	-	kitchen	ours
repo:tests/decisions.txt	-	kitchen	ours
repo:tests/docs-check.py	-	kitchen	ours
repo:tests/docs-check.sh	-	kitchen	ours
repo:tests/drive.py	-	kitchen	ours
repo:tests/info-check.sh	-	kitchen	ours
repo:tests/key-test.ps1	-	kitchen	ours
repo:tests/layout.py	-	kitchen	ours
repo:tests/map-check.sh	-	kitchen	ours
repo:tests/numbers.py	-	kitchen	ours
repo:tests/part.py	-	kitchen	ours
repo:tests/parts-map.txt	-	kitchen	ours
repo:tests/speed.py	-	kitchen	ours
repo:tests/touched.sh	-	kitchen	ours
```
