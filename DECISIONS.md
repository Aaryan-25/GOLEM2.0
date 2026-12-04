# Decisions

Everything I decided, with the date. Chats never re-argue these; if one seems wrong, they ask me.

## 29 Nov 2026: the start
- Restart Golem as **GOLEM2.0**: a bare-bone system I can understand, in this repo. Old Golem (Aaryan-25/golem) stays only for reference.
- **Linux kernel as the sealed box, everything above it mine** (the "option 2" way).
- **Void Linux, glibc version** (not NixOS): readable, and NVIDIA's closed driver + CUDA work on it.
- Void is only a **parts shop with a strict list**: only what's on the list is ever installed; updates only when I say yes.
- Rules of this project: keep me in the loop for everything, easy language, options at every step.

## 30 Nov 2026: shape of the system
- GOLEM2.0 **lives on a pendrive**, is tied to my GitHub, works on any PC, and can install itself onto a PC and fetch that PC's drivers.
- **The Asus is my own cloud** for big data; GitHub only for the system and settings (not big or private files). When the Asus is off, new data waits in a **small space on the pendrive**. The pendrive stays minimal.
- Built by **a recipe file**; GitHub cooks it only when the **Run button** is pressed (never by itself). Claude may press it.
- **As light as possible**: firmware only for the Dell + Intel and Realtek Wi-Fi (newest version only) + the **phone key** (USB tethering). Unused kernel drivers removed; they come back by deleting a line.
- **Wi-Fi and phone tools**: `doas wifi`, `doas phone`. Wi-Fi is **off at every start** until I turn it on. Wi-Fi passwords stored scrambled, admin-only.
- **Admin rights through `doas`** (my password, only me). The root account stays locked.
- **No Xorg, ever.** Text first; pictures (the Control Panel) as their own step.
- **Send to Claude from the start**: `doas report`; `doas task` runs Claude's test from the chat (always shown first, runs only after I type y, result sent back).
- Not erasing my laptops yet; everything is on the pendrive.

## 1 Dec 2026
- **Our own toolbox** (BusyBox built from source, only the tools on `toolbox.txt`), not Void's cut-down one.
- **`doas update`**: two system rooms (A and B); the update goes into the room not in use, keeps my password, Wi-Fi and token, and the boot menu can always go back. **Only versions that passed the virtual laptop test** are offered. **Data room** made automatically on the first start from the pendrive's free space.
- **Letterbox (GOLEMBOX)**: a small room Windows can open. The boot diary goes there; a `github-token.txt` I drop in is moved somewhere safe and deleted.
- **Control Panel**: **C + SDL + our own Mesa** (built from a list; Intel + a fallback, no LLVM). It must be fast everywhere, with animations.
  - Animation levels: **Ultra light** (none; works even on very weak devices like a Raspberry Pi) / **Light** / **Mid** / **Full** / **Auto** (measures the device and picks).
  - Look: black and white, Caladea letters (carved look later), sand page changes, gentle drift, the light on my choice. No yin-yang flip.
  - First pages: Wi-Fi, Phone key, Update, Power, Send to Claude, Animations, About; the rest show "later".
- **Three flavours**: golem-dell (installed on the Dell), golem-asus (installed on the Asus), **Golem Key** (for friends' laptops: mainly an **application** running inside their Windows, plus a bootable part that can install onto a random PC someday).
- **The Lantern**: everything connecting GOLEM2.0 to the outside, **including USB ports**.
- **The Mask**: truth logs, optimising, keeping it bare, anti-virus, seeing everything inside.
- **Size and "nothing hidden" are one job**, and testing goes with it (now all the Keeper's job; see "Three chats" below).
- Drivers can't all come from GitHub. Workarounds: driver packs from Void's parts shop, universal class drivers kept always, Void's non-free shop for NVIDIA, the phone key or a USB Wi-Fi stick, or Golem Key as an app using the PC's own drivers.
- **Guided and free chats**: guided chats follow this chat's rules (loop, easy language, options at every step); free chats work on their own, asking only before removing something I use, touching my laptops' disks or files, or publishing a version, and report in plain words in PLAN.md. (Now: Council and Builder are guided, the Keeper is free.)
- **Three chats instead of ten** (to keep it manageable and save tokens): Council (guided: plan and decide), Builder (guided: builds one thing at a time, in PLAN.md's order), Keeper (free: smaller, faster, nothing hidden, tests everything and merges what passes). Lantern, Mask, Echo, Terminal and the rest stay as plans the Builder makes one after another. This replaces the earlier ten-chat setup.
- **Keeper saves tokens**: one job per session, then it reports and stops until I say "next"; tests are bundled (one cook and test for several small changes).

## 1 Dec 2026 (evening, with the Council)
- **Golem Key goes first** in the three versions. Order: part list sent at start → Golem Key app → one recipe, three flavours → golem-dell and golem-asus → install onto a PC → Golem Key's bootable part.
- ~~Hardware reporter (a Windows helper)~~, replaced the same evening: **GOLEM2.0 sends each laptop's part list by itself** when started from the pendrive and online (needs the token), and notes it in the boot diary. It replaces sending the Asus boot diary.
- **For now it sends by itself.** Later the Mask gets a switch so I can make it ask, only the first time on each laptop.
- **Installing onto a PC is tried only on the virtual laptop for now.** I'll replace Windows on my laptops once I'm satisfied with GOLEM2.0; until then "not erasing my laptops yet" (30 Nov) stands.
- **Testing on my laptops** can be done both ways: starting from the pendrive (boot menu: real hardware) and the Golem Key app in Windows (quick, pretend hardware).
- **Drivers page** in the Control Panel (PLAN item 2): shows which parts have drivers and which are missing, and gets missing ones from Void's parts shop after I say yes (added to the strict list), so it works even without GitHub. Step 1.1 stays. Friends' laptops: the app part needs no drivers of its own; the bootable part does.
- **The Council writes its own pages straight into main** (PLAN.md, DECISIONS.md, IDEAS.md, CHATS.md, CHAT-PROMPTS.md), after showing me the change; no pull request. Everything else still goes through the Keeper.
- **The Builder keeps the Council aware**: it pushes its builder branch after every small step (even half-done) and updates its PLAN.md line there, so the Council always knows what it's doing.

## 1 Dec 2026 (night, with the Builder): part list sent at start (PLAN 1.1)
- **How often**: the first time on each laptop, and again only if its parts change (e.g. a USB Wi-Fi stick plugged in). It tries once per start, the first time GOLEM2.0 goes online.
- **Where**: one file per laptop in golem-reports, `parts/LAPTOP.txt` (e.g. `parts/Dell-Inc-Latitude-3180.txt`), updated in place (GitHub keeps the old versions).
- **Privacy**: the part list includes **everything**: serial numbers (laptop, board, case, disks, USB) and network addresses (MAC). golem-reports is private.
- **Built inside existing pieces**: a `parts` mode in the report tool, plus 2 lines in the network script; no new file on the system.
- **Bugs found in testing**: the Keeper fixes small ones itself (re-tests, notes the fix on the pull request); big ones go back to the Builder through a comment on the pull request and a line in PLAN.md.
- **C where speed matters, scripts for small tools**: C for anything that runs all the time, draws on screen or handles lots of data; short tools stay small shell scripts. The Keeper rewrites a script in C only if its numbers show it's slow.

## 1 Dec 2026 (night, with the Builder): Golem Key app (PLAN 1.2)
- **Engine: QEMU, carried along** (the same engine as the virtual laptop test); runs without installing anything in Windows.
- **It lives on the pendrive** (started from GOLEMBOX); nothing is installed in Windows. GOLEMBOX will need to grow (32 MB is too small).
- **Never asks for admin rights** on friends' laptops: uses Windows' fast mode (Hypervisor Platform) only if it's already on, otherwise runs slower.

## 2 Dec 2026
- **Choices first, then building**: before each new Builder step, the Council and I settle its choices (written into PLAN.md and DECISIONS.md). The Builder then only builds, and asks me only about surprises.
- **Golem Key app (PLAN 1.2), settled with the Council**:
  - **QEMU** (a program that pretends to be a whole computer, so GOLEM2.0 runs inside Windows) is **built by us from source**, only the engine we need, fingerprinted.
  - **GOLEMBOX grows to 32 GB** on my 64 GB pendrive: QEMU, my saves and the app's files. The rest stays the data room.
  - **Saves like in a game, in the app only for now**: I make, name, load and delete saves myself; a save holds everything, my files included. **One automatic save before each update**, each new one replacing the last.
- **Questions go to the Council**: most questions are asked in the Council chat, not the Builder. The Builder may ask me only quick yes/no surprises; anything else it writes as "❓ for the Council" in PLAN.md on its branch, and the Council asks me.
- **GOLEMBOX is exFAT** (not FAT32), so a save can be bigger than 4 GB. The kernel's exFAT driver is kept.
- **GOLEMBOX grows on the first start**: the pendrive file has a small GOLEMBOX; the first start from the boot menu grows it to 32 GB (like the data room). Cooking, testing and flashing stay small. After flashing, start once from the boot menu before using the Windows app.
- **Golem Key app behaviour**: opens straight into GOLEM2.0 full screen (saves, loading, updates from the Control Panel); closing the window shuts GOLEM2.0 down properly by itself; leaves nothing behind on the friend's laptop.
- **Golem Key and the friend's files go through the Lantern**, decided at that stage. The wish: GOLEM2.0 may see, copy and change the friend's files; Windows sees only my SWAP folder. Until then, nothing is shared.- **Golem Key app, more**: one double-click to start, no helper installed anywhere (my laptops included); memory auto (half the laptop's, at most 4 GB); internet off at start, turned on from the Control Panel's Wi-Fi page (or `doas wifi`) using Windows' connection; same password as the pendrive.
- **Kernel driver trimming waits** until both laptops' part lists are in and the three flavours exist; Golem Key keeps general drivers for friends' PCs.
- **Keep bash, coreutils, grep, sed and find** (Void's fuller everyday commands) next to our toolbox.
- **No publishing for now**: many things must work out before a proper build. The Keeper cooks, tests and merges as usual, but publishes a version (what `doas update` offers) only when I say the build is ready. (Replaces a yes given earlier the same night.)
- **No night shifts.** Chats keep their normal pace (the Keeper: one job per session, then "next").
- **No flashing until the proper build.** Until then the Builder works only with the virtual laptop and GitHub's Windows computer, and works out my laptops' parts from their model names. The real part lists (step 1.1) arrive after the first flash of the proper build.- **My laptops' models**: Dell Latitude 3180 and Asus TUF Gaming F15 FX506LH.
- **Control Panel pages settled** (full list in PLAN.md item 2), starting from old Golem's panel: four tabs, SPELL, WEAVE, MIMIC, TRUE NAME. **MEMORIES is removed as a settings tab**: Send to Claude and the Truth log move to SPELL; tracker blocking and hidden name/MAC go to the Lantern. The name MEMORIES is kept for an apps drawer, if we have one (IDEAS.md). Zones wait in IDEAS.md.
- **The Builder carries on with step 1.2** while panel decisions are made; it builds the panel (item 2) only after they're all settled, and the Keeper tests it after.
- **Black-and-white filter** moves from IDEAS into the plan: a switch on the MIMIC page, off by default.
- **Raspberry Pi flavour**: much later (after the Lantern, the Mask and Echo); stays in IDEAS.md.
- **Any Linux app may come to GOLEM2.0**; they'd be listed in MEMORIES, the apps drawer. **I need zones** (details being settled with the Council).
- **Zones = rooms + cages.** Rooms (Trusted, Private, Online) are light sandboxes for normal apps, built with the Lantern. Cages are whole pretend computers (QEMU) for dangerous software (I want to be able to run a virus in one and spyware in another), built right after the Lantern: nothing of mine inside, reset to clean with one button, internet off by default and openable per cage while the Lantern watches. Linux viruses only for now; Windows cages wait in IDEAS.md.
- **The Mask checks every file going into GOLEMBOX and SWAP for Windows viruses**, so the pendrive never carries one to my or my friends' Windows laptops. Details when we plan the Mask.
- **Lantern**: dark at every start, lit from the Control Panel; every new USB device waits for my yes (except the laptop's own keyboard and touchpad); the Asus cloud is reachable anywhere (phone too) through a private tunnel run by **Headscale on the Asus**, not Tailscale's servers (works while the Asus is on).
- **Mask**: truth log kept forever (on the pendrive until the Asus cloud exists, then moved there); integrity check at every start, and if a system file changed without an update it refuses to start and goes back to the last good version (the other room on the pendrive, the last save in the app); the Windows-virus check is a door rule (Windows programs, scripts, shortcut tricks, Office files with macros need my yes to enter GOLEMBOX or SWAP), not a big scanner; an unknown process raises a Red alert with a truth-log line and a stop button.
- **No apps for now.** Apps (and the MEMORIES drawer) come later, maybe through Wine or something similar; nothing to plan yet. (Replaces "any Linux app may come" from earlier tonight.)
- **Small things the Builder decides by itself**, with the option it would recommend, and always informs me (a "📝 decided by itself" line in PLAN.md and DECISIONS.md; the Council always reports them). Small = doesn't change something I use, touch my laptops or files, or publish a version.
- **QEMU from MSYS2 for now** (replaces "built by us from source"): ready-made, fingerprint-checked, only the engine we need, so the app comes fast. The Keeper swaps in a self-built one later.
- **Night shift tonight (2 Dec) after all**, for the Builder only (two chats cost too many tokens; it runs its own cooks and tests on its branch, the Keeper checks and merges in the morning): step 1.2 (a) to (d), then the Control Panel (jumping ahead of 1.3 to 1.6). Nothing published. Tonight only; "no night shifts" stands after that.
- **Control Panel, whole panel**: changes apply at once (password only for admin ones); F finds anything; Red alert for battery low (10%), pendrive almost full, Mask warnings, a new USB device, and anything else as needed; idle: dim after 2 minutes, lock after 5.
- **The Builder saves tokens**: bundles several small steps into one cook and test, builds look-alike things from one template (one "list plus choices" page for the Control Panel), and explains briefly while working alone.
- **Old files as recipes**: the Builder may use any file from old Golem and Shilp as a recipe and write it straight in C or shell, without asking first, noting each with "📝 based on old Golem: <file>". No Python comes in (copying Python and converting later would cost more overall).

## 2 Dec 2026 (morning)
- **Golem Key close button**: does nothing for now (switch off from inside, the Power page); becomes a proper shutdown once the Keeper swaps in the self-built QEMU.
- **Drivers page uses xbps** (Void's own parts-shop tool, a few MB), brought back only for getting missing drivers, and only after my yes.
- **One pendrive for everything** (step 1.3): it recognises which laptop it's on (Dell, Asus or a friend's PC) and uses that one's drivers by itself; one file to flash and update.
- **Asus: Intel graphics only for now; NVIDIA's closed driver comes with Echo.** The HDMI port may not work until then.
## 2 Dec 2026 (Builder): 📝 decided by itself, PLAN 1.2 step (a), the letterbox grows on the first start
- 📝 decided by itself: step 1.2 is built in 4 small steps, one pull request each: (a) grow GOLEMBOX; (b) put QEMU for Windows (from MSYS2) into GOLEMBOX; (c) the app itself; (d) a test on GitHub's Windows computer.
- 📝 decided by itself: in the pendrive file the letterbox stays a small 32 MB FAT32 room (the cook and the tests write it with simple tools); the first start remakes it as the 32 GB exFAT letterbox and carries its files (README, the token file) over.
- 📝 decided by itself: on a pendrive too small for 32 GB, the letterbox takes half the free space instead (the 64 GB pendrive gets the full 32 GB).
- 📝 decided by itself: added exfatprogs (Void's parts shop) to make the exFAT letterbox.
- 📝 decided by itself: the virtual laptop test reads the letterbox after the start by mounting it, since its old FAT-only tools can't read exFAT.
- (My earlier guess "4 GB" is replaced by the Council's answer: 32 GB exFAT, grown on the first start.)

## 2 Dec 2026, night (Builder): 📝 decided by itself, PLAN 1.2 (b) to (d), the Golem Key app
- 📝 decided by itself: saves are disk saves inside the app's own pendrive file (golem-key.qcow2), made while GOLEM2.0 runs: they hold the system, settings and your files, not running programs (QEMU can't save the running state in Windows' fast mode). Loading one restarts GOLEM2.0 into it. GOLEM2.0 asks Windows for them over a private line ("golem.key"); `doas save list|make|load|delete` and SPELL > Saves; the update makes "auto-before-update" first (replacing the last).
- 📝 decided by itself: the engine travels in the pendrive file's letterbox (just big enough for it), not in the system room; the first start carries it into the 32 GB letterbox.
- 📝 decided by itself: the first start from the boot menu copies the start room and the running system room into GOLEMBOX as the app's seed (same password); the app's first run makes golem-key.qcow2 (16 GB, grows as used) from it and deletes it; the app's own room B and data room are made on its own first start.
- 📝 decided by itself: the Windows side is PowerShell, started hidden by GOLEM-KEY.cmd; cores: half the laptop's, at most 4.
- 📝 decided by itself: internet in the app: the pretend cable is unplugged at start; `doas wifi` plugs it in through Windows' connection, `doas wifi off` unplugs it.
- 📝 decided by itself: MSYS2's downloads are checked by a chain: MSYS2's keys pinned at one exact version (and its fingerprint) → the shop's signed list → each package's fingerprint; every package used is listed in engine-received.txt.
- 📝 decided by itself: the Windows test (tests/key-test.ps1) runs after the virtual laptop test, on the app exactly as that first start left it.
- (The Builder's question about closing the window was answered by the Council, 2 Dec morning: see above.)

## 2 Dec 2026, night (Builder): 📝 decided by itself, the Control Panel (PLAN item 2)
- 📝 decided by itself: one template: every page is a shell function in recipe/panel/pages listing rows (label, value, help) and choices (Enter / type / hidden / Enter twice); panel.c draws them. 📝 based on old Golem: panel/panel.py.
- 📝 decided by itself: settings in /etc/golem/settings.conf (replaces panel.conf), kept by updates; the panel opens with your password once, so changes apply at once.
- 📝 decided by itself: lock = the text screens' session ends and the login asks the password again; dim and lock times on the Power page. 📝 based on old Golem: settings/session_apply.py.
- 📝 decided by itself: red alert covers the panel (Space x3) and shows on the text screen; limits on MIMIC > Red alert. 📝 based on old Golem: settings/alert.py.
- 📝 decided by itself: the filter and night light also tint the text screens; text size is the panel's.
- 📝 decided by itself: Keyboard light: levels for now (the red-alert pulse later). 📝 based on old Golem: keylight/keylight.py.
- 📝 decided by itself: "Later" pages with their reason: Install (1.5), Truth log (Mask), Keys (item 6), Touchpad, Printer.
- (The Builder's question about getting missing drivers was answered by the Council, 2 Dec morning: xbps, see above.)

- **Lantern, more**: the Asus cloud syncs only folders I choose, by itself whenever the Asus is reachable and the Lantern is lit; in the Golem Key app the friend's files are always open to GOLEM2.0 (Windows sees only my SWAP); online AI goes through golem-reports, like `doas report`.
- **The Lantern and the Mask must be the best at what they're supposed to do** (corrected the same morning: "efficient" means doing their job fully, not using little memory): nothing gets in or out without passing the Lantern, and nothing happens inside without the Mask seeing it.
- **Lantern extras**: a panic key (go dark at once), per-app site lists, every site-name lookup through the Lantern, and live connections showing the company and country of each.
- **Mask extras**: locked system (only updates change system files; the Drivers page unlocks briefly with my password), ransomware stop (asks instead of stopping for my own commands and the Asus sync), watch while running, and the Mask and the Lantern guard each other.
- **The proper build = the full list**: item 1, the whole Control Panel, the Lantern with rooms, cages, the Mask, Echo, and the terminal and editor. It must be near-perfect on the first flash (checked carefully against both laptop models). Reaching the ~200 MB size target is nice to have, not a must.
- **Start panel brought back from old Golem**: tabs CONTINUE, GADA, ECHO, FATE (the Control Panel is now called FATE), MEMORIES (the apps drawer, later; replaces SUMMON), SLUMBER.
- **Echo's structure** (full text in PLAN.md item 5): brains, training methods, an extension system, permissions per Echo, Echo cards; its own ECHO tab in the Start panel. **Extra skills (seeing, scheduling, group chats, voices and so on) are extensions I'll add myself**; the plan covers Echo itself and the extension system.
- **Echo core**: an extension is a folder with a plain-words card plus a working part in any language (others run inside a room); no brain is built in, I download the first; a new Echo keeps its own diary of past chats (wipeable).
- **ECHO tab: 12 pages** (Chat, Echos, Brains, Training, Feeds, Extensions, Permissions, Diaries, Activity, Usage, Asus link, Echo saves) and **a full training workshop**: a real training engine (PyTorch + CUDA) only in the Echo pack inside a room on the Asus, training controls, an experiment notebook with resume, proper datasets, real tests, automatic finishing for llama.cpp, word-splitters for Hindi/Hinglish, and an option to rent an online GPU (off by default, never with private feeds unless I say so). (I asked the Council to pick the most useful; this is its pick.)
- **Echo gets old Golem's missing pieces** (the Council's pick): avatars with emotes (idle, thinking, speaking, working, refusing; black-and-white pictures first, sand scenes later), an auto-written personality description (editable), rules, compare, a STOP key for all Echos, and CARRY merged into Echo saves.
- **Echo's training becomes the Lab**, for learning and experimenting with how brains learn (full text in PLAN.md item 5). **All three layers (core, comparing, advanced) are part of the proper build.**
- **Nothing rented** (no online GPU, not even for testing). The Lab: built while the Keeper tests other items; open training tools as its engine (only in the Asus room) with our Lab on top; memory-saving tricks for the 4 GB card built in. Its real NVIDIA test is my first flash.
- **GADA (terminal and editor)** settled (full text in PLAN.md item 6): comes with the system, in C, bare and fast; one screen with 4 areas (sidebar FILES/SEARCH/GIT/RUN/EXTEND, code, drawer, bottom line) and the same moves everywhere; VS Code-type features; language helpers, the debugger and Git are downloaded only on first use, after my yes (I may not use GitHub a lot from it). Old GADA's extras are my own extensions later.
- **Zones (rooms and cages) move to the Mask** (walls inside); the Lantern only handles their doors.
- **Lantern**: it is the firewall (nftables, my own rules allowed), can use a VPN I choose (WireGuard/OpenVPN, on/off), and keeps its records as plain readable files an Echo I allow can review. Opening encrypted traffic to see inside (always on, everything) is an extension I add myself, not core.
- **In the proper build**: everything encrypted with my password at every start (except GOLEMBOX's Windows-readable parts and the boot menu); sound; game-like saves on the pendrive system too; the keyboard light's red-alert pulse, printing, the touchpad page. **Bluetooth after the proper build**, through the Lantern. **Raspberry Pi stays much later.**
- **Look packs**: the look's later items (start and lock screens, waking up, transitions, carved letters, opening animation, sounds) are outside files imported in MIMIC, with rules that keep them light (grayscale PNG, image strips following the animation level, short WAV, loaded only when shown). The import system is in the proper build; the looks are made separately. **Windows cages stay in IDEAS.**
- **One password per start** (Builder's ❓, 2 Dec evening): after typing the password to unlock, GOLEM2.0 logs in by itself; locking after idle still asks it.
- **Lantern and Mask toward 9.5/10** (10/10 doesn't exist): blocking secret lookups; chained truth log; verified start with the security chip (switched on in the laptop's settings, **no BIOS updates**); kernel hardening; rooms for GOLEM2.0's own parts; the Asus and the pendrive check each other. Keeper habits: quick security fixes (I'm told at once; updates still wait for my yes) and attacking GOLEM2.0 in a cage.
- **Keeper after the Builder finishes**: merge everything, then a full efficiency and clean-code pass (plain names, no dead or repeated code, same style everywhere), without changing anything I use.

## 2 Dec 2026 (Builder): 📝 decided by itself, PLAN 1.3 one pendrive for every laptop
- 📝 decided by itself: laptop cards (recipe/laptops/*.txt) for the Dell Latitude 3180, the Asus TUF F15 FX506LH and any other computer: how each is recognised and every driver and firmware it needs; the cook keeps them all and stops if one is missing; the diary and About say which laptop it is.
- 📝 decided by itself: kept what was being removed but the laptops may need: MediaTek Wi-Fi (the Asus family's MT7921), Qualcomm Wi-Fi (a Dell option), Realtek and Intel wired internet, the Asus's graphics firmware (Comet Lake).
- 📝 decided by itself: 1.4 is done by the two laptop cards (Asus: Intel graphics only; NVIDIA with Echo); 1.6 is already true (the pendrive starts on any PC; the virtual laptop is "another computer").
- 📝 decided by itself: Install onto this PC (1.5): only a disk of this PC (never the pendrive or USB), only after typing ERASE; same rooms as the pendrive plus a copy of my files; GOLEMBOX stays on the pendrive.
- 📝 decided by itself: the boot menu uses the disk it started from and each room's own ID; every tool uses only that disk's rooms (/run/golem/rooms), so a pendrive and an installed PC never mix up.
- 📝 decided by itself: the Start panel (item 2): same template as the Control Panel; opens after login on the first text screen (`start` reopens it); FATE opens the Control Panel with the password; SLUMBER (sleep, restart, switch off) needs no password, like the power button. 📝 based on old Golem: realm/realm.py.

## 2 Dec 2026, afternoon (Builder): 📝 decided by itself, encryption (proper build)
- 📝 decided by itself: LUKS2 (argon2id) with the login password; the first start locks the system room with "arise" (the starting password) before anything reads it; room B gets the same lock (updates copy it); the data room is locked with a random room key kept inside the locked system room, so one password at start opens everything.
- 📝 decided by itself: `doas golem-passwd` / SPELL > Password changes the password everywhere (login and lock).
- 📝 decided by itself: each room's kernel and starter pack live in the start room (outside the lock), which grows from 64 to 256 MB; the system file is 992 MB so the lock fits in the 1 GB room.
- 📝 decided by itself: `update from ADDRESS` (the virtual laptop test installs its own cook, so updates are tested before publishing; the published v32 can't open a locked room).
- (❓ answered by the Council, 2 Dec evening: one password per start, see above.)

## 2 Dec 2026, evening (Builder): 📝 decided by itself, FATE's bits (proper build)
- 📝 decided by itself: one password per start = the first screen logs in by itself once per start after the unlock (Council's answer).
- 📝 decided by itself: sound with the kernel's drivers, ALSA's tools and SOF firmware; WEAVE > Sound (volume, mute, mic off at every start, test sound).
- 📝 decided by itself: pendrive saves = system room copy + my files, in the locked data room; loading goes through the other room and restores files on the next start; the automatic save before updates stays in the app only.
- 📝 decided by itself: printing without a print system (USB direct, network port 9100); touchpad on/off; keyboard light pulse on red alert.
- 📝 decided by itself: look-pack import checks and imports packs into the locked data room; the Start panel shows the start screen.

## 2 Dec 2026, night (Builder): 📝 decided by itself, the Lantern part 1
- 📝 decided by itself: dark = network cards off and the firewall (nftables) closed; lit = the firewall open except lookups around the Lantern and secret lookups; Wi-Fi and the phone refuse while dark.
- 📝 decided by itself: the panic key is Ctrl+Alt+Esc; it cuts every USB device except the pendrive GOLEM2.0 runs from.
- 📝 decided by itself: USB devices already plugged in at the start stay; every later one waits (red alert; this time / every time / keep out on WEAVE > Lantern).
- 📝 decided by itself: the lookup helper is dnsmasq; the blocklist is StevenBlack's hosts list (MIT, pinned to one version, fingerprint-checked), on by default; records are plain files in /home/.lantern.
- 📝 decided by itself: live connections and connection records (when, program, site, company, country, how long, how much); company and country from public-domain lists (sapics/ip-location-db), pinned, fingerprint-checked, 3 MB packed, looked up on the laptop only.
- 📝 decided by itself: the toolbox's source (busybox.net is often down) is kept between cooks in GitHub's cache; still fingerprint-checked.
- 📝 decided by itself: the VPN takes WireGuard (.conf) and OpenVPN (.ovpn) files; while one is on, everything goes through it and nothing can go around it (only its server is reachable directly); lookups go through it too.
- 📝 decided by itself (fixes found by the Lantern's tests): the toolbox's `pgrep -x` never matched programs started by their full path (tests now use `pgrep '^name$'`, and some earlier "closed" checks were passing by accident); the laptop's inside line (lo) is switched on at the start; golem-input notices new keyboards within a second; pendrive saves use `tar -X`.
- 📝 decided by itself: online AI = `doas ask` through golem-reports (only the typed words go; answers kept in /home/.lantern/ask); the friend's files in the Golem Key app = `doas friend` over the app's private line; Windows sees only GOLEMBOX\SWAP; per-app site lists are built with the Mask's rooms.

## 3 Dec 2026
- **Reaching the Asus: direct only, no relays** (Builder's ❓). I don't have a router, so no port forwarding: the phone and laptops reach the Asus when they're on the same network (same hotspot or Wi-Fi), and across networks only if a direct path happens to work.
- **Long distances use Tailscale's relays, automatically** (replaces "no relays" from the same morning): direct first, a relay only when direct fails; encrypted end to end; my phone book stays on the Asus (Headscale); the Lantern shows each relay use and has a switch to turn relays off.
- **Python only inside the Lab's room on the Asus** (Builder's ❓): the Lab's engine is PyTorch and Hugging Face's training tools, in the Lab's separate download; the base system stays Python-free; nothing outside that room can use it. All three Lab layers stay.
- **Reuse existing open code when it costs fewer tokens** (CHATS.md rule 14): the Builder uses well-known open-source code or tools instead of writing its own whenever that's cheaper, pinned and fingerprinted or copied with source and licence noted, each marked "📝 taken from <project>".
- **Screens are checked by the Council's eyes** (Builder's ❓ on GADA): the virtual-laptop test saves a picture of each screen (GADA, FATE, the Start panel, ECHO) as a download on the test run ("screens"); the Council looks at them and says whether everything is really drawn, instead of leaving it to the first flash.
- **GOLEM's letters: Grenze Gotisch Black everywhere** (replaces Caladea): the look of a living grimoire, ancient, dark and elegant; letters stay darker until the cursor light reaches them.
- **Letters, details**: code in GADA stays in Cutive Mono (equal width); the letters get a breathing aura and a slow writhe, following the animation levels; Hindi/Sanskrit gets a matching dark Devanagari font (to choose).
- **Sand drifts stay** with Grenze Gotisch: letters crumble to sand on a page change and the new page forms from sand; the gentle drift stays.
- **Our own "Golem Grimoire" Devanagari, now, in the proper build**: no free gothic Devanagari exists, so a free one (OFL) is reshaped by a script in the kitchen to match Grenze Gotisch Black (blackletter angle, broken straight cuts, sharp points), renamed; previews reviewed by me and the Council before it's used.
- **Hindi/Sanskrit: Jaini, thickened** (finalised; replaces making our own Devanagari from scratch): Ek Type's Jaini (OFL), from a 1503 Jain manuscript, made heavier in the font by a script in the kitchen to match Grenze Gotisch Black, renamed as the licence requires.

## 3 Dec 2026 (Builder): 📝 decided by itself, the Lantern part 5 and the Mask part 1
- 📝 decided by itself: the Asus tunnel uses no relays (no company servers); sync both ways, newer wins, nothing deleted; `asus serve` makes a laptop the Asus (Headscale fingerprint-checked).
- 📝 decided by itself: the Mask's start check fingerprints every file in /usr; the list's fingerprint lives in the start room; a changed system goes back to the other room once, else a Red alert; /usr is read-only while running; usual kernel hardening switches; TPM records (8, 9) learned on the first start and after updates.
- 📝 decided by itself: Echo's feeding is a small C program (echo-feed) following old Golem's feed.py; an Echo's hands ask once / always / never and refuse when no one is there to ask; training an Echo makes a Lab run (lora) from its chats.
- 📝 decided by itself: GADA's F5 reads a plain list (/etc/golem/gada-run.txt) instead of a Nix list; spell check is hunspell (English first) with my own dictionary in ~/.local/share/gada.
- 📝 decided by itself: rooms are kernel groups plus their own folder (Private: no network at all; Online: only its sites if it has a list); cages run our own small QEMU built while cooking, with a tiny Linux from our kernel and toolbox; files go in on a read-only disk, nothing comes out.
- 📝 decided by itself (Builder, letters): Golem Jaini Heavy = Jaini + FontForge's ChangeWeight(70) in the kitchen, renamed as the OFL asks; Grenze Gotisch Black from Omnibus-Type's own static file (pinned commit); HarfBuzz joins Devanagari; GADA's code letters stay steady (silver and light only, no writhe or aura); screen pictures go to the `screens` branch (only the newest run kept).
- **GOLEM2.0 must never hang, and be quick as a snap**: memory guard and compressed memory, me first and heavy jobs last, running from memory, the Mask catching anything stuck, a rescue key, hard limits for rooms and cages; sleep and wake in about 1 s, FATE/Start panel/GADA kept warm; snap targets with numbers (full list in PLAN.md); the Auditor tries to hang it on purpose.
- **The map is the law, permanently**: the Mask runs nothing that isn't on GOLEM2.0's built-in map (MAP.md with fingerprints). New things get one question (Trusted / Online / Private / Cage / Block) that maps them and gives them their room, with a suggested room by where they came from. **The Mask is aggressive**: unmapped or suspicious things are stopped first, then I'm asked or told (replaces "alert with a stop button" for unknown processes). **The kitchen's gate**: no version is made unless the goal board passes (mapped, fingerprinted, clean code, layout, speed, stress and attack tests).
- 📝 decided by itself (Builder, the map is the law): `mask-law` (fanotify's hold-every-program-start) checks the built-in map (system.sha256 + /etc's programs) and my map by fingerprint; rooms enforced at start (Private/Online only inside their room, Cage never on the laptop); unknown origin suggests Cage; known gap: `sh file` isn't a program start.
- **Echo freedom**: no hidden numbers (every number and choice in Echo, the Lab and GADA is my setting; the brain's recipe is one editable file); a remembered list Echo tells me about and I edit; branching Echos with a family tree and "Make an Echo from this" in the Lab; avatars as black-and-white pictures with emotes, not emoji; an extension guide and 2 examples.
- **The terminal stays the Builder's own engine**, with improvements only (full-screen programs, scroll-back, search, copy/paste, Hindi, all settings changeable, can open full screen from the Start panel or a key).
- **One extension system for all of GOLEM2.0** (Echo, GADA, FATE, Start panel, Lantern, Mask), one guide. **GADA hosts extension panels** (no window system; built to grow into shared panels later). **Guards are moddable in three levels**: look and feel with one yes; adding to a guard with a yes and my password; changing a guard's core with my password, a Red alert and a truth-log line every time.
- **GADA as a very nice terminal** (the Council's design, full list in PLAN.md item 6): the GOLEM look with dimming old output and the cursor light; a prompt with folder, Git branch, result and Lantern mark; command blocks; search; tabs and splits; history search and suggestions; completion; copy/paste; full-screen programs; Hindi; Echo explains failures (after my y); notes when long commands end; warnings before disk-erasing commands; under 0.1 s to open; every setting mine; full screen from the Start panel or Ctrl+Alt+T, or as GADA's drawer.
- **GADA's terminal: core now, extras later as extensions** (saves time): built now are the CRT look, dimming and cursor light, a simple prompt, scroll-back and search, copy/paste, full-screen programs, Hindi, tabs and splits, warnings before disk-erasing commands, speed, every setting mine, the three ways to open, and the extension hooks; command blocks, history suggestions, completion list, opening paths, restoring folders, Git/Lantern in the prompt, Echo explaining failures and long-command notes come later as extensions.
- **GADA's terminal: all the extras built now after all** (replaces "later as extensions"): exact blocks and ✓/✗ from invisible marks the shell puts around each command; error lines highlighted from an editable list; the prompt built from pieces I switch on/off and order in the terminal's settings or one prompt file; a built-in plain-words explainer for common errors (editable list) when there's no Echo, and the Echo when one is set up.
- **Everything a setting, as far as it's good to be** (with safe ranges, guard cores behind the three levels, one key back to the starting value), and **an Info tab on everything** (what it is, how to use it, keys, what it touches, its settings, version and changes; key I). **The terminal also gets the Council's picks**: spells (saved commands), jump to a folder, the graveyard (restorable deletes, a setting on by default), explain before running, time and memory per block, watch, clipboard history, recording.
- **Modding like a game, guards locked** (replaces the three levels): a Mods page in FATE with on/off, load order, clash warnings and safe mode; everything moddable except the Lantern, the Mask, encryption, the start check, the map law and the update checks, which change only through real updates (mods may only read them).
- **Never stuck without Claude or GitHub**: updates accepted only if signed with my own key; a home kitchen on the Asus (cook and test offline); the vault on the Asus with every part GOLEM2.0 is made from.
- **The engine underneath** (kernel, drivers, boot, toolbox, system files) changes only through real signed updates, not mods.
- **A very rigorous Info tab on everything**, in two layers: Simple (ease of use) and Deep (extreme detail: how it works step by step, every setting with starting value, range and effect, every file it reads or writes, what it touches, its room, truth-log lines, limits, troubleshooting, where its code and tests are, the test that proves each feature, version history); searchable.
- 📝 decided by itself (Builder, 3 Dec evening bundle): extensions in /home/.golem/extensions, run by golem-ext-run in their room (no password: only what I switched on); Echo's panel talks through echo-talk (chat only); safe mode is the start menu's entry; settings mods may not touch start with lantern_, mask_, asus_, update_, parts_send; Hindi typing is InScript; Ctrl+I opens Info in GADA; links in the terminal are copied (GOLEM2.0 has no browser); the Info is made in the kitchen from the pages, settings, MAP.md, tests and history, plus hand-written parts.
- **The home kitchen and the vault come after the first flash**, on the Asus's own disk once it runs GOLEM2.0 (about 85 GB). Kept tidy: scraps thrown away after each cook, the vault sorted and refreshed only on version changes, both mapped, with an Info tab, a size limit and a "clean the kitchen" button.
- **The home kitchen and the vault are skipped for now** (replaces "after the first flash"): GOLEM2.0 works fully without them. My signing key stays. A cheap backup of the recipe and the parts waits in IDEAS.md.
- **Flash sooner, polish through updates** (replaces "everything before the first flash"): the first flash needs the safety and basics (merged and tested, the map, never hang, a basic goal board as the gate, my files and password safe); snap tuning, clean code, settings and the deep Info layer everywhere, the full goal board, the full self-audit and the Auditor come after, as updates through `doas update`.

## 4 Dec 2026
- **The Builder is finished** (everything passing, 4 Dec 3:44 am). GADA's labels are really drawn (the Council checked the screen pictures); that ❓ is closed.
- **Close the map's script gap before the first flash**: bash, the toolbox's sh and awk ask the Mask before running a script file.
- **Hindi typing is phonetic** (`namaste` → नमस्ते), InScript as a setting.
- **Red alert stays dark red**, the one colour in GOLEM2.0 (a setting can make it black and white).
- 📝 decided by itself (Finisher): the script check is newer Linux's own (execveat with AT_EXECVE_CHECK), and for a file without x the runner asks mask-law over /run/golem/mask-law.sock; "." / source and piped scripts aren't checked (settings are read that way); bash is built from GNU's source (5.3, like Void's) only to add the check.
- 📝 decided by itself (Finisher): never hang = golem-guard (zram half the memory; heavy jobs share 10 and at most 60% memory each; rooms at most 80%; 4,096 programs each; warn at 10% memory left, stop the biggest greedy thing at 4%, heavy jobs first; my keys and screens at a higher priority; the rescue key Ctrl+Alt+Backspace); every number a setting (SPEED area).
- 📝 decided by itself (Finisher): phonetic Hindi shows the word in the message line and puts it in at the space; the Red alert's colour has its own setting (red_alert), apart from the black-and-white filter.
- 📝 decided by itself (Finisher): the map's repo lines use git's own fingerprint; the test computer's own tools are pinned by exact version.
- **The boot menu is hidden** (Finisher's ❓): GOLEM2.0 starts at once; hold Esc to see the menu; it shows by itself if the last start failed.
- **`.`/`source` ask the Mask too** (Finisher's ❓): every file a shell reads in this way must be on the map.
- **The Mask's keys**: Enter accepts the suggested room; files I write or change myself are accepted automatically into the Private room (truth-log line each time); downloads, USB and anything from outside always ask. No timed "accept everything".
- 📝 decided by itself (Finisher, building the Council's answers): the hidden menu waits 1 invisible second (so Esc can be held) and uses a note in the start room (golem/grubenv: "trying") to show itself after a start that didn't finish; admin-only settings files (root's, not writable by others, in /etc or the data room's admin folders) count as on the map for "."/source; "made by me" = written in GADA or its terminal or by my settings, while copies (cp, mv, tar, cat, unzip…) count as from outside.
- **Files I make go to the Trusted room** (Finisher's ❓; replaces Private): my own scripts run anywhere and can use my files; downloads, USB and copies still always ask.
- **Running code from the internet safely**: GADA's Shift+F5 and the terminal's `try file` ask where to run it (Private, Online, Cage); a file with a lot of pasted text is marked "from outside" and suggested for a room or cage.
- **The Info tabs must be 10/10 before the first flash** (moved from after the flash): hand-written two-layer Info for every page and part, per-key detail, full troubleshooting, nothing stale, and a goal-board check that fails the cook when Info falls behind a change.
- **Also before the first flash: every setting and the goal board** (moved from after): no hidden numbers (the check fails the cook), every decision with its own test, the 47 warnings fixed or explained. Echo, the Lab, GADA's feel, real-laptop speed and the Golem Key app are judged after the flash, on real hardware.
- **Documentation so I'm never stuck, before the first flash**: a Rescue guide in GOLEMBOX (readable when GOLEM2.0 won't start), a Handbook, clear backup advice for my password and signing key, one search over all documentation, Echo allowed to read it all as an offline helper, and a **Developer guide** (I'm GOLEM2.0's developer now): how it's put together, how to change it safely, walkthroughs of common jobs, code style and tests, what to do when a cook fails, and every code file explaining itself at the top.
- **Documentation also gets**: a Security guide (what's protected and what isn't; extensions and mods: what they can and can't do, how to check one before switching it on, what to do if one misbehaves); easy navigation (contents, links, where am I, back, an index, a glossary of GOLEM's words, easy to deep); easy understanding (plain words, examples, simple drawings, "say it simpler" with Echo, a "this confused me" mark, a readability check on the goal board).
- **More documentation**: before the first flash, an Error book, a Backup and restore guide, a Privacy guide, Laptop notes, a Keys book, a learning corner (Linux, the start, shell, C, networking, Git, taught with GOLEM2.0's own code) and a practice room (a cage running a copy of GOLEM2.0). After the flash, as updates: the Truth-log book, a first-day walkthrough, the Settings book, the Golem Key guide, the Echo and Lab guide, an FAQ, the extension and mod reference, "What's new" per update, a porting guide, copies of the docs everywhere, and every update updating its docs.
- **The Auditor's must-fix list goes in before the first flash** (16:15): built-in keyboard and touchpad never cut; the idle lock never stops programs; a second key and lock backup for the data room; a safe interrupted first start; echo and gada packs in the release; Install hidden; README fixed; the Mask's time limit; the guard holes closed; Fn keys, WPA3, no Wi-Fi passwords in history; BitLocker and Esc notes. The rest comes after, as updates.
- **"Trust what I make" narrowed** (replaces part of today's earlier line): only files I save in GADA's editor and my settings are trusted automatically; whatever a program writes from the terminal asks the Mask.
- **The Auditor keeps its report** as AUDIT.md on its own `audit` branch.
- **The Finisher's open questions: the Finisher takes its own suggestions**, writes each as 📝 decided by itself, and tells me.
- **The first flash is the last update** (18:59): only tests after this. All documentation before the flash (including a flashing guide); Bluetooth in (off at start, pairing asks me); no online backer: no update checks, no Tailscale relays, nothing phones home; `doas update` only for a signed file I bring myself; everything planned for "after" is done now or written in the Developer guide as known limits.
- **`doas report` and `doas task`** (5 Dec, 00:18): left to the Finisher; whatever it chose stays.
