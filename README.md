# GOLEM2.0
My own bare-bone system that I can understand: small, fast, nothing hidden.

## What it is
- Base: Void Linux (glibc version), used only as a parts shop with a strict list.
- On top: only my own small files, each explained in plain words.
- The one closed box allowed: NVIDIA's driver, on the Asus only.

## The idea
- GOLEM2.0 runs on any device I use. I can start it from the pendrive on any computer just for a while (nothing on that computer is touched), or install it as that computer's own system. Raspberry Pi gets its own flavour later.
- Three flavours: **golem-dell** and **golem-asus** (installed on my laptops), and **Golem Key** (a pendrive for friends' laptops: mainly an app that runs inside their Windows, plus an installable part).
- It's tied to my GitHub: updates come from there (`doas update`, only tested versions), and Claude reaches my laptops only through GitHub (reports and tasks), never directly.
- The Asus is my own cloud for big data. When it's off, new data waits on the pendrive and moves to the Asus once it's on.
- The pendrive stays minimal; heavy stuff lives on other hardware.
- Won't start on Apple-chip Macs.

## Rules
1. I'm kept in the loop for every single thing.
2. Everything is explained in easy language.
3. Every step comes with options; I choose.
4. Nothing is added unless I asked for it.

## Where to look
| File | What it holds |
|---|---|
| [PLAN.md](PLAN.md) | What's done, what's next, and which chat owns each item |
| [DECISIONS.md](DECISIONS.md) | Everything I decided, with dates (never re-argued) |
| [IDEAS.md](IDEAS.md) | Ideas waiting; nothing here is built unless I move it into PLAN.md |
| [CHATS.md](CHATS.md) | The three chats (Council, Builder, Keeper): jobs, branches, rules |
| [MAP.md](MAP.md) | Every file: where it is, what it does, why it's there |
| [CHAT-PROMPTS.md](CHAT-PROMPTS.md) | The prompt that starts each of the three chats |

## Using it
| Type | Does |
|---|---|
| `doas panel` | the Control Panel (Q/E tabs, arrows, Enter, Esc, F to find anything) |
| `doas wifi list` / `doas wifi "Name"` (it asks the password; WPA3 and WPA2) / `doas wifi off` | Wi-Fi (the Fn airplane key switches every radio off) |
| `doas phone` | online through the phone's USB cable (USB tethering) |
| `doas update` | newest tested version (into the other room; asks first) |
| `doas report` / `doas task` | send a report to Claude / run Claude's task (shown first, then y) |
| `doas golem-passwd` | change my password, for the login and the lock on every room at once (the first one is `arise`). **Forgotten = my files are gone for good**: keep it written down somewhere safe |
| `doas golem-key new` | make my own update key (once, before the first update): it asks a key password twice; the key is kept, locked, in the data room (`/home/.golem/keys`). `doas golem-key backup` puts a still-locked copy in my home folder (`golem-update-key.BACKUP`): copy it off the laptop. **Lost key = no more updates** |
| `doas reboot` / `doas poweroff` | restart / switch off |
| `doas save list` / `make NAME` / `load NAME` / `delete NAME` | game-like saves: on the pendrive they're kept in the locked data room (`/home/.saves`); in the Golem Key app, in the app's own locked disk. Loading one brings the system and my files back on the next start |
| `try FILE` | run a file from outside safely: it asks Private, Online or Cage (GADA: Shift+F5) |

To give GOLEM2.0 my GitHub token: save it as `github-token.txt` in the **GOLEMBOX** drive (from Windows). It's moved somewhere safe on the next start.

**GOLEM2.0 inside Windows (the Golem Key app):** start GOLEM2.0 once from the boot menu first (it grows GOLEMBOX to 32 GB and prepares the app). Then, in Windows, double-click `GOLEM-KEY.cmd` in GOLEMBOX. It opens full screen; close it from inside (Power page, or `doas poweroff`). Internet is off at start: `doas wifi` turns it on through Windows' connection.

## Now
See PLAN.md.
