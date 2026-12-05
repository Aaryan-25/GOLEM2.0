# Error book
Where am I: GOLEM2.0's guides > Error book. Back: [Start here](start.md). Words: [Glossary](glossary.md).
Every message GOLEM2.0 shows that asks something of you, what it means, and what to do. Search it: `guide find WORDS`.

## Contents
- [At the start](#at-the-start)
- [Red alerts](#red-alerts)
- [The Mask](#the-mask)
- [The Lantern, Wi-Fi, Bluetooth](#the-lantern-wi-fi-bluetooth)
- [Updates, saves, passwords](#updates-saves-passwords)
- [Echo, the Lab, cages, the practice room](#echo-the-lab-cages-the-practice-room)
- [Settings and mods](#settings-and-mods)

## At the start
| Message | What it means | What to do |
|---|---|---|
| your password: | The rooms are locked; the start needs your password. | Type it. |
| wrong password | Not your password. | Check Caps Lock; try again. Forgotten: the [Rescue guide](rescue.md). |
| The last start didn't finish: pick a room (or wait). | The previous start stopped halfway. | Wait (same room) or pick the other room. |
| GOLEM2.0: first start: locking your system room with the first password, arise | The very first start locks your system room. | Wait a minute or two; nothing to type. From the next start, type `arise` until you change it. |
| GOLEM2.0: locking failed: this start goes on unlocked | The first start couldn't lock your system room (a damaged pendrive or a cut-off first start). | Restart: it tries again. If it keeps failing, flash the pendrive again ([Flashing guide](flashing.md)) or see the [Rescue guide](rescue.md). |
| GOLEM2.0: getting your pendrive ready (first start only) | The very first start is setting up GOLEMBOX and your data room. | Wait a minute or two. |
| GOLEM2.0: the last first start was cut off; going on from where it stopped. | The power went during the first start. | Nothing: it goes on. |
| GOLEM2.0: the data room couldn't be opened; nothing you save now is kept | Your files' room didn't open; /home is in memory only. | The [Rescue guide](rescue.md), "The data room won't open". |
| The start check couldn't run | The list of fingerprints for this room is missing. | Don't trust this start; start the other room; send a report. |
| System files changed without an update, in both rooms | Someone or something changed GOLEM2.0's files. | Don't type secrets; read the truth log; send a report. |

## Red alerts
Press Space three times to dismiss one.
| Alert | What it means | What to do |
|---|---|---|
| A USB device is waiting for your yes | A new USB device arrived and is kept off. | WEAVE > Lantern, the "USB waiting" row: let it in, or not. |
| Panic: the Lantern is dark and every USB device is cut | The panic key (Ctrl+Alt+Esc) was pressed. | Light the Lantern again when you're ready. |
| Stopped: X isn't on the map | A new program tried to run. | MIMIC > The map: give it a room. |
| Stopped: X runs only in the private room | A Private program was started outside its room. | `doas mask run X`. |
| X is changing many of your files fast: paused | Something rewrote many files quickly (ransomware?). | SPELL > Running: go on if it's yours, else end it. |
| X scrambled N of your files slowly (ransomware?): paused | Something replaced your files with random-looking data. | End it (SPELL > Running), then load a save. |
| Stopped: something tried to start a program through the loader | A trick to skip the map. | Read the truth log; end what did it. |
| Stopped: a script piped into a shell isn't on the map | `... | sh` with unknown text. | Save it to a file, read it, then `sh FILE`. |
| The map's guard was stuck and was restarted | The Mask didn't answer for a while and was restarted. | Nothing; read the truth log if it happens often. |
| Memory was almost gone: X was stopped | The memory guard stopped the greediest program to keep you from a freeze. | Close something heavy. |
| The start changed (boot menu, kernel or starter pack) without an update | The security chip's record of the start differs. | The [Rescue guide](rescue.md), "The security chip complains". |
| GUARDED FILE CHANGED: X | A file that decides who may do what was changed by a script. | If you didn't do it: read the truth log, send a report. |

## The Mask
| Message | What it means | What to do |
|---|---|---|
| Permission denied (running ./FILE) | Your home can't run programs by itself. | A script: `sh FILE`; a program: `try FILE`. |
| the Mask stopped FILE: not on the map (it asks you its room) | A script given to sh, bash or awk isn't on the map. | MIMIC > The map. |
| the Mask skipped FILE: not on the map | A start file of a shell wasn't on the map, so it was skipped (you can still log in). | MIMIC > The map. |
| isn't on the map: mask map FILE trusted/online/private/cage/block | `mask run` was asked to run an unknown file. | Give it a room. |
| FILE lives in a cage: cage put CAGE FILE | Its room is Cage. | Run it in a cage. |
| FILE is blocked. | You blocked it. | Map it again if you changed your mind. |

## The Lantern, Wi-Fi, Bluetooth
| Message | What it means | What to do |
|---|---|---|
| The Lantern is dark. Light it first. | You're offline on purpose. | WEAVE > Lantern, Enter on "The Lantern" (it turns lit). |
| Could not resolve host | Offline, or the site is blocked. | Light the Lantern; check WEAVE > Lantern's blocked sites. |
| Don't put the password on the command line | It would stay in the terminal's history. | `doas wifi "Name"` and type it when asked. |
| Couldn't join. Check the name and password. | Wi-Fi refused. | Check the password; move closer. |
| No Wi-Fi card found | No driver for it. | WEAVE > Drivers; the phone key instead. |
| Airplane mode is on (the Fn key): every radio is off. | You pressed the airplane key. | Press it again. |
| No Bluetooth radio found on this laptop | None, or its driver is missing. | WEAVE > Drivers. |
| Bluetooth is off. Turn it on first | Bluetooth is off at every start. | WEAVE > Bluetooth, or `doas bt on`. |
| Pairing didn't work | The device wasn't in pairing mode, or the code wasn't typed. | Hold its pairing button, try again. |

## Updates, saves, passwords
| Message | What it means | What to do |
|---|---|---|
| update from takes a folder, not an address | An address was given to `update from`. | Put the files in GOLEMBOX/update (or a USB stick) and run `doas update`, or download the newest tested version with `doas update online`. |
| Update stopped: the Lantern is dark | `doas update online` needs the internet. | Light the Lantern first (WEAVE > Lantern, or `doas lantern lit`), then join Wi-Fi, then ask again. |
| Update stopped: couldn't download | The internet or GitHub couldn't be reached. | Check Wi-Fi in `lantern live`, then try again; nothing was changed. |
| no update files in FOLDER | Nothing to install there. | Put system.img.xz, system.img.sha256, its .sig, version.txt, changes.txt there. |
| updates are accepted only if signed with your own key | You have no update key yet. | `doas golem-key new`. |
| NOT signed by my key | The signature isn't yours. | Don't install it. |
| That's not your current password. Nothing changed. | golem-passwd: wrong old password. | Try again. |
| The lock changed, but the login didn't: run this again. | Halfway through a password change. | Run `doas golem-passwd` again. |
| Not enough space | The pendrive is full. | SPELL > Storage > Clean up; delete old saves. |

## Echo, the Lab, cages, the practice room
| Message | What it means | What to do |
|---|---|---|
| Echos are stopped (STOP) | The STOP key (Ctrl+Alt+End) was pressed. | `doas echoes go`. |
| Echo's engine isn't installed yet: echoes install | The engine isn't installed. | ECHO > Chat > Install Echo's engine (from GOLEMBOX/packs). |
| The practice room needs N MB for itself | This laptop has too little memory. | Use it on the Asus. |
| There's no copy of GOLEM2.0 in GOLEMBOX yet | The first start hasn't prepared it. | Start once from the boot menu. |
| It's already running. | That cage or the practice room is open. | Use it, or switch it off inside. |

## Settings and mods
| Message | What it means | What to do |
|---|---|---|
| must stay from A to B | The value is outside its safe range. | Pick a value in the range. |
| Refused: MOD can't change lantern_... | Mods can't change the guards. | That's on purpose. |
| Clash: SETTING | Two mods change the same setting. | The later one in the load order wins; change the order. |
