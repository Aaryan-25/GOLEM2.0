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

## Bareness
From the 1 Dec 2026 review (353 MB now; target about 200 MB without losing anything I use):
- ⏳ Remove the language data (ICU, 32 MB) and find which part pulls it in
- ⏳ Take the starter-pack maker (dracut) and its helpers (bash, coreutils, cpio, disk-array tools) off the finished system; they're only needed while cooking
- ⏳ Remove sound settings (ALSA, 9 MB) while sound is off; orphaned parts-shop records (7 MB); most text converters (gconv, 9 MB); trim the hardware name list (hwdb, 18 MB); curl's extras
- ⏳ Trim kernel drivers no laptop of mine uses (about 40 of 94 MB)
- ⏳ Pin SDL, stb and the Caladea font by fingerprint (right now they're "newest" or by name)
- ⏳ List and explain (or remove) every Void file we didn't write: hardware-waker rules, login scripts (/etc/profile.d), PAM settings
- ⏳ Tidy build.sh (leftover debug checks); keep MAP.md complete

## Speed
- ⏳ Measure on every start: boot time, memory, panel drawing speed (into the diary and reports)
- ⏳ Then improve startup and the panel's Auto choice, with before/after numbers

## Tester
- ⏳ Keep the virtual laptop test covering every new feature
- ⏳ Test each flavour on its own; check every pull request; publish tested versions
- 💤 Press through every panel page in the test (Wi-Fi, Update, Send to Claude), not only open/switch/close

## Flavours
- ⏳ golem-dell (installed on the Dell)
- ⏳ golem-asus (installed on the Asus): needs the Asus boot diary first (its keyboard didn't work; Wi-Fi card unknown)
- ⏳ Golem Key: app inside Windows + bootable/installable part
- ⏳ Install onto a PC (SPELL → Install in the panel)
- ⏳ Driver packs from Void's parts shop; class drivers kept always; non-free shop for NVIDIA

## Control Panel
- ⏳ Tick-list of old Golem's pages with me, one tab at a time
- ⏳ Devices page: projector (second screen), webcam, printer…
- 💤 Carved letters, the opening animation, sounds

## Lantern
- ⏳ Explore ideas with me
- ⏳ Lantern v1: lit/dark switch (dark at every start) + live connection list + "only GitHub allowed"
- 💤 USB ports through the Lantern; per-app permissions; blocklist; Asus cloud and sync; phone access (Tailscale); online AI

## Mask
- ⏳ Explore ideas with me
- ⏳ Mask v1: fingerprint check of every system file + process list + truth log
- 💤 Bareness audit, size budget, startup list, device watch

## Echo
- ⏳ Explore with me: Echo in GOLEM2.0 (offline, llama.cpp; several Echos, each its own person; voice notes to text offline; Hinglish, Hindi, English)
- 💤 Training on the Asus's NVIDIA card; the Dell using the Asus's power when online; extensions with permissions

## Terminal
- ⏳ Explore with me: my terminal and editor for GOLEM2.0 (old Golem's GADA: Notepad-style keys, file panel, the gada, the CRT look), without Xorg

## Waiting on me (Aaryan)
Each chat that needs me adds a line here: which chat, what, how long it takes.
- ⏳ Flash v32 (or newer) once, test on the Dell: Wi-Fi, the panel, `doas update`
- ⏳ Start the Asus from the pendrive once, and send the boot diary from GOLEMBOX
- ⏳ Make the GitHub token for golem-reports and drop it into GOLEMBOX
