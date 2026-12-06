# Handover (6 Dec 2026, 11:45): GOLEM2.0 is now Shadow Lantern
Branch `v1043` (from `wishes`): v1042 + ftp.gnu.org → mirrors.kernel.org (the cook kept failing on it) + Echo off the
Start panel + "Shadow Lantern" on the window and the lock screen. Published from main only if every part passes
(Aaryan asked for something usable at once, 11:40). Next, v1044: the new Lantern (Aaryan-25/lantern) as a Wayland
compositor in C replacing the Start panel and FATE's drawing, FATE's pages into lantern.conf, the WAR tab (Lantern +
Mask), the Needle (Aaryan-25/needle) replacing GADA, Echo and GADA removed, the full rename. See DECISIONS.md, 6 Dec late morning.

# Handover (5 Dec 2026, evening): where the Finisher stopped

Read this first, then PLAN.md ("Where I am") and DECISIONS.md. Everything is on the `finisher` branch;
`main` has v1041 (published 5 Dec 20:13, tested: v1036 + the Dell screen fix + the Cloud page).

## State
- **v1036 is flashed on Aaryan's Dell.** First start worked: rooms made and locked, data room in use, Wi-Fi
  (Intel AC-7265) joins, Bluetooth radio, touchpad, sound, battery, TPM all found (report in
  Aaryan-25/golem-reports, reports/2026-12-05_17-47-36_golem.txt).
- **Bug found on the real Dell: no screen for FATE/Start panel/GADA.** i915 couldn't load: it needs CEC and
  rc-core, removed with drivers/media. Fixed on `finisher` (drivers-remove.txt keeps cec rc mc v4l2-core
  common usb); the cook now fails if any laptop card's driver can't load (depmod -e with System.map); the
  test loads i915, iwlmvm, btusb, uvcvideo, snd_hda_intel.
- **Install onto any PC** is switched on (Aaryan, 5 Dec 18:03): FATE > SPELL > Install onto this PC and
  `doas golem-install`, every PC, after ERASE. Graphics/Wi-Fi drivers and firmware for most PCs added
  (AMD, nouveau only when nothing else has the screen, xe, Broadcom, Marvell, Ralink, MediaTek, Qualcomm).
- **The cook for this fix needed the kernel's symbol list:** Void's kernel has no System.map, so the check uses Module.symvers from linux6.18-headers (installed in the kitchen only). Then WEAVE > Cloud was added (the cloud on a page). Run 47521595089 tested the commit before the Cloud page; start a new Check on `finisher` with parts=all for the latest commit. If it passed: merge finisher into
  main, then Check on main with publish=yes **only after Aaryan's yes**. If a part failed: read its job log
  with `gh api repos/Aaryan-25/GOLEM2.0/actions/jobs/ID/logs` (artifact downloads are blocked).
- Aaryan installs the update with: `doas golem-key new` + `doas golem-key backup` (once), the four update
  files in GOLEMBOX/update (from Windows), then `doas update`.
- `doas task` works: write task/next.sh in Aaryan-25/golem-reports; he runs `doas task` (Lantern lit,
  Wi-Fi on); the result comes back as a report in reports/.

## Aaryan's wishes not built yet (5 Dec 18:16, his words summarised)
1. **A real installer like other Linux systems**: it checks the PC's hardware by itself and installs the
   right drivers, downloading what's missing **through the Lantern** (he doesn't want an absolutely offline
   system; downloads are fine when they go through the Lantern and he sees them).
2. **Echo and the Lab on the GPU.** Today Echo's engine (llama.cpp) is built for the processor only, and the Lab trains on the processor: the NVIDIA driver was planned ("comes with Echo") but never built. Aaryan wants it. **NVIDIA drivers, open (nouveau) or proprietary, whichever is better for training AI** (the Asus's GTX
   1650; proprietary + CUDA is the one for training). Today the Lab runs on the processor.
3. **Automatic driver finding and downloading** like any OS (through the Lantern, asked/visible).
4. **Updates stay signed with his own key** (that was to protect him if Claude or GitHub were ever hacked),
   but should be as easy as "plug in and it starts" (the old Golem had that). Possible: GOLEM2.0 downloads
   the newest tested release itself when asked (through the Lantern), shows what changed, and installs only
   with his update key's password.
5. "Plug it in and it starts like other OSs": set the laptop's boot order to USB first (BIOS), or install
   onto the PC.
6. **The cloud laptop**: Aaryan chooses which laptop is the cloud (`doas asus serve` on it; the Handbook's
   "The Asus as your own cloud" explains it). Not built yet: the cloud role starting by itself at every start
   (today `doas asus serve` after each start), and reaching the cloud away from home (relays are off for good,
   so only a direct path works).
These change "no online backer" (THE LAST UPDATE): written in DECISIONS.md (5 Dec 18:16).

**Built on the `wishes` branch (not yet run on the virtual laptop; merge into finisher only after a Check passes):**
wish 4 (`doas update online`, SPELL > Update > Download the newest tested version), wish 6 (the cloud starts by
itself when the Lantern is lit; `asus unserve`), wishes 1 and 3 (`doas laptop find`, WEAVE > Drivers > Find and
get what's missing, the installer checks the PC's parts), wish 5 (Laptop notes > USB first). **Wish 2 (NVIDIA):
not started.** Aaryan chose NVIDIA's open modules, as a **download pack** (20:31), through the Lantern after his yes.

## Aaryan's wishes, 5 Dec 19:24–19:34 (in DECISIONS.md; nothing built yet)
7. **A beginner audit first** (user and developer), by a separate Auditor.
8. **Anvil**: a FATE page that makes an extension step by step (card writes itself, room picked with the reason,
   a self-ticking checklist, a safe try, share signed). golem-ext new / check underneath.
9. **Learning extensions**: the examples open in GADA as tours; the guide also in GOLEMBOX for any phone or PC.
10. **Browser in a GADA panel: NetSurf**, an extension (download after his yes), never sees his files; **asks him
    each time before opening a link from the terminal: the Online room or a cage**; no JavaScript, cookies wiped.
11. **Viewers**: `see FILE` (pictures, PDF with MuPDF, text and Markdown); video and music (mpv) a separate pack.
12. **GADA panels**: minimise (keeps running in its room) and size, each an extension.
All bare-bone (nothing new in the base), on the map, with Info and guides, guards untouched.
13. **My chosen Echos everywhere** (19:37): Echos marked "carry" go with him to every PC and the cloud (not training).
14. **Echo extensions for beginners**: Beginner training, Safe training ("don't burn my chips": heat and power
    watch, pause when hot, no training on battery unless asked, time limits), Try a brain first (in a cage),
    Echo checkup (too big for this laptop?), Undo training. Claude's picks: he can change them.
15. **Device health page + diagnosis** (21:43): WEAVE next to Drivers; health always shown, many diagnoses (Claude chose them; DECISIONS.md), each in plain words with what to do. After v1042.

## How to work with Aaryan (5 Dec 19:23, his words: "Don't dismiss me")
When he asks a question, answer it and wait for his choice. Don't decide for him and carry on.

## Working rules (from the Council)
Push after each step; `sh tests/info-check.sh --restamp` then `sh tests/board.sh` must show 0 gate failures
before every commit; decide small things yourself and mark them "📝 decided by itself"; never publish
without Aaryan's yes; never touch his laptops.

## 6 Dec, night: DOWNSIZED (read this first; it overrides the wish lists above)
Aaryan downsized: only **FATE, the Lantern, the Mask, Info and the guides** are worked on now; Echo, GADA, the Lab,
NVIDIA, the cloud, the Golem Key app, mods, extensions and Install are frozen (hidden, never deleted). v1042 on the
`wishes` branch is on hold (its last Check failed only because ftp.gnu.org didn't answer).
Plans written as Claude Docs (read them before building):
- The Start menu = the old Golem's realm (DECISIONS.md, 5-6 Dec night).
- The Needle: decided 6 Dec 01:56 (DECISIONS.md): changes everything, guards too, with the password from the real
  keyboard only; builds its own versions; others' mods caged first.
- MEMORIES (the Lantern, the Mask, the Needle): https://claude.ai/artifact/UBjBKr4Y7hcNmqbSufZupa — every word and
  item goes in, none of the 20 bolder ideas; both guards built together.
- FATE audit (with Windows XP and the old Golem): https://claude.ai/artifact/DR3yS6PPeMorkThPS8h9kP — an
  independent audit scored it 5/10 (report: wrong marks, password risk, contradictions); FATE was put aside:
  "the problem lies much more behind". Every XP setting: https://claude.ai/artifact/TJHeNy1fijDSeLcLJ6uD8d
- Old Golem vs GOLEM2.0, every difference: https://claude.ai/artifact/UQotdPS3UajoenRRpzC5DE
Rules Aaryan set tonight: nothing asks the password just to look (only applying); work from source-by-source
checklists, then an independent audit, before showing anything as done; don't dismiss his questions.
