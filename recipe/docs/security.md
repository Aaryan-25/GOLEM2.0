# Security guide
Where am I: GOLEM2.0's guides > Security guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [In one paragraph](#in-one-paragraph)
- [What GOLEM2.0 protects you from](#what-golem20-protects-you-from)
- [What it does NOT protect you from](#what-it-does-not-protect-you-from)
- [How the pieces fit together](#how-the-pieces-fit-together)
- [Extensions and mods](#extensions-and-mods)
- [Checking one before switching it on](#checking-one-before-switching-it-on)
- [If one misbehaves](#if-one-misbehaves)

## In one paragraph
Everything is locked with your password. Nothing goes online until you light the Lantern, and nothing new plugs in without your yes. Nothing runs unless it's on the map, and what runs stays in its room. Everything that happens is written in a truth log nobody can change unseen. The system itself can only change through an update signed with your own key.

## What GOLEM2.0 protects you from
- **A lost or stolen pendrive**: every room but GOLEMBOX is encrypted (LUKS2, argon2id). Without your password it's noise.
- **Programs you didn't choose**: anything not on the map is stopped and asked about. Downloads and USB files are suggested a Cage.
- **A program you're not sure of**: Private (no internet, none of your files), Online (only the internet), Cage (a whole pretend computer).
- **Ransomware**: a program rewriting many files fast, or scrambling them slowly, is paused. Saves bring your files back.
- **Tricks around the map**: the loader started by itself, a library slipped in (LD_PRELOAD), a private drive made with unshare, a look-alike system path, a script piped into a shell. All are stopped and logged.
- **Spying through the network**: dark at start; lookups only through the Lantern; hidden lookup servers and addresses nobody looked up can't be reached; trackers answer nowhere; every connection recorded.
- **A malicious USB device** (a stick pretending to be a keyboard): it waits for your yes; the panic key cuts USB at once.
- **A changed system or start**: the start check compares every system file with its fingerprint; the security chip records the start; a change is a Red alert and the other room is used.
- **A fake update**: only versions signed with your own key are accepted.

## What it does NOT protect you from
Said plainly:
- **You saying yes.** If you give a program the Trusted room, it can do anything you can.
- **Someone who knows your password**, or watches you type it.
- **Physical attacks** on a laptop left unlocked, or hardware changed by someone with time and tools.
- **The firmware** (BIOS) and the hardware itself.
- **Websites.** Once you visit a site, what you tell it is up to you.
- **Typed commands.** What you type at a keyboard isn't asked about.
- **A few seconds** when the Mask starts (at every start) or is restarted after being stuck. For its first 3 seconds, a program that started a moment before keeps its loader without being asked. After a restart, programs started while it was stuck weren't checked (the truth log says so).
- **The Windows side** of the Golem Key app: Windows sees GOLEMBOX.
- **The first minutes with the first password.** Until you change `arise`, anyone with the pendrive could open it. GOLEMBOX's copies (the Golem Key app's seed, the data room's header copy) get your new lock when you change it; change it at once.
- **Claude's task** (`doas task`) is a deliberate exception to the map: you read the whole script and type y, and exactly that copy runs, as admin. A copy changed after you read it never runs, and its fingerprint goes in the truth log. Read it all before saying y.
- **Firmware downloaded with `laptop find`** is read by the kernel, not run as a program, so the map doesn't judge it. Its fingerprint is written down when it arrives, and a changed file isn't used at the next start, but there is no known fingerprint to check the first download against: it rests on the secure connection to Linux's collection.
- **`doas update online`**: your key password is your yes to the version you were shown. Whether the file itself is genuine rests on the secure connection to GitHub and the fingerprint file from the same release.
- **A USB keyboard already plugged in at the start** counts as the laptop's own (never cut by the panic key).

## How the pieces fit together
- **The Lantern** is the only door to the outside (internet, USB, Bluetooth). See the [Handbook](handbook.md).
- **The Mask** sees inside: the map law, the watch, the truth log, the start check. Its guards always start: SPELL > Startup can't switch them off.
- **Rooms** keep programs apart (kernel groups and their own view of files and network).
- **Cages** are whole pretend computers for anything dangerous.
- **Encryption** locks the rooms; the data room also opens with your password alone, and its lock header has copies.
- **The security chip** (TPM) records each start.
- **Signed updates** use your own key: GOLEM2.0 never fetches anything by itself, only when you ask (`doas update online`, `doas laptop find`), through the lit Lantern.

## Extensions and mods
- An **extension** runs in a room (Private unless its card asks for another); it sees only what it plugs into. Its suggested commands run only after your y.
- A **mod** changes the look, pages and settings. It can never change the guards: the Lantern, the Mask, rooms, cages, encryption, the start check, the map law, update checks. Every refused change is a truth-log line.
- Neither can change the system files: those change only through a signed update.

## Checking one before switching it on
1. Read its card (card.txt): what it says it changes or plugs into.
2. Read its code. It's plain text: a shell script is short. Anything that downloads or runs other things deserves a second look.
3. Try it in a Cage first (`doas cage new test`, `doas cage put test FILE`, then `doas cage start test`), or switch it on and watch WEAVE > Live connections and SPELL > Truth log.
4. Make a save first.

## If one misbehaves
1. Switch it off (MIMIC > Mods, or TRUE NAME > Extensions).
2. Things still wrong: restart in **safe mode**, every mod off: hold Esc as it starts, then choose "safe mode" in GOLEM2.0's menu.
3. Read SPELL > Truth log for what it did.
4. Load a save from before it.
