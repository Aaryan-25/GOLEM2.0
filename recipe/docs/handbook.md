# Handbook
Where am I: GOLEM2.0's guides > Handbook. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [The screens](#the-screens)
- [The Lantern every day](#the-lantern-every-day)
- [The Mask every day](#the-mask-every-day)
- [Running things: your files, downloads, scripts](#running-things-your-files-downloads-scripts)
- [Saves and updates](#saves-and-updates)
- [Bluetooth, sound, screen, battery](#bluetooth-sound-screen-battery)
- [Mods and extensions](#mods-and-extensions)
- [Echo and the Lab](#echo-and-the-lab)
- [The Asus as your own cloud](#the-asus-as-your-own-cloud)
- [Installing onto a PC](#installing-onto-a-pc)

## The screens
- **The Start panel** opens after login: CONTINUE (back to where you were), GADA (editor and terminal), ECHO (your AIs), FATE (the Control Panel), MEMORIES, SLUMBER (sleep, restart, switch off). No password needed.
- **FATE** (the Control Panel) asks your password, because it can change the system. Its tabs: SPELL (the system), WEAVE (the laptop and the outside), MIMIC (the look, the map, mods), TRUE NAME (settings, extensions, about, keys).
- **Text screens**: Ctrl+Alt+F1 to Ctrl+Alt+F6 (Alt+F1 to Alt+F6 also work on a text screen). The first is where you started; the others each ask your password. Ctrl+Alt+T opens the terminal full screen.
- Every page has an Info (press I): simple first, Tab for the deep layer.

## The Lantern every day
The Lantern is the door to the outside. It's dark at every start.
- Going online: WEAVE > Lantern, Enter on "The Lantern" (it turns lit). Going offline: Enter on "The Lantern" again (it turns dark).
- A USB stick or keyboard you plug in waits for your yes: a Red alert asks; WEAVE > Lantern, the "USB waiting" row lets it in (once, or every time).
- Panic: **Ctrl+Alt+Esc** goes dark at once, cuts every USB device (never the laptop's own keyboard and touchpad) and switches Bluetooth off.
- Trackers and adverts answer "nowhere" (the blocklist). Block a site yourself on the same page.
- WEAVE > Live connections shows every connection: site, company, country, program, how much.
- A VPN: WEAVE > Lantern > Add a VPN, with its file (WireGuard .conf or OpenVPN .ovpn). While it's on, nothing goes around it, not even your own network (a printer or the Asus at home is reached through the VPN, or not at all).

## The Mask every day
The Mask watches everything; the map is the law: nothing runs that isn't on the map.
- Something new wants to run: it's stopped and a Red alert asks. MIMIC > The map: Enter gives it the suggested room.
- The rooms: **Trusted** (anywhere, your files), **Online** (the internet, its own folder), **Private** (no internet, its own folder), **Cage** (a whole pretend computer), **Block** (never).
- SPELL > Truth log: everything it saw, in a chain nobody can change unseen.
- A program changing many of your files (fast, or slowly scrambling them) is paused: SPELL > Running lets it go on or ends it.

## Running things: your files, downloads, scripts
- A script you wrote in GADA's editor is yours (Trusted by itself): F5 runs it. From a terminal: `sh FILE`.
- Your home can't run programs by itself (that closes tricks). Your own programs run through a room: `try FILE` (asks which room) or `doas mask run FILE` (the room on the map). GADA's F5 does this for C programs.
- A download or something pasted from the internet: `try FILE` and choose Private (or a Cage for anything you don't trust at all). GADA: Shift+F5.
- Piping a script into a shell (`curl ... | sh`) is stopped unless that exact text is on the map: save it to a file, read it, then `sh FILE`.

## Saves and updates
- **Saves** (SPELL > Saves): the whole system and your files, kept in your data room. Make one before anything big. Loading one restarts into it. The truth log is never rolled back.
- **Updates** (SPELL > Update): only a version you bring (GOLEMBOX/update or a USB stick), signed with your own key. It goes into the other room; your room stays as it is. GOLEM2.0 never fetches updates.

## Bluetooth, sound, screen, battery
- Bluetooth is off at every start. WEAVE > Bluetooth: on, Scan, Pair (type yes). Headphones: "Sound to" them.
- The Fn keys work everywhere: screen light, sound, airplane mode (every radio that is on goes off; pressing it again brings back only those, so Bluetooth stays off if it was off).
- WEAVE > Battery: stop charging at 80% to keep the battery healthy. On the Asus the NVIDIA card sleeps when unused.

## Mods and extensions
- A mod changes GOLEM2.0 like a game mod (look, pages, settings). Drop its folder in ~/mods, then MIMIC > Mods.
- An extension adds a tool to Echo, GADA, the terminal or the panels. TRUE NAME > Extensions.
- Both stay inside rooms and can never touch the guards. Read the [Extensions and mods](extensions-and-mods.md) guide before switching one on.

## Echo and the Lab
Your own AIs, offline. See the [Echo and Lab guide](echo-and-lab.md).

## The Asus as your own cloud
The Asus keeps the big things. `asus join ADDRESS KEY` once (your own Headscale), then `asus on`: folders you chose sync every asus_sync_minutes, directly (relays are off for good). `asus off` stops the tunnel and all its helpers until the next `asus on`. Tailscale's own servers are never reached, and it never asks your home router to open ports.

## Installing onto a PC
GOLEM2.0 can live on a PC's own disk instead of the pendrive: faster, and no pendrive needed to start.
1. Make a save first, and copy anything you need off that PC: **the whole disk is erased, Windows too.**
2. Start GOLEM2.0 from the pendrive on that PC. Check WEAVE > Drivers: its parts should have drivers.
3. FATE (your password) > SPELL > **Install onto this PC**, or `doas golem-install disks` then `doas golem-install to /dev/DISK ERASE`.
4. Choose the PC's disk and type **ERASE** in capitals. Wait until it says it's done (several minutes).
5. Switch off, unplug the pendrive, switch on. If the PC says there's no system, open its boot menu (F12 on the Dell, Esc on the Asus) and choose its own disk.
Your password, settings and files come along. Updates work the same way. Keep the pendrive: it's your rescue, it installs onto other PCs, and it carries GOLEMBOX (the Golem Key app and the packs).
