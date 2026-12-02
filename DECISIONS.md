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
- **Lantern, more**: the Asus cloud syncs only folders I choose, by itself whenever the Asus is reachable and the Lantern is lit; in the Golem Key app the friend's files are always open to GOLEM2.0 (Windows sees only my SWAP); online AI goes through golem-reports, like `doas report`.
- **The Lantern and the Mask must be the best at what they're supposed to do** (corrected the same morning: "efficient" means doing their job fully, not using little memory): nothing gets in or out without passing the Lantern, and nothing happens inside without the Mask seeing it.
- **Lantern extras**: a panic key (go dark at once), per-app site lists, every site-name lookup through the Lantern, and live connections showing the company and country of each.
- **Mask extras**: locked system (only updates change system files; the Drivers page unlocks briefly with my password), ransomware stop (asks instead of stopping for my own commands and the Asus sync), watch while running, and the Mask and the Lantern guard each other.
- **The proper build = the full list**: item 1, the whole Control Panel, the Lantern with rooms, cages, the Mask, Echo, and the terminal and editor. It must be near-perfect on the first flash (checked carefully against both laptop models). Reaching the ~200 MB size target is nice to have, not a must.
- **Start panel brought back from old Golem**: tabs CONTINUE, GADA, ECHO, FATE (the Control Panel is now called FATE), MEMORIES (the apps drawer, later; replaces SUMMON), SLUMBER.
- **Echo's structure** (full text in PLAN.md item 5): brains, training methods, an extension system, permissions per Echo, Echo cards; its own ECHO tab in the Start panel. **Extra skills (seeing, scheduling, group chats, voices and so on) are extensions I'll add myself**; the plan covers Echo itself and the extension system.
- **Echo core**: an extension is a folder with a plain-words card plus a working part in any language (others run inside a room); no brain is built in, I download the first; a new Echo keeps its own diary of past chats (wipeable).
- **ECHO tab: 12 pages** (Chat, Echos, Brains, Training, Feeds, Extensions, Permissions, Diaries, Activity, Usage, Asus link, Echo saves) and **a full training workshop**: a real training engine (PyTorch + CUDA) only in the Echo pack inside a room on the Asus, training controls, an experiment notebook with resume, proper datasets, real tests, automatic finishing for llama.cpp, word-splitters for Hindi/Hinglish, and an option to rent an online GPU (off by default, never with private feeds unless I say so). (I asked the Council to pick the most useful; this is its pick.)
