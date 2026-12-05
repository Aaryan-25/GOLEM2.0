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
- **The Start panel** opens after login: CONTINUE (back to where you were), GADA (editor and terminal), ECHO (your AIs), FATE (the Control Panel), MEMORIES (your saves), SLUMBER (sleep, restart, switch off). No password needed.
- **FATE** (the Control Panel) asks your password, because it can change the system. Its tabs: SPELL (the system), WEAVE (the laptop and the outside), MIMIC (the look, the map, mods), TRUE NAME (settings, extensions, about, keys).
- **Text screens**: Ctrl+Alt+F1 to Ctrl+Alt+F6 (Alt+F1 to Alt+F6 also work on a text screen). The first is where you started; the others each ask your password. Ctrl+Alt+T opens the terminal full screen.
- Every page has an Info (press I): simple first, Tab for the deep layer.

## The Lantern every day
The Lantern is the door to the outside. It's dark at every start.
- Going online: WEAVE > Lantern, Enter on "The Lantern" (it turns lit). Going offline: Enter on "The Lantern" again (it turns dark).
- A USB stick or keyboard you plug in waits for your yes: a Red alert asks; WEAVE > Lantern, the "USB waiting" row lets it in (once, or every time). A stick then opens as a folder: `doas stick open` (it appears as ~/STICK), and `doas stick close` before you pull it out.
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
- **Updates** (SPELL > Update): a version you bring (GOLEMBOX/update or a USB stick), or, when you ask, the newest tested one downloaded through the Lantern: light it, then `doas update online`. It shows what changed, asks before the big download, and installs only after your update key's password. It goes into the other room; your room stays as it is. GOLEM2.0 never looks for updates by itself.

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
One of your laptops keeps the big things (Echo's brains, the Lab, your synced folders) and the others reach it through a private tunnel. It's your own: the tunnel's "phone book" (Headscale) runs on your cloud laptop, never on a company's server.

Everything below is also on **WEAVE > Cloud** (buttons instead of commands).

**Choosing who is the cloud.** Any laptop running GOLEM2.0 can be it: the one where you choose WEAVE > Cloud > Make this laptop the cloud (or type `doas asus serve`). Usually the Asus (more memory, the bigger disk), but it's your choice. Only one laptop is the cloud at a time.

**Setting it up once.**
1. On the cloud laptop: WEAVE > Lantern (lit), then `doas asus serve`. The first time it downloads Headscale (fingerprint-checked). It prints its address (like `http://192.168.1.20:8080`) and a **join key** (valid 24 hours; `doas asus key` makes a new one).
2. On each other laptop: light the Lantern, then `doas asus join ADDRESS KEY` with that address and key. It's now in your tunnel.
3. Choose what syncs, on each laptop: `doas asus folder add docs` (any folder inside your home). `asus` shows the folders and the last sync.

**Every day.**
- On the cloud laptop, the cloud starts by itself each time you light the Lantern (Wi-Fi on). The Lantern still starts dark, so nothing connects until you light it. To stop that: setting `cloud_autostart` off; to stop being the cloud for good: WEAVE > Cloud > Stop being the cloud (or `doas asus unserve`; its files stay).
- On the other laptops: `doas asus on`. The chosen folders sync every asus_sync_minutes (5 at first) while the Lantern is lit; `doas asus sync` syncs now. Both ways, the newer file wins, nothing is deleted.
- `doas asus off` stops the tunnel and all its helpers.

**Changing who is the cloud.** Run `doas asus unserve` on the old one and `doas asus serve` on the new cloud laptop, then `doas asus join NEW-ADDRESS KEY` on the others. The files already synced stay on each laptop.

**Limits.** Relays are off for good, so laptops reach the cloud directly: at home on the same Wi-Fi this always works; away from home (mobile data, another network) the direct way may not get through. The cloud laptop must be on and running GOLEM2.0.

## Installing onto a PC
GOLEM2.0 can live on a PC's own disk instead of the pendrive: faster, and no pendrive needed to start.
1. Make a save first, and copy anything you need off that PC: **the whole disk is erased, Windows too.**
2. Start GOLEM2.0 from the pendrive on that PC. Check WEAVE > Drivers: its parts should have drivers. If something is missing, light the Lantern and choose Find and get what's missing (or `doas laptop find`): it loads drivers the pendrive carries and downloads missing firmware from Linux's own collection, after your yes. The installer checks the parts by itself too.
3. FATE (your password) > SPELL > **Install onto this PC**, or `doas golem-install disks` then `doas golem-install to /dev/DISK ERASE`.
4. Choose the PC's disk and type **ERASE** in capitals. Wait until it says it's done (several minutes).
5. Switch off, unplug the pendrive, switch on. If the PC says there's no system, open its boot menu (F12 on the Dell, Esc on the Asus) and choose its own disk.
Your password, settings and files come along. Updates work the same way. Keep the pendrive: it's your rescue, it installs onto other PCs, and it carries GOLEMBOX (the Golem Key app and the packs).
