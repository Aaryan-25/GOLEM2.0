# GOLEM2.0
My own bare-bone system that I can understand: small, fast, nothing hidden.

## What it is
- Base: Void Linux (glibc version), used only as a parts shop with a strict list.
- On top: only my own small files, each explained in plain words.
- The one closed box allowed: NVIDIA's driver, on the Asus only (allowed, but not in this version: the NVIDIA card sleeps unused, the Intel graphics run the screen).

## The idea
- One pendrive, my whole system: it starts on the Dell and the Asus (it recognises which and loads the right drivers), and inside a friend's Windows as the Golem Key app. Nothing on another computer is touched.
- Dark by default: no internet until I light the Lantern, no new USB device or Bluetooth pairing without my yes, nothing runs that isn't on the map.
- No online backer: GOLEM2.0 never fetches updates or anything else by itself and never phones home. A new version is a file I bring, or one I ask for with `doas update online` (downloaded through the lit Lantern); either way it installs only when signed with my own key.
- The Asus is my own cloud for big things (direct, through my own Headscale).
- Won't start on Apple-chip Macs.

## The guides
Everything about using, rescuing and changing GOLEM2.0 is in **[recipe/docs/start.md](recipe/docs/start.md)** (also in GOLEMBOX/guides on the pendrive, and `guide` on the system). Flashing it: [recipe/docs/flashing.md](recipe/docs/flashing.md). When it won't start: [recipe/docs/rescue.md](recipe/docs/rescue.md).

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
| `doas wifi list` / `doas wifi "Name"` (Name: the network's name; it asks the password; WPA3 and WPA2) / `doas wifi off` (the Lantern lit first) | Wi-Fi (the Fn airplane key switches every radio off) |
| `doas phone` | online through the phone's USB cable (USB tethering) |
| `doas update` | a new version I brought (in GOLEMBOX/update or on a USB stick), signed with my key; it goes into the other room |
| `doas bt` / `doas bt on` / `doas bt pair ADDRESS` | Bluetooth: off at every start; pairing only after my typed yes |
| `doas box open` / `doas box close` | GOLEMBOX as a folder (~/GOLEMBOX), to swap files with Windows |
| `guide` / `guide find WORDS` / `guide rescue` | every guide, one search over everything |
| `doas practice start` | the practice room (the Asus): a copy of GOLEM2.0 to learn on |
| `doas report` / `doas task` | send a report to Claude / run Claude's task (shown whole, then y; exactly that copy runs) |
| `doas golem-passwd` | change my password, for the login and the lock on every room at once (the first one is `arise`). **Forgotten = my files are gone for good**: keep it written down somewhere safe |
| `doas golem-key new` | make my own update key (once, before the first update): it asks a key password twice; the key is kept, locked, in the data room (`/home/.golem/keys`). `doas golem-key backup` puts a still-locked copy in my home folder (`golem-update-key.BACKUP`): copy it off the laptop. **Lost key = no more updates** |
| `doas reboot` / `doas poweroff` | restart / switch off |
| `doas save list` / `make NAME` / `load NAME` / `delete NAME` | game-like saves: on the pendrive they're kept in the locked data room (`/home/.saves`); in the Golem Key app, in the app's own locked disk. Loading one brings the system and my files back on the next start |
| `try FILE` | run a file from outside safely: it asks Private, Online or Cage (GADA: Shift+F5) |

To give GOLEM2.0 my GitHub token: save it as `github-token.txt` in the **GOLEMBOX** drive (from Windows). It's moved somewhere safe on the next start.

**GOLEM2.0 inside Windows (the Golem Key app):** start GOLEM2.0 once from the boot menu first (it grows GOLEMBOX to 32 GB and prepares the app). Then, in Windows, double-click `GOLEM-KEY.cmd` in GOLEMBOX. It opens full screen; close it from inside (Power page, or `doas poweroff`). Internet is off at start: light the Lantern, then `doas wifi` turns it on through Windows' connection.

## Now
See PLAN.md.
