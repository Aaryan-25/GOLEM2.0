# Backup and restore
Where am I: GOLEM2.0's guides > Backup and restore. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [The two things you must never lose](#the-two-things-you-must-never-lose)
- [Saves](#saves)
- [Your files, somewhere else](#your-files-somewhere-else)
- [Echos](#echos)
- [Everything back on a new pendrive](#everything-back-on-a-new-pendrive)

## The two things you must never lose
**1. Your password.** It locks every room. Nobody can open them without it: not you, not anyone. Forgotten = your files are gone for good. That is the lock working, not a fault.
- Write it on paper and keep the paper somewhere safe at home (not in the laptop bag).
- Or keep it in a password manager on your phone.
- Change it only when you can write the new one down at once.

**2. Your update key** (`doas golem-key new` makes it). Updates are accepted only if signed with it. Lost key and no backup = no update can ever be installed (GOLEM2.0 still works; you'd flash it again to change it).
- `doas golem-key backup` writes `~/golem-update-key.BACKUP`. It's locked with the key's own password.
- Copy that file off the laptop: to GOLEMBOX, then to a second USB stick or your phone. Keep the key's password with your main password.
- Bringing it back on a new pendrive: copy the file into your home and run `doas golem-key restore ~/golem-update-key.BACKUP` (it asks the key's password).

## Saves
SPELL > Saves (or `doas save make NAME`). A save holds the whole system and your files, kept in your data room.
- Make one before anything big (a mod, an update, a big change).
- Load one: SPELL > Saves > Load NAME. GOLEM2.0 restarts into it. Your files come back as they were. The truth log and the Lantern's records stay as they are now: nothing is rolled back there.
- Saves live on the same pendrive. They protect you from mistakes, not from losing the pendrive.

## Your files, somewhere else
A pendrive can be lost or break. Keep a copy elsewhere:
- **The cloud** (usually the Asus): `doas asus on` syncs the folders you chose, directly between your laptops.
- **GOLEMBOX**: `doas box open`, copy into ~/GOLEMBOX, then `doas box close`. Windows can read them.
- **A second USB stick**: plug it in, say yes to it (WEAVE > Lantern, USB waiting), `doas stick open`, copy into ~/STICK, then `doas stick close`.

## Echos
ECHO > Saves and carry: save an Echo (a snapshot), or carry it to the Asus. A brain is a big file: keep your brain files on the Asus or a USB stick.

## Everything back on a new pendrive
1. Flash the new pendrive ([Flashing guide](flashing.md)).
2. First start, then your own password ([First day](first-day.md)).
3. Bring back your update key (above).
4. Copy your files back (from the Asus, GOLEMBOX or a USB stick).
5. Your settings: copy `/etc/golem/settings.conf` from the old pendrive if you have it (as admin), or set them again.
