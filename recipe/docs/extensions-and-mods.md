# Extensions and mods
Where am I: GOLEM2.0's guides > Extensions and mods. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [The difference](#the-difference)
- [Extensions: the reference](#extensions-the-reference)
- [Writing an extension](#writing-an-extension)
- [Mods: the reference](#mods-the-reference)
- [Making a mod](#making-a-mod)
- [Safety](#safety)

## The difference
- An **extension** adds a tool: a panel in GADA, a page in FATE, a helper for Echo or the terminal.
- A **mod** changes GOLEM2.0 itself: its look, pages, settings, which built-in pages show.
Neither can touch the guards. The [Security guide](security.md) says what they can never do.

## Extensions: the reference
An extension is a folder:
- `card.txt`: `name=`, `does=` (plain words), `plugs=` (echo, gada, terminal, fate, start, and lantern or mask to read only), `touches=` (what it touches, in plain words), `room=` (private, online or trusted; private if not said. Not cage: an extension runs inside GOLEM2.0's pages).
- `run`: its working part (a script or program). It runs in its room.
It talks in short notes, one per line. GOLEM2.0 sends, for example: `hello PLACE`, `open PATH` (then the file as `text` lines), `select`, `save`, `failed` (a terminal command that failed), `key`, `input`, `prompt`, `use`, `page`, `lantern`, `mask`. The extension answers: `show`, `heading`, `code`, `clear`, `picture`, `prompt`, `suggest`, `say`, and ends each answer with `done`. Every note is in the full guide. A `suggest` (a command) runs only after your y.
Switch one on: TRUE NAME > Extensions, or `doas golem-ext on NAME` (your password is the yes). The full guide: `golem-ext guide`.

## Writing an extension
1. `doas golem-ext examples` copies three examples in (a clock, a calculator, a Markdown preview), each off until you switch it on. Their folders are in /usr/local/share/golem/extension-examples.
2. Copy one to a folder of your own (for example ~/my-ext), change its card and its `run`.
3. `doas golem-ext add ~/my-ext`, then switch it on. Its `run` goes on the map in its room.

## Mods: the reference
A mod is a folder:
- `card.txt`: `name=`, `changes=`, `order=` (higher loads later and wins), and info lines.
- `settings.conf`: settings it changes (NAME=VALUE).
- `extensions/`, `look/` (a look pack), `pages.txt` + `page.sh` (its own FATE pages), `hide.txt` (built-in pages it switches off), `INFO.txt`.
Clashes (two mods changing one setting) are listed on MIMIC > Mods.

## Making a mod
1. Make a folder in ~/mods with a card.txt and what it changes.
2. MIMIC > Mods > Add NAME (it comes in off), switch it on, set its load order.
3. Something wrong: switch it off, or start in safe mode: hold Esc as it starts, then choose "safe mode".

## Safety
- Locked, never moddable: the Lantern, the Mask (rooms, cages), encryption, the start check, the map law, update checks. A mod trying is refused and logged.
- Before switching one on: read its card and code, try it in a cage, make a save ([Security guide](security.md)).
