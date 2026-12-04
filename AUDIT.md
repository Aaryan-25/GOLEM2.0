# GOLEM2.0 audit (the first flash)

The Auditor: read and test only. It checks main against README, CHATS, PLAN, DECISIONS (the rulebook) and MAP.
It doesn't fix anything itself.

## Check 2: 4 Dec 2026, 16:20 (main at `8520866`)

**Safe to publish: no.**

None of the 12 items on PLAN.md's "The Auditor's must-fix list" is fixed on main yet.
Since check 1 (main `0b633f7`), only PLAN.md and DECISIONS.md changed (the Council's commits `cfaa874` to `8520866`).
Every code and test file the list is about is byte-for-byte unchanged on main.
I also looked at the `finisher` branch (newest `6a9907d`, 16:11). Its work in progress is about the earlier Council items (settings, `try`, decision tests). It doesn't touch items 1–12 yet.

| # | Must-fix item | Fixed on main? | What I checked |
|---|---|---|---|
| 1 | Built-in keyboard and touchpad never cut | No | `recipe/tools/lantern` `panic)` still cuts every USB device but the pendrive. Nothing treats built-in (fixed-port) devices as the laptop's own. `tests/drive.py` still requires the panic key to cut a USB keyboard. |
| 2 | Idle lock only locks the screen | No | `recipe/panel/golem-input.c` `lock_sessions()` still sends SIGKILL to everything on tty1–6. |
| 3 | Data room: second key (password) + header backup | No | `recipe/files/start` `lockroom()` still formats the data room with the random room key only. There's no header backup anywhere. |
| 4 | Interrupted first start is safe | No | `files/start`: if the data room isn't a lock, it still falls back to "your files stay inside the system room". There's no retry of a half-made first start. |
| 5 | echo-pack and gada-pack in the release | No | `.github/workflows/check.yml` `gh release create` still uploads only golem2.img.xz, system.img.xz, system.img.sha256, version.txt, changes.txt. The tests still install from `http://10.0.2.2:8000`. |
| 6 | Install hidden on the real laptops | No | `recipe/panel/pages` `install.show` and `recipe/tools/golem-install disks` are unchanged: the laptop's own disk is offered. |
| 7 | README | No | README line 41 still says `doas passwd lilgolemwitch`. Nothing about `doas golem-key new`, and it still says saves are "only in the Golem Key app". |
| 8 | The Mask never freezes the laptop | No | `recipe/mask/law.c` still answers one program start at a time with no time limit. Re-tested on Linux 6.18: while the guard was paused, a program start waited until the guard went away (39 s; `timeout` couldn't stop it). |
| 9 | Guard holes closed | No | Re-tested on Linux 6.18 with a small copy of mask-law's fanotify check (one watched temporary drive; unmapped test files). Details below. `files/start` still skips the start check silently when `golem/a.sum` is missing (`mask check` exit 2, no alert). |
| 10 | Fn keys, WPA3, Wi-Fi password not in history | No | Nothing reads KEY_BRIGHTNESS*/KEY_VOLUME*/rfkill. `recipe/tools/wifi` still uses `wpa_passphrase` (WPA2 only) and takes the password on the command line. |
| 11 | Docs: BitLocker warning, Asus Esc trick | No | No file in the repo mentions BitLocker, Secure Boot or the Asus Esc key. (PLAN now asks for a Rescue guide; none exists yet.) |
| 12 | "Trust what I make" narrowed | No | `recipe/mask/watch.c` `origin()` still marks anything written under a `gada` process as "gada" unless the writer is on the short DL/COPY list. So `curl URL \| tee file` in GADA's terminal still goes to Trusted by itself. |

Item 9 re-tests (same results as check 1):
- `/tmp/tfs/evil` started directly: **blocked** (the guard works for normal program starts).
- `/lib64/ld-linux-x86-64.so.2 /tmp/tfs/evil`: **ran**, and the guard was never asked.
- `LD_PRELOAD=/tmp/tfs/evil.so /bin/true`: **loaded**, and the guard was never asked.
- `unshare -Urm`, a new temporary drive, a copied program run from it: **ran**, and the guard was never asked.
- `unshare -Urm`, a bind mount over `/usr`, then `/usr/bin/evil2`: the guard sees the path `/usr/bin/evil2`. law.c's `decide()` lets any path on the system list through without checking its fingerprint (`find(sys_map, nsys, path)`). So a program named like a system file gets in.

**Fixed and tested** means: the code on main changed, a test in `tests/` would fail if the fix were taken out, and a Check on main passed with it. None of the 12 meets that yet. I'll check again when the Finisher says they're done.

---

## Check 1: 4 Dec 2026, 16:00 (main at `0b633f7`)

**Safe to publish: no, not yet.** Most of the safety design holds up, but the rulebook isn't met yet, and a few problems could lock Aaryan out or break things on day one.

### Must fix before the flash (check 1)
1. **The rulebook isn't met.** DECISIONS 4 Dec 15:54 and 15:56 moved two things to before the first flash: the Info tabs at 10/10, and every setting plus the goal board. The Finisher's "ready" (15:24) came before them.
   - `tests/decisions.py`: 45 decisions still have no test.
   - The board only warns; the layout check in `check.yml` ends in `|| true`.
   - PLAN's first-flash list also has Shift+F5 / `try` before the flash; the Finisher's report put it after.
2. **The Asus keyboard was never looked into.** The Asus card has no keyboard line, yet item 1.4 ("its keyboard") is ticked.
   - The Lantern assumes the built-in keyboard isn't USB. On the Asus TUF it most likely is.
   - The panic key (Ctrl+Alt+Esc) cuts every USB device but the pendrive, and the test checks that it cuts a USB keyboard.
3. **README gives the wrong password command.** `doas passwd lilgolemwitch` changes only the login, not the lock, so you'd end up with two passwords.
4. **The idle lock kills long jobs.** It force-stops everything on the text screens after 5 minutes without a key. An update or save takes longer and gets killed (safe, but it fails). A cut-off Install leaves an erased disk.
5. **Echo's engine and GADA's helpers can't be downloaded.** The release doesn't include echo-pack or gada-pack, and the tests hide this by using the test computer's server.
6. **Install is live on the real laptops.** Only typing ERASE protects Windows; the 1 Dec decision says virtual laptop only for now.

### Checked and solid
- **Password at start:**
  - Wrong password: refused and asked again (tested).
  - Password change: also updates the other room (tested).
  - The map law can't block the unlock or the start (both run before it starts).
  - A refused login start file is skipped, so it can't lock you out.
- **Updates and the start check:**
  - Update into the other room keeps the password (tested).
  - A changed system file makes it go back to the other room (tested).
  - A laptop with no security chip still starts (tested).
  - Another key's signature is refused (tested).
- **GADA** autosaves every 2 s.

### Smaller things for after the flash (check 1)
- **Lockout and files:**
  - The hidden boot menu and the safe-mode entries have no test.
  - The save test writes the update over the loaded room before restarting, so only "files come back" is proven.
  - Loading a save puts back the save's older truth log.
  - The data room opens only with a key kept inside room A.
  - A cut-off first start can leave files in the system room.
  - Every update will be "sign it now" (the protection is the key password), publishing signs nothing, and the flash file has no fingerprint.
  - A missing `golem/a.sum` silently skips the start check.
- **Laptops:**
  - The Dell's drivers and firmware are all there; the Asus's Wi-Fi and screen are too.
  - Without a driver, the Asus NVIDIA card stays on and drains the battery.
  - Real Wi-Fi is never tested; no airplane key or WPA3-only support; the Wi-Fi password stays in the terminal history.
  - Nothing reads the Fn brightness/volume keys.
- **Guards:**
  - Caught (tested): unmapped/changed programs, script files, `.`/source, lookups around the Lantern, DoT, known DoH, new USB devices, guarded files, a fast ransomware burst, the firewall being removed, mods touching guard settings, other keys' signatures.
  - Slips through: the ld.so loader, LD_PRELOAD, unshare + a temporary drive, faked `/usr` paths, "trust what I make" (`curl | tee`), piped scripts, slow or spread-out ransomware, unlisted DoH servers.
- **Never hang:**
  - The numbers are honest for what they measure, but they come from fast server cores with a 1 MB brain.
  - 6.1–6.8 s stops at the password prompt.
  - The Mask's one-at-a-time check has no time limit: its fingerprint maker ran at about 230 MB/s on a server, so a big new file holds every program start for seconds.
- **Tests that pass too easily:** local-server downloads, the Lab never installed inside GOLEM2.0, the Golem Key auto-save checked by reading only.
- **Day one:**
  - Echo can't install.
  - The Asus has no NVIDIA driver, so QLoRA won't work.
  - GADA's helpers can't download.
  - README doesn't mention `golem-key new`.

### Check yourself at the first start
1. Before any BIOS change, check BitLocker/Device encryption in Windows and save the recovery key. Secure Boot must be off.
2. Plug a USB keyboard into the Asus before starting, and don't press Ctrl+Alt+Esc there.
3. Don't interrupt the first start.
4. On the Asus, Esc also opens its own boot menu: pick the pendrive, then press Esc again.
5. Set Lock after to "never" before updates or saves.
6. Wi-Fi: `doas lantern lit` first; try the airplane key; set the phone hotspot to WPA2.
7. Change the password only with `doas golem-passwd` (the Golem Key app keeps the old one).
8. Keep copies of important files off the pendrive.
