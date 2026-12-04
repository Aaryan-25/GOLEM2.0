# Rescue guide
Where am I: GOLEM2.0's guides > Rescue guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).
This guide is also in GOLEMBOX/guides on the pendrive, so you can read it from Windows or a phone when GOLEM2.0 won't start.

## Contents
- [Getting to the boot menu (Esc)](#getting-to-the-boot-menu-esc)
- [It won't start](#it-wont-start)
- [It asks for the BitLocker key (Windows)](#it-asks-for-the-bitlocker-key-windows)
- [My password isn't accepted](#my-password-isnt-accepted)
- [The data room won't open](#the-data-room-wont-open)
- [No keyboard, no touchpad](#no-keyboard-no-touchpad)
- [No Wi-Fi, no internet](#no-wi-fi-no-internet)
- [The Mask stopped something important](#the-mask-stopped-something-important)
- [Something is stuck](#something-is-stuck)
- [An update went wrong](#an-update-went-wrong)
- [The security chip complains](#the-security-chip-complains)
- [A Red alert I don't understand](#a-red-alert-i-dont-understand)
- [Starting over](#starting-over)

## Getting to the boot menu (Esc)
GOLEM2.0's boot menu is hidden: it starts at once. The menu lets you pick room A, room B, or safe mode.
- **Dell**: press F12 at power-on, choose the pendrive, then **hold Esc**.
- **Asus (the Esc trick)**: press **Esc again and again** from the moment you switch on: Asus's own boot menu opens. Choose the pendrive, then **hold Esc** again for GOLEM2.0's menu.
- After a start that didn't finish, the menu shows by itself for 10 seconds.

## It won't start
1. Switch off (hold the power button 10 seconds), then on again. A cut-off start is safe to repeat.
2. Still nothing: open the boot menu (above) and pick **the other room** (if you were on A, pick B). The other room holds the version before.
3. Still nothing: pick **safe mode** for that room. It starts with every mod off. If that works, a mod was the problem: MIMIC > Mods, switch it off.
4. The pendrive isn't in the laptop's boot list: is Secure Boot off ([Flashing guide](flashing.md), step 5)? Try another USB port.

## It asks for the BitLocker key (Windows)
That's Windows, not GOLEM2.0: it noticed the BIOS changed. Type the 48-digit recovery key you saved before ([Flashing guide](flashing.md), step 4). Lost it? Open https://account.microsoft.com/devices/recoverykey on your phone (if you sign in to Windows with a Microsoft account).

## My password isn't accepted
- Check Caps Lock, and that you're typing on the keyboard you set the password with.
- Did you change it recently? Use the new one. The start, the login, doas and the lock screen all use the same password.
- **A forgotten password can't be recovered by anyone.** That is what the lock is for. Your files can only come back from a backup you made yourself ([Backup and restore](backup.md)).

## The data room won't open
GOLEM2.0 then keeps /home in memory only and shows a Red alert: nothing you save is kept. Your files aren't lost.
1. Restart once. If the alert comes again:
2. The data room also opens with **your password alone** (its second key). In a terminal: `doas cryptsetup luksAddKey /run/golem/rooms/data /etc/golem/rooms.key` and type your password when it asks for a passphrase. That gives the room its room key again; restart, and it opens by itself. (To only copy your files off first: `doas cryptsetup open /run/golem/rooms/data golem-data`, then `doas mount /dev/mapper/golem-data /mnt`.)
3. Its lock header may be damaged. Copies are kept outside the system rooms: in the start room (`golem/data-room-header.img`) and in GOLEMBOX (`rescue/data-room-header.img`). Restore one: `doas box open`, then `doas cryptsetup luksHeaderRestore /run/golem/rooms/data --header-backup-file ~/GOLEMBOX/rescue/data-room-header.img` (it asks you to type YES in capitals), then `doas box close` and restart. (The copy is useless without your password.)
4. Still not: ask for help with a report (SPELL > Send to Claude) before trying anything else. Don't format anything.

## No keyboard, no touchpad
- The laptop's own keyboard and touchpad are never cut by GOLEM2.0, not even by the panic key.
- A USB keyboard or mouse plugged in after the start waits for your yes: use the built-in keyboard, WEAVE > Lantern, the "USB waiting" row.
- A Bluetooth one: Bluetooth is off at every start: WEAVE > Bluetooth.
- The touchpad does nothing: WEAVE > Keyboard and touchpad, it may be switched off.

## No Wi-Fi, no internet
1. The Lantern is dark at every start: WEAVE > Lantern, Enter on "The Lantern" (it turns lit).
2. WEAVE > Wi-Fi > Scan, pick the network, type the password.
3. "Airplane mode is on": press the airplane Fn key.
4. "No Wi-Fi card found": WEAVE > Drivers. Use the phone key (WEAVE > Phone key, USB tethering) instead.
5. A site works by name but not by its number: that's on purpose ("no lookup, no connection", the [Security guide](security.md)).

## The Mask stopped something important
- A Red alert said "isn't on the map": MIMIC > The map, give it a room (Enter takes the suggested one).
- One of GOLEM2.0's own parts was stopped: that shouldn't happen; SPELL > Truth log says what and why. Send a report.
- A script of yours: run it with `sh FILE`; a program of yours: `try FILE` (your home can't run programs by itself).
- A program was paused for changing many files: SPELL > Running: let it go on, or end it.

## Something is stuck
- Press **Ctrl+Alt+Backspace** (the rescue key): every heavy job stops and a stuck screen is ended. It works even when the screen is stuck.
- Then SPELL > Running to see what's left.
- Nothing answers at all: hold the power button 10 seconds. Saves and your files are safe.

## An update went wrong
An update goes into the room you're not using, so your working room is untouched.
1. Restart. If the new room doesn't start, the boot menu shows by itself: pick the other room.
2. Or open the boot menu (Esc) and pick the other room yourself.

## The security chip complains
A Red alert says "The start changed (boot menu, kernel or starter pack) without an update".
- If you didn't change anything: something did. Don't type secrets. Start the other room, read SPELL > Truth log, send a report.
- If you changed the BIOS (for example a BIOS update) or turned the chip off and on: run `doas mask start-chain learn` once to accept the new start.
- No security chip at all: GOLEM2.0 still starts (the start check of every file still runs).

## A Red alert I don't understand
Press Space three times to dismiss it. Then look it up in the [Error book](errors.md), or SPELL > Truth log for the full line.

## Starting over
Only if nothing else works, and only if you have a backup of what matters ([Backup and restore](backup.md)): flash the pendrive again ([Flashing guide](flashing.md)). **That erases everything on it.**
