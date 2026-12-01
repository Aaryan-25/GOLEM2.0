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
- ✅ Real Dell: an earlier version started and logged in (v32 not yet flashed)

## Builder: the order (one at a time; the Council and I can change it)
1. ⏳ **Three versions**: golem-dell (installed on the Dell), golem-asus (installed on the Asus: Intel + NVIDIA, its keyboard and Wi-Fi from the Asus boot diary), Golem Key (an app inside friends' Windows + a bootable/installable part). Includes installing onto a PC (SPELL → Install) and driver workarounds (driver packs from Void's shop, class drivers kept always, non-free shop for NVIDIA, phone key, USB Wi-Fi stick).
2. 💤 **Finish the Control Panel**: tick-list of old Golem's pages, one tab at a time; Devices page (projector, webcam, printer…); carved letters, opening animation, sounds later.
3. 💤 **Lantern**: the only door to the outside, including USB ports. Lit/dark switch, live connections, per-app permissions, blocklist, **the Asus as my cloud** (sync; waiting room on the pendrive), phone access (Tailscale), online AI.
4. 💤 **Mask**: truth log, integrity check (the anti-virus core), process watch, bareness audit.
5. 💤 **Echo**: my own AIs, offline (llama.cpp), several Echos each its own person, voice notes to text offline (whisper.cpp), Hinglish/Hindi/English; training on the Asus's NVIDIA card; a separate download, not part of the base.
6. 💤 **Terminal and editor**: GADA rethought without Xorg (Notepad-style keys, file panel, the gada, CRT look).

## Keeper
One job per session, then report here and stop until Aaryan says "next". Bundle tests.

Smaller and nothing hidden (from the 1 Dec 2026 review: 353 MB now, target about 200 MB without losing anything I use):
- ✅ Remove the language data (ICU, 32 MB) and find which part pulls it in (1 Dec, see report below)
- ⏳ Take the starter-pack maker (dracut) and its helpers off the finished system (only needed while cooking)
- ⏳ Remove sound settings (ALSA, 9 MB) while sound is off; orphaned parts-shop records (7 MB); most text converters (gconv, 9 MB); trim the hardware name list (hwdb, 18 MB); curl's extras
- ⏳ Trim kernel drivers no laptop of mine uses (about 40 of 94 MB)
- ⏳ Pin SDL, stb and the Caladea font by fingerprint
- ⏳ List and explain (or remove) every Void file we didn't write that changes behaviour: hardware-waker rules, login scripts, PAM settings
- ⏳ Tidy build.sh; keep MAP.md complete

Reports (newest first):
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
- ⏳ Flash v32 (or newer) once, test on the Dell: Wi-Fi, the panel, `doas update` (from Releases: golem2.img.xz)
- ⏳ Start the Asus from the pendrive once, and send the boot diary from GOLEMBOX
- ⏳ Make the GitHub token for golem-reports and drop it into GOLEMBOX
