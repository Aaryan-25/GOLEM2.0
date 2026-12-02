# Plan

What's done, what's next, and which chat owns each item. Only the owner chat works on an item.
Status: ✅ done · 🔨 being worked on · ⏳ next · 💤 later

## Done (v32, tested on the virtual laptop)
- ✅ Starts from the pendrive (boot menu with room A / room B), login, `doas`
- ✅ Our own toolbox, our own Mesa and SDL, from lists
- ✅ Wi-Fi and phone tools, `report`, `task`
- ✅ `doas update` into the other room, keeps password / Wi-Fi / token
- ✅ Data room (made on the first start), letterbox (GOLEMBOX) with boot diary and token pickup
- ✅ Control Panel: tabs, first pages, sand page changes, drift, the light, 5 animation levels

## Builder: the order (one at a time; the Council and I can change it)
**Night shift, 2 Dec 2026 (tonight only):** the Builder does step 1.2 (a) to (d), then starts the Control Panel (item 2), jumping ahead of 1.3 to 1.6; only the Builder runs (to save tokens): it cooks and runs the virtual-laptop test on its own branch itself (a test on a side branch never publishes), stacking the steps on its branch. The Keeper checks and merges everything in the morning. Nothing is published.
1. ⏳ **Three versions**: golem-dell, golem-asus and Golem Key, in small steps, **Golem Key first** (it lets me try updates without flashing, sends reports at once, and gets the exact part lists of both laptops):
   1. ✅ **Part list sent at start** (done 1 Dec: PR #3 passed every Keeper test and is in main): when GOLEM2.0 starts from the pendrive (boot menu) and goes online (`doas wifi` or the phone key), it sends that laptop's exact part list to golem-reports by itself, and writes "part list sent" in the boot diary. Needs the token. Replaces "send the Asus boot diary".
   2. 🔨 **Golem Key app** (🔨 now: (a) to (d) ✅ built and passing on the builder branch (test run 46771522874: virtual laptop + GitHub's Windows computer); waiting for the Keeper to check and merge)+(d): the app makes its own pendrive ✅, fixing the seed copy and re-testing on GitHub's Windows computer): runs GOLEM2.0 inside Windows (a virtual machine), fetches tested versions, sends reports. Uses pretend hardware, so real drivers are still tested by starting from the pendrive.
      Choices settled with the Council (2 Dec): engine **QEMU from MSYS2 for now** (ready-made, fingerprint-checked, only the engine we need; the Keeper swaps in a self-built one later); **GOLEMBOX grows to 32 GB** (the app's home: QEMU, saves, the app's files; the rest of the 64 GB pendrive stays the data room); **saves like in a game** (in the app only for now): I save with a name, load and delete myself; a save holds everything, my files included; plus **one automatic save before each update** (each new one replaces the last).
      Builder's two questions, answered 2 Dec: GOLEMBOX uses **exFAT** (no 4 GB file limit; Windows opens it; the kernel's exFAT driver is kept); the pendrive file keeps a **small GOLEMBOX, and the first start from the boot menu grows it to 32 GB** (like the data room), so cooking, testing and flashing stay small. After flashing, start once from the boot menu before using the app.
      More answers (2 Dec, night): the app opens **straight into GOLEM2.0, full screen** (saves, loading and updates from the Control Panel); **closing the window shuts GOLEM2.0 down properly by itself** (no question, a few seconds); it **leaves nothing behind** on the friend's laptop. Seeing the friend's files and a SWAP folder: **not now; decided with the Lantern** (see item 3). Windows can't start a program from a pendrive by itself, so it's one double-click (no helper installed anywhere, my laptops included). Memory: **auto** (half the laptop's memory, at most 4 GB). Internet: **off at start**, turned on from the Control Panel's Wi-Fi page (or `doas wifi`), using Windows' connection. Password: **the same as the pendrive's** (copied on the first start).
      Builder's ❓ answered (2 Dec morning): **closing the window**: for now the close button does nothing and GOLEM2.0 is switched off from inside (Power page); when the Keeper swaps in the self-built QEMU, a small change makes the close button a proper shutdown.
      My plan for 1.2 (4 small steps, one pull request each): (a) grow GOLEMBOX; (b) put QEMU for Windows (from MSYS2, fingerprint-checked) into GOLEMBOX; (c) the app: double-click GOLEM-KEY.cmd: gets the newest tested version (fingerprint checked), its own data, saves, starts GOLEM2.0 in a window; (d) a test on GitHub's Windows computer.
      📝 decided by itself (2 Dec): the plan above, 4 small steps, one pull request each.
      📝 decided by itself (2 Dec): in the pendrive file the letterbox stays a small 32 MB **FAT32** room (the cook and the tests can write it without special tools); the first start remakes it as the 32 GB **exFAT** letterbox, carrying its files (README, your token file) over.
      📝 decided by itself (2 Dec): on a pendrive too small for 32 GB, the letterbox takes **half the free space** (the rest is the data room). Your 64 GB pendrive gets the full 32 GB.
      📝 decided by itself (2 Dec): added **exfatprogs** (from Void's parts shop, fingerprinted like every part) to make the exFAT letterbox; the kernel's exFAT driver was already there.
      📝 decided by itself (2 Dec): the virtual laptop test reads the letterbox after the start by mounting it (its old FAT-only tools can't read exFAT).
      📝 decided by itself (2 Dec): **saves are disk saves** inside the app's own pendrive file (golem-key.qcow2), made while GOLEM2.0 runs: each holds the system, settings and your files, but not programs that were running (QEMU can't save the running state in Windows' fast mode; found on GitHub's Windows computer). **Loading a save restarts GOLEM2.0 into it.** GOLEM2.0 asks Windows for them over a private line ("golem.key"); `doas save list|make|load|delete` and the SPELL > Saves page.
      📝 decided by itself (2 Dec): **the engine travels in the letterbox** of the pendrive file (just big enough for it), not in the system room, so the system room and `doas update` stay small; the first start carries it into the big letterbox. Engine updates come with a new pendrive file for now.
      📝 decided by itself (2 Dec): **the app's own pendrive** is made from a seed: the first start from the boot menu copies the start room and the running system room into GOLEMBOX (about 1 GB, so the first start takes a minute or two longer); the app's first run turns it into golem-key.qcow2 (16 GB, grows as used) and deletes the seed. Its own room B and data room are made on its own first start, like a new pendrive.
      📝 decided by itself (2 Dec): the Windows side is **PowerShell** (already on every Windows; nothing installed), started hidden by GOLEM-KEY.cmd. Cores: half the laptop's, at most 4.
      📝 decided by itself (2 Dec): **internet in the app**: the pretend network cable is unplugged at start; `doas wifi` (and the Wi-Fi page) plugs it in through Windows' connection; `doas wifi off` unplugs it.
      📝 decided by itself (2 Dec): the Windows test runs after the virtual laptop test, on the app exactly as that first start left it.
      (The Builder's question about closing the window was answered by the Council, 2 Dec morning: see above.)
   3. 💤 **One recipe, three flavours**: build.sh cooks "dell", "asus" or "key", each with its own short lists, made from the real part lists.
      Choices settled with the Council (2 Dec morning): **one pendrive for everything**: it recognises which laptop it's on (Dell, Asus or a friend's) and uses the right drivers by itself; one file to flash and update. **Asus: Intel graphics only for now; NVIDIA's driver comes with Echo** (the HDMI port may not work until then).
   4. 💤 **golem-dell and golem-asus** (Asus: Intel + NVIDIA from Void's non-free shop, its keyboard and Wi-Fi).
   5. 💤 **Install onto a PC** (SPELL → Install, SPELL being the Control Panel's first tab, as in old Golem): tried **only on the virtual laptop** for now.
   6. 💤 **Golem Key's bootable part**: the same pendrive also starts on any PC from the boot menu (mostly what the pendrive already does), next to the app.
   My laptops' models (for working out their parts before any flash): **Dell Latitude 3180** and **Asus TUF Gaming F15 FX506LH**.
   Driver workarounds (driver packs from Void's shop, class drivers kept always, non-free shop for NVIDIA, phone key, USB Wi-Fi stick) go into steps 3 to 6 where they fit.
2. 🔨 **Finish the Control Panel** (🔨 now: every page built from one template ✅, passing on the builder branch (test run 46771522874: all pages clean, F finds, red alert, 5 animation levels); waiting for the Keeper; then the ❓ below and the "Later" pages): all page choices settled with the Council (2 Dec); build tab by tab, then the Keeper tests every page. Four tabs (MEMORIES removed as a settings tab; its jobs moved):
   - **SPELL (the system)**: Update ✅, Power ✅, Install onto this PC (step 1.5), Running (what runs, memory, close), Startup (what starts; stop with password, core parts warn), Storage (space, clean up), **Saves** (game-like: make, name, load, delete), **Send to Claude** ✅ (moved from MEMORIES), **Truth log** (from the Mask; moved from MEMORIES).
   - **WEAVE (connections and devices)**: Wi-Fi ✅, Phone key ✅, Keys, **Drivers** (every part ✅ has its driver or ❌ missing; gets missing ones straight from Void's parts shop after I say yes and adds them to the list, so it works even without GitHub), **Devices** (projector, webcam, printer…), (Drivers page gets missing drivers with **Void's own parts-shop tool, xbps**, brought back only for this, used only after my yes; answered 2 Dec morning) clock, brightness, battery (80% charge limit), keyboard repeat and touchpad. Later: Bluetooth, Sound (both off for now). From the Lantern later: app permissions, tracker and ad blocking, hidden PC name and MAC.
   - **MIMIC (the look)**: Face (white-on-black or black-on-white), **Black-and-white filter** (turns any colour on screen into black and white; off by default), Animations ✅ (5 levels), text size, night light, Red alert (battery and drive warnings), keyboard light (Asus only). Dropped: colours (black and white only), windows-as-sand (no windows without Xorg). Later: start screen, lock screen, waking up, transitions, carved letters, opening animation, sounds.
   - **TRUE NAME (about and principles)**: About ✅, All keys, Golem's principles (my 4 rules).
   📝 decided by itself (2 Dec): **one template**: every page is a short shell function in one file (recipe/panel/pages) that lists rows (label, value, help) and choices; panel.c only draws and runs them. Kinds of choice: Enter, type text, type hidden text, Enter twice (risky ones: power, closing programs, startup, loading or deleting a save). 📝 based on old Golem: panel/panel.py.
   📝 decided by itself (2 Dec): settings live in /etc/golem/settings.conf (replaces panel.conf) and are kept by updates; the panel still opens with your password once (`doas panel`), so changes apply at once.
   📝 decided by itself (2 Dec): **lock** = the session on the text screens ends, so the login asks your password again (anything open is closed); idle times on the Power page. 📝 based on old Golem: settings/session_apply.py.
   📝 decided by itself (2 Dec): **Red alert**: covers the panel until Space x3 and shows on the text screen; limits on MIMIC > Red alert (battery 10%, pendrive 90%, new USB on). 📝 based on old Golem: settings/alert.py.
   📝 decided by itself (2 Dec): the black-and-white filter and night light also change the text screens' 16 colours; text size is the panel's letters (the text screens have one fixed font).
   📝 decided by itself (2 Dec): pages that wait, shown as "Later" with the reason: Install (step 1.5), Truth log (the Mask), Keys (nothing but the panel uses keys yet; item 6), Touchpad (nothing uses the pointer yet), Printer (no printer helper yet).
   (The Builder's question about getting missing drivers was answered by the Council, 2 Dec morning: xbps, see WEAVE above.)
   - **Whole panel** (settled 2 Dec): changes **apply at once** (password asked only for admin ones); **F = find anything** (type a word, jump to the page); **Red alert** for battery low (10%), pendrive almost full, Mask warnings, a new USB device waiting for my yes, and anything else as needed; **idle: screen dims after 2 minutes, locks after 5** (login asks the password again; changeable on the Power page; a real lock screen later).
3. 💤 **Lantern**: the only door to the outside, including USB ports. Settled (2 Dec): **dark at every start** (lit from the panel); **every new USB thing waits for my yes** (except the laptop's own keyboard and touchpad); **the Asus is reachable anywhere** through a private tunnel (phone too) using **Headscale on the Asus** (my own "phone book", instead of Tailscale's company servers; works while the Asus is on). **Zones, part 1: rooms** (light, fast, for normal apps): Trusted (my files and internet, like the Control Panel), Private (no internet, own folder), Online (internet, own folder only, never my files). **Golem Key and Windows files** (to settle at that stage): GOLEM2.0 in the app may see, copy and change the friend's files; Windows sees only my SWAP folder. Lit/dark switch, live connections, per-app permissions, blocklist, **the Asus as my cloud** (sync; waiting room on the pendrive), phone access (private tunnel), online AI.
   **Right after the Lantern: Zones, part 2: cages** (strong, for dangerous software such as a virus or spyware): a whole pretend computer (the same QEMU as the Golem Key app) with a tiny Linux inside; nothing of mine inside, no shared folders; **reset to clean with one button**; internet **off by default**, openable per cage while the Lantern watches and shows every connection. Linux viruses only for now. 1–2 GB of memory each (mostly the Asus; the Dell runs one small cage at a time).
4. 💤 **Mask**: truth log, integrity check (the anti-virus core), process watch, bareness audit; **Windows-virus check on every file going into GOLEMBOX and SWAP** (a door rule: Windows programs, scripts, shortcut tricks and Office files with macros can't enter without my yes); settled (2 Dec): **truth log kept forever** (on the pendrive until the Asus cloud exists, then moved there); **integrity check at every start: if a system file changed without an update, refuse to start and go back to the last good version** (the other room A/B on the pendrive, the last save in the app); **unknown process: Red alert + truth-log line + a stop button**; a switch for the part list: by itself (now) or ask only the first time on each laptop.
5. 💤 **Echo**: my own AIs, offline (llama.cpp), several Echos each its own person, voice notes to text offline (whisper.cpp), Hinglish/Hindi/English; training on the Asus's NVIDIA card; a separate download, not part of the base.
6. 💤 **Terminal and editor**: GADA rethought without Xorg (Notepad-style keys, file panel, the gada, CRT look).

## Keeper
One job per session, then report here and stop until Aaryan says "next". Bundle tests.

Smaller and nothing hidden (from the 1 Dec 2026 review: 353 MB now, target about 200 MB without losing anything I use):
- ✅ Remove the language data (ICU, 32 MB) and find which part pulls it in (1 Dec, see report below)
- ✅ Take the starter-pack maker (dracut) and its helpers off the finished system (only needed while cooking) (1 Dec, see report below)
- ✅ Remove sound settings (ALSA, 9 MB) while sound is off; orphaned parts-shop records (7 MB); most text converters (gconv, 9 MB); trim the hardware name list (hwdb, 18 MB) (2 Dec, see report below)
- ⏳ curl's extras (about 3 MB: SSH, Asian-name and other add-ons curl is built with). They can't be taken off a ready-made curl, only by cooking our own curl, so this waits until it's worth it
- 💤 Trim kernel drivers no laptop of mine uses (about 40 of 94 MB): **wait** until the Dell and Asus part lists have arrived and the three flavours exist (step 1.3); Golem Key keeps general drivers
- 💤 Swap the Golem Key app's QEMU (from MSYS2) for one we build ourselves from source, without changing how it works; then make the app's close button a proper shutdown
- ⏳ Pin SDL, stb and the Caladea font by fingerprint
- ⏳ List and explain (or remove) every Void file we didn't write that changes behaviour: hardware-waker rules, login scripts, PAM settings
- ⏳ Tidy build.sh; keep MAP.md complete

Reports (newest first):
- **2 Dec 2026: checked and merged the Builder's night work** (step 1.2: the Golem Key app; item 2: the Control Panel from one template).
  - Clash: only PLAN.md and DECISIONS.md, where the Council had already answered the Builder's two ❓ (closing the window; xbps for the Drivers page). Kept main's answers, kept the Builder's 📝 notes, and marked its two ❓ as answered. The code had no clash.
  - Read the code: every download for the app's engine is checked by a chain (MSYS2's keys pinned by fingerprint → the shop's signed list → each package's fingerprint); the first-start changes (bigger letterbox, room B, seed) only happen once, on a new pendrive; the panel's settings are kept by updates.
  - Cooked the merged result (the Builder's tests ran without my 2 Dec size cuts). The first cook stopped because busybox.net didn't answer (outside, not our code); the second try passed.
  - Tests: **virtual laptop: all 25 checks passed** (new: letterbox grows to exFAT with the app and its seed; every panel page clean; F finds; red alert). **Windows computer: all 10 passed** (the app makes its own pendrive, starts, memory ≤ 4 GB, internet off then on, saves made/loaded/deleted, proper switch-off, nothing left behind).
  - Numbers: system room 283 → 284 MB (+1 MB: the panel's pages and helpers, the exFAT tool). The app's engine (QEMU, 148 MB) sits in the letterbox, not the system room: pendrive download 174 → 214 MB; `doas update` download unchanged (172 MB).
  - Notes for my list: (1) the engine is 148 MB: the self-built QEMU should shrink it a lot; (2) MSYS2's shop list isn't pinned to one date, so two cooks may get slightly different engine versions (each one still fingerprint-checked and listed in engine-received.txt); I'll pin it with the other downloads.
  - Merged into main. Nothing published (v32 still offered).
- **2 Dec 2026: four small cuts.**
  - Sound settings (ALSA) removed: 9 MB. They came with the kernel part (linux-base → sof-firmware/alsa-firmware); no sound library is even on GOLEM2.0, so nothing read them.
  - Text converters (gconv): 9 → 1 MB. Kept UTF-16/32/7 and Western European; plain text (UTF-8) is built in.
  - Hardware name list (hwdb): 18 → 6 MB. Dropped network-card maker names, ACPI/Bluetooth maker names and SDIO/Hyper-V lists, and the list's sources (only used to remake it). Kept PCI/USB part names (the part list uses them) and keyboard, touchpad and sensor fixes.
  - Parts-shop records removed: 7 MB. GOLEM2.0 has no parts shop (it updates as a whole room); the same list stays outside in parts-received.txt.
  - Not done: curl's extras. They're built into curl itself, so only cooking our own curl removes them (about 3 MB); left as its own item.
  - Numbers: system room **317 → 283 MB** (−34 MB); download 180 → 174 MB. Since 1 Dec: 353 → 283 MB.
  - Tests: cook passed; virtual laptop test passed everything, plus a new check that the part list still shows part names. Merged into main; nothing published (v32 still offered).
- **1 Dec 2026: starter-pack maker (dracut) taken off the finished system.**
  - What changed: the starter pack is made while cooking; right after that, the recipe takes off dracut and four helpers only it uses (cpio, kpartx, device-mapper, libaio), plus its settings and modules folder. A helper stays if anything else needs it, and the cook log says so (none did this time).
  - What stays, on purpose: util-linux (your data room is made with its `sfdisk`/`partx`), so the ICU libraries it pulls in stay too (their 32 MB data is already gone). bash, coreutils, grep, sed and find also stay: dracut used them, but they are everyday commands you might type, so taking them off would need your yes.
  - Numbers: after "make it light" 292 → 287 MB; system room **322 → 317 MB** (−5 MB; dracut itself is small); download 181 → 180 MB. Since this morning: 353 → 317 MB.
  - Tests: cook passed; virtual laptop test passed everything, plus a new check that dracut is gone and the starter pack is still there. Merged into main; nothing published (v32 still offered).
- **1 Dec 2026: checked the Builder's pull request #3** (step 1.1, part list sent at start). Read the code: the list is admin-only, it is sent in the background, an unchanged list isn't sent again, and the result goes into the boot diary. Cooked the builder branch and ran the virtual laptop test: **everything passed**, including the 3 new checks (list made with laptop and PCI parts, admin-only; serials and MAC included; diary notes it). The test token is fake, so on the virtual laptop the list is made but GitHub refuses it, as expected. No clash with main. Merged into main; nothing published (v32 still offered).
  - Size: unchanged (a few lines in two existing scripts; no new file, no new download).
  - Note for my list: the part names come from the hardware name list (hwdb), so when I trim hwdb I must keep PCI/USB names.
- **1 Dec 2026: checked the Council's pull request #2** (part list sent at start, instead of a Windows hardware reporter). Only PLAN.md and DECISIONS.md change, so nothing to cook or test; no clash. Merged into main; nothing published. Note for the Builder: the virtual laptop test will need a check for step 1.1 (pretend token, so it must not really send); I'll add it when that step arrives.
- **1 Dec 2026: checked the Council's pull request #1** (Golem Key first, item 1 in six steps). Only PLAN.md and DECISIONS.md change, no system files, so nothing to cook or test. It merged cleanly with my ICU work (no clash). Merged into main; nothing published.
- **1 Dec 2026: language data (ICU) removed.**
  - Who pulled it in: the kernel part → linux-base → dracut (the starter-pack maker) → util-linux → liblastlog2 → sqlite → ICU. util-linux must stay (the start script uses its `sfdisk` and `partx` to make your data room). No program of ours uses sqlite; only liblastlog2 (a login-history helper we don't use) does. The cook now prints this chain into parts-received.txt every time.
  - What changed: the recipe deletes ICU's 32 MB data file. Its small libraries stay, so every program still starts. (Taking dracut off the finished system, the next item, may remove this whole chain.)
  - Numbers: system room **353 → 322 MB** (−31 MB); after "make it light" 323 → 292 MB; pendrive download 189 → 181 MB.
  - Tests: cook passed; virtual laptop test passed everything (login, doas, data room, token, online, panel at all 5 animation levels, password change, update into room B, restart from room B, letterbox).
  - Also fixed in the tests: testing a branch other than main now uses that branch's own cook, and **never publishes** a version. Before, any test that passed could publish whatever was cooked last, even from a side branch. Testing main works exactly as before.
  - Merged into main. Nothing published: v32 is still what `doas update` offers.

Faster, with numbers:
- ⏳ Measure on every start: boot time, memory, panel drawing speed (into the diary and reports); then improve, before/after

Working:
- ⏳ Test every change; keep the virtual laptop test covering every feature (and each version once they exist); press through every panel page, not only open/switch/close

## Waiting on me (Aaryan)
Each chat that needs me adds a line here: which chat, what, how long it takes.
- 💤 When the proper build is ready (not before): flash it, start the Dell and the Asus from the pendrive once each and go online (the part lists send themselves), then try the Golem Key app in Windows
- 💤 Make the GitHub token for golem-reports (only needed from the proper build on)
