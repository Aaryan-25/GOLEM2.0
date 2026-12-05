# Truth-log book
Where am I: GOLEM2.0's guides > Truth-log book. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [What the truth log is](#what-the-truth-log-is)
- [Reading a line](#reading-a-line)
- [Checking the chain](#checking-the-chain)
- [The lines, by who writes them](#the-lines-by-who-writes-them)

## What the truth log is
One file, /home/.mask/truth.log, kept forever: everything the Mask, the Lantern, updates, saves and the guards saw. Read it on SPELL > Truth log, or `doas mask truth 50` (the newest 50 lines).
It's never rolled back: not by loading a save, not by an update.

## Reading a line
`2026-12-05 10:31:02 | lantern | lit | prev=3f9a...`
- When it happened.
- Who wrote it (lantern, mask, update, save, setting, key, cage, practice, echo...).
- What happened, in plain words.
- `prev=`: the fingerprint of the line before. That's the chain. Lines are written one at a time, so two written at once can't break it.

## Checking the chain
SPELL > Truth log > Check the chain (or `doas mask verify`). "The truth log is whole: N lines, none changed or removed." Any changed or missing line breaks the chain at that point, and the check says where.

## The lines, by who writes them
**mask** (the Mask)
- `start check: ...`: every system file matched its fingerprint at the start (or which didn't).
- `START CHECK COULDN'T RUN`: the start room's list of fingerprints for this room was missing (a Red alert too).
- `start chain learned` / `START CHAIN CHANGED`: the security chip's record of the start.
- `NOT ON THE MAP, stopped: FILE (fingerprint ...; suggested room: ...)`: something new tried to run.
- `ON THE MAP BY ITSELF (you made it): FILE -> Trusted`: a file you saved in GADA's editor, or your settings.
- `STOPPED OUTSIDE ITS ROOM`, `STOPPED (it lives in a cage)`, `BLOCKED`: the map law at work.
- `STOPPED: the program loader started by itself`: a trick to skip the map.
- `STOPPED: a script piped into a shell`: `... | sh` with text not on the map.
- `TOO SLOW TO CHECK ...`: a check ran past mask_check_ms; the map's last answer for that file was followed.
- `PAUSED NAME (pid N, ...): more than N files in N s`: the fast ransomware stop.
- `PAUSED NAME (...): scrambled N of my files ...`: the slow ransomware stop.
- `GUARDED FILE CHANGED: FILE by PROGRAM`: a file deciding who may do what was changed by a script.
- `resumed by ...`, `ended by ...`: your answer to a pause.
- `mapped: FILE -> ROOM (fingerprint ...)`, `try: FILE in the ROOM room (by ...)`: your map answers and tries.

**lantern** (the Lantern)
- `lit`, `dark`, `PANIC: dark, USB cut, Bluetooth off`.
- `USB waiting: NAME`, `USB let in: NAME`, `USB kept out: NAME`, `USB built-in keyboard or touchpad back`.
- `VPN on: NAME`, `VPN off: NAME`.
- `Bluetooth: on ...`, `off`, `pairing with NAME (ADDRESS, KIND): you said yes`, `paired`, `refused`, `failed`, `forgot`.

**update**, **save**, **key**, **setting**
- `accepted: signed by my key (...)`, refusals.
- `loaded the save "NAME": my files are as they were then; this truth log kept everything since`.
- `signed ...` (your update key was used).
- `SETTING=VALUE`, `SETTING back to its start` (written by **setting**).

**The guard** (written as mask lines)
- `memory almost gone (...): stopped NAME so nothing freezes`.
- `the rescue key: every heavy job stopped ...`.
- `the map's guard (mask-law) gave no sign of life for N s: restarted so nothing freezes`.

**cage**, **practice**, **echo**
- Cages made, started (internet on or off), reset, removed; the practice room made, started, removed.
- Echo: every answer (which brain), permissions, feeding, remembered lines, extension uses.
