# Porting guide
Where am I: GOLEM2.0's guides > Porting guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [Will it start on another laptop?](#will-it-start-on-another-laptop)
- [Checking a new laptop](#checking-a-new-laptop)
- [Adding a laptop card](#adding-a-laptop-card)
- [What can't move](#what-cant-move)

## Will it start on another laptop?
Usually: any x86-64 laptop with UEFI, Secure Boot off and a USB port. GOLEM2.0 carries the drivers for most PCs: graphics (Intel, AMD, NVIDIA's open driver), Wi-Fi (Intel, Realtek, and the Dell's and Asus's Qualcomm and MediaTek; the firmware for other cards, such as Marvell, Broadcom and newer Qualcomm and MediaTek, comes with `doas laptop find` over a cable or your phone), wired internet, Bluetooth, sound, USB keyboards, mice and storage. Once it starts well, you can install it onto that PC (SPELL > Install onto this PC). It won't start on Apple-chip Macs. The Golem Key app is the other way: GOLEM2.0 inside that laptop's Windows, no restart ([Golem Key guide](golem-key.md)).

## Checking a new laptop
1. Start from the pendrive (its boot menu key: often F12, F11, F8 or Esc).
2. `laptop` says which laptop it thinks this is (or "another laptop").
3. WEAVE > Drivers lists every part and whether its driver loaded.
4. `doas report parts` sends the list of parts to your own GitHub, only if you want help with it.

## Adding a laptop card
A laptop card (recipe/laptops/NAME.txt) says what a laptop needs: how to recognise it, its drivers and firmware. The cook stops if anything a card names is missing, so every card's laptop just works.
1. Copy recipe/laptops/dell-latitude-3180.txt to a new name.
2. Change its `name:`, its `match:` line (how it's recognised: the maker and model the laptop reports) and its `driver:` and `firmware:` lines. WEAVE > Drivers on that laptop shows what it needs.
3. Cook, test and bring the new version in ([Developer guide](developer.md)).

## What can't move
- A missing driver: `doas laptop find` (the Lantern lit) loads it if the pendrive carries it, and downloads missing firmware after your yes. A driver the pendrive doesn't carry needs a new version: send the part list (`doas report parts`).
- NVIDIA graphics: the open driver is carried, but not NVIDIA's own firmware (too big), so newer NVIDIA cards may not show the panels. A laptop with Intel graphics beside the NVIDIA card (like the Asus) uses the Intel graphics.
- AMD and NVIDIA graphics are drawn by the processor (no 3D acceleration in this version): fine for the panels and GADA.
