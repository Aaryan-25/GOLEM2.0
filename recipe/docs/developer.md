# Developer guide
Where am I: GOLEM2.0's guides > Developer guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).
You are GOLEM2.0's developer now. This guide is how it's made and how to change it safely.

## Contents
- [The big picture](#the-big-picture)
- [The repository](#the-repository)
- [The cook](#the-cook)
- [The tests](#the-tests)
- [The goal board](#the-goal-board)
- [Changing it safely, step by step](#changing-it-safely-step-by-step)
- [Common jobs](#common-jobs)
- [Making a new version and bringing it in](#making-a-new-version-and-bringing-it-in)
- [Code style](#code-style)
- [When a cook or a test fails](#when-a-cook-or-a-test-fails)
- [Known limits and how to do them myself](#known-limits-and-how-to-do-them-myself)
- [Why it is the way it is](#why-it-is-the-way-it-is)

## The big picture
GOLEM2.0 = the Linux kernel + a strict list of parts from Void Linux (its "parts shop") + our own small files on top. Our files are shell scripts and small C programs, each with a top comment saying what it does and why.
- **The start**: GRUB (recipe/files/grub.cfg) > the starter pack (dracut-made, with recipe/unlock asking the password) > init (recipe/files/inittab) > the start script (recipe/files/start). GRUB also shows its menu on a serial port when the computer has one (only the virtual test laptop does: the tests read it there).
- **The Mask**: recipe/mask/law.c (the map law, fanotify), recipe/mask/watch.c (the watch), recipe/mask/ask-mask.h (the shells' question), recipe/tools/mask (the command).
- **The Lantern**: recipe/tools/lantern (nftables, dnsmasq, USB), recipe/tools/bt (Bluetooth). dnsmasq is built by recipe/build.sh from its own source (2.93, Void's fingerprint) with nftset, because Void's has none and "no lookup, no connection" needs it.
- **The screens**: recipe/panel/panel.c (FATE and the Start panel, SDL3), recipe/panel/pages and start-pages (every page, as shell), recipe/gada/ (GADA and its terminal).
- **The guard**: recipe/speed/guard.c. **Keys**: recipe/panel/golem-input.c.
MAP.md lists every file: where it is, what it does, why it's there.

## The repository
| Where | What |
|---|---|
| recipe/ | Everything that goes into GOLEM2.0 (the cook reads only this) |
| recipe/build.sh | The recipe itself, step by step |
| recipe/parts.txt, toolbox.txt | The parts from Void, and the toolbox (BusyBox) tools |
| recipe/settings/settings.txt | Every setting: area, name, start, safe range, plain words |
| recipe/info/ | The hand-written Info (components.txt, pages.txt) |
| recipe/docs/ | These guides |
| recipe/laptops/ | The laptop cards |
| tests/ | The tests and the goal board |
| .github/workflows/ | cook.yml (the cook), test.yml (the virtual laptop), check.yml (all of it) |
| PLAN.md, DECISIONS.md | What's done and next; every decision with its date |

## The cook
GitHub Actions runs recipe/build.sh inside a Void Linux container (pinned by its fingerprint). It installs the parts, builds our programs and the toolbox, makes the map (every file's fingerprint), the Info, and writes `golem2.img.xz` (the flash file) and `system.img.xz` (an update). Every download is pinned by a fingerprint (the goal board checks it).
Start one: on GitHub, Actions > Check GOLEM2.0 > Run workflow, with parts = all (it cooks only if the recipe changed, else it reuses the last cook).

## The tests
- **tests/drive.py**: a person using GOLEM2.0 on a virtual laptop (QEMU), through its text port and screen. Split into parts by `#@ part NAME` lines: fate, start, lantern, mask, lab, gada, rooms (and speed, which is tests/speed.py). tests/part.py runs one part.
- **tests/speed.py**: the never-hang test (full memory, full processor, the rescue key).
- **tests/key-test.ps1**: the Golem Key app on GitHub's Windows computer.
- Every test prints `OK: ...` lines; tests/decisions.py links each decision to the OK line that proves it.
- After every part, the map law is checked: nothing GOLEM2.0 needs may have been stopped.

## The goal board
`sh tests/board.sh` runs before every cook; any GATE line stops it:
- tests/map-check.sh: every repo file is on MAP.md, every download pinned.
- every `$bb TOOL` our scripts use is on recipe/toolbox.txt.
- tests/numbers.py: every number is a setting, or says `fixed: why` on its line or the line above.
- tests/decisions.py: every decision linked to its test (or marked rule, later, replaced).
- shellcheck (rules switched off are explained in .shellcheckrc), pyflakes, no tabs or spaces at line ends.
- tests/info-check.sh: every page and part has its Info, stamped against its code.
- tests/docs-check.sh: every guide is there, links work, the Settings book is current, sentences are short, special words are in the glossary.

## Changing it safely, step by step
1. Make a branch. Change the recipe.
2. `sh tests/board.sh` on your computer: fix every GATE.
3. Changed a page or a part? Read its Info (recipe/info/), fix the words, then `sh tests/info-check.sh --restamp`.
4. Push; run Check on the branch. Read the failing part's output (each test says what it expected).
5. Everything passes: merge into main; run Check on main.

## Common jobs
**Add a FATE page**: a line in the index at the top of recipe/panel/pages (`TAB|Name|id|search words`), then `id.show)` (rows: row, ask, sure, secret, txt) and `id.do)` (what Enter does). Write its Info in recipe/info/pages.txt. Add a test in tests/drive.py.
**Add a setting**: a line in recipe/settings/settings.txt (`area|name|start|range|plain words`); read it with `get name START` (shell) or `setting_i("name", START)` (C). Then `sh docs/make-settings.sh > docs/settings.md` (from recipe/).
**Add a driver or firmware**: the laptop's card (recipe/laptops/), or recipe/firmware-keep.txt; check recipe/drivers-remove.txt doesn't remove it.
**Add a Lantern rule**: the `rules()` function in recipe/tools/lantern (your own lines also go in /etc/golem/lantern/my-rules.nft without a new version).
**Add a Mask check**: decide() in recipe/mask/law.c; a truth-log line in watch.c's kinds; a test that tries to get around it.
**Add a test**: in the right `#@ part` of tests/drive.py: `send(...)`, `wait(...)`, `ok("plain words")`. Use `$((40+2))` markers so the echoed command can't match.

## Making a new version and bringing it in
1. Check passes on main. Publish it: Run workflow on main with publish = yes. Every file is signed by GitHub and the flash file's fingerprint goes into the release notes.
2. On the laptop: copy system.img.xz, system.img.sha256, version.txt and changes.txt into GOLEMBOX/update (`doas box open`).
3. `doas update`: it shows what changed and asks your update key's password to sign it. It goes into the other room; restart.

## Code style
- Plain words in every comment and message. A comment says why, not only what.
- Dense one-line style is on purpose (short files you can read in one go). Automatic formatters (shfmt, clang-format) aren't applied: they would split lines and separate a number from its `fixed: why`.
- No hidden numbers: a setting, or `fixed: why`.
- Every file has a top comment. Every new file goes on MAP.md.

## When a cook or a test fails
- The cook prints the step that stopped ("Toolbox is missing", "MISSING for a laptop", a compile error). Fix that line.
- A test prints `FAIL: what it expected` and the screen or the text port. The screens are kept as pictures (check.yml's screens job).
- Two failures on the same thing: stop guessing; read the code path again and fix it in one go.

## Known limits and how to do them myself
- **The speed targets** (FATE under 0.1 s, a page change under 0.05 s, waking in about 1 s, cold start to password under 10 s) can only be measured on the real laptops. How: tests/speed.py's timing code works on a real laptop too: run its ask() steps by hand with `time`, and the guard's settings (TRUE NAME > Settings: Speed) are the knobs.
- **Clean-code leftovers**: shfmt and clang-format style, cppcheck's style notes and repeated code are warnings only on the board (see Code style). To clean one file: format it, then check that every `fixed:` comment still sits on its number's line (`python3 tests/numbers.py`).
- **Checked only by hand** (no virtual hardware for them): Bluetooth pairing, the Fn screen light and airplane mode, WPA3, the NVIDIA card asleep, the keyboard light, sleep and wake. The [Laptop notes](laptops.md) list them.
- **GADA's debugger** can't start a program from /tmp or your home (nothing runs from there as a program). Debug inside the practice room or a cage, where those rules are yours.
- **Publishing** (signing with GitHub's attestation) runs only on main with your yes: its first real run is the first publish.

## Why it is the way it is
DECISIONS.md is the reason behind every design choice, with dates. A few that shape everything:
- Bare and readable: only what's on the parts list; our own small files.
- Dark by default: the Lantern starts dark; nothing leaves unless you start it.
- The map is the law: nothing runs that isn't on it.
- No online backer: GOLEM2.0 never fetches anything by itself. New versions are files you bring, or the newest tested one you ask for (`doas update online`, through the lit Lantern); either way signed with your key.
- In the loop, easy words, options, nothing unasked: the four principles (TRUE NAME > Golem's principles).
