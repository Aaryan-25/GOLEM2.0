# First day
Where am I: GOLEM2.0's guides > First day. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [The first start](#the-first-start)
- [The first ten minutes](#the-first-ten-minutes)
- [The first hour](#the-first-hour)
- [What GOLEM2.0 does by itself, and what it never does](#what-golem20-does-by-itself-and-what-it-never-does)

## The first start
1. Start from the pendrive ([Flashing guide](flashing.md), step 6). The first start takes a minute or two longer.
2. The very first start asks nothing: it locks your system room with the first password, `arise` (a minute or two). From the next start, at `GOLEM2.0: your password:` type `arise` (nothing shows while you type). It then logs you in by itself as `lilgolemwitch`. Later logins (after the lock, or after logging out) ask the same password.
3. The Start panel opens by itself: CONTINUE, GADA, ECHO, FATE, MEMORIES, SLUMBER. Q and E switch tabs, Up and Down move, Enter chooses, Esc goes back. CONTINUE closes the panel (type `start` to open it again).

## The first ten minutes
1. **Your own password.** FATE (asks the password) > SPELL > Password. Type `arise`, then your new password twice. It changes the start, the login, admin and every locked room at once. Write it down somewhere safe: **forgotten means your files are gone for good**.
2. **Your update key.** In a terminal (Start panel > GADA, or Ctrl+Alt+T): `doas golem-key new`. It asks your start password, then a **new** password just for the key (at least 8 letters, not the same as your start password). Then put a backup off the laptop: `doas box open`, `doas golem-key backup ~/GOLEMBOX`, `doas box close`, and copy it from GOLEMBOX to your phone or a stick. Keep the backup and its password safe ([Backup and restore](backup.md)).
3. **Go online, if you want.** WEAVE > Lantern, Enter on "The Lantern" (it turns lit). Then WEAVE > Wi-Fi > Scan, pick your network (its name, as your phone shows it), type its password. When you're done: the Lantern dark again.
4. **The lock.** SPELL > Power > Lock after: 5 minutes is the start (5, 10, 15, 30 minutes or never). The lock only hides the screen; everything keeps running.

## The first hour
- **Make a save**: SPELL > Saves > Make a save. Now you can always come back to this moment.
- **Look around FATE**: Q and E change tabs; I on any page shows its Info (Tab: deeper); F finds anything.
- **Write something in GADA**: Start panel > GADA. Ctrl+S saves. A script you save there is yours: it runs (F5).
- **Try a program from the internet safely**: `try FILE` asks where to run it: Private (no internet, none of your files), Online, or a Cage.
- **Read the keys**: TRUE NAME > All keys, or the [Keys book](keys.md).
- **Echo** (best on the Asus): ECHO > Chat: Install Echo's engine (it's in GOLEMBOX/packs); ECHO > Brains: Add a brain from a file you brought; ECHO > Echos: New Echo ([Echo and Lab guide](echo-and-lab.md)).

## What GOLEM2.0 does by itself, and what it never does
By itself: it starts dark (no internet), keeps Bluetooth off, asks before any new USB device, stops anything not on the map and asks you, dims and locks the screen, keeps the truth log.
Never: it never goes online unless you light the Lantern, never fetches updates or anything else from the internet by itself, never sends anything you didn't send, never runs a program that isn't on the map. The [Privacy guide](privacy.md) lists exactly what can ever leave the laptop.
