# Learning corner
Where am I: GOLEM2.0's guides > Learning corner. Back: [Start here](start.md). Words: [Glossary](glossary.md).
Just enough to understand GOLEM2.0 and change it, taught with its own code. Each lesson ends with something to try. Try anything risky in the **practice room** (on the Asus: `doas practice start`), a whole copy of GOLEM2.0 you can break; `doas practice reset` makes it new.

## Contents
- [1. Linux in ten minutes](#1-linux-in-ten-minutes)
- [2. How GOLEM2.0 starts](#2-how-golem20-starts)
- [3. The shell](#3-the-shell)
- [4. C](#4-c)
- [5. Networking](#5-networking)
- [6. Git](#6-git)
- [Offline help pages](#offline-help-pages)

## 1. Linux in ten minutes
- **Everything is a file.** Your files, but also devices (/dev), the kernel's knobs (/sys, /proc). Example: `cat /sys/class/power_supply/BAT*/capacity` is your battery's charge.
- **The kernel** talks to the hardware; everything else is programs.
- **Users**: you are lilgolemwitch; admin (root) can change the system. `doas` makes one command admin.
- **Folders that matter**: /usr (the programs, locked), /etc (settings), /home (your files), /run (things that live only until restart).
Try: `ls /sys/class/net` (your network cards), `cat /proc/meminfo | head` (memory).

## 2. How GOLEM2.0 starts
1. The laptop's firmware (UEFI) starts GRUB from the start room (recipe/files/grub.cfg).
2. GRUB loads the kernel and the starter pack (initramfs) of room A or B.
3. The starter pack asks your password and opens the locked system room.
4. The kernel runs init, which follows /etc/inittab (recipe/files/inittab): first the start script (recipe/files/start).
5. The start script opens the data room, checks every system file (the Mask), makes the Lantern dark, then the login appears.
Try: `cat /proc/cmdline` (what GRUB told the kernel); read recipe/files/start from the top: every step has a comment.

## 3. The shell
The shell reads what you type and runs programs. GOLEM2.0's own tools are shell scripts you can read.
- `echo hello`, `ls -l`, `cd /etc/golem`, `cat settings.conf`.
- Pipes: `ls /usr/bin | wc -l` counts programs.
- Variables: `name=world; echo "hello $name"`.
- A script is a file of commands: write one in GADA, Ctrl+S, F5.
Read: recipe/tools/box (a short one), then recipe/tools/wifi.
Try: write a script that prints the battery's charge and the time.

## 4. C
GOLEM2.0's fast parts are C: FATE (recipe/panel/panel.c), the keys' helper (recipe/panel/golem-input.c), the Mask's law (recipe/mask/law.c).
- A C program is compiled into a program: in GADA, a `.c` file with F5 is built and run in the Private room.
- Start small: `#include <stdio.h>` then `int main(void) { printf("hi\n"); return 0; }`.
Read: the function `fn_key` in recipe/panel/golem-input.c (how the Fn keys change the screen light).
Try: a program that reads /sys/class/backlight/*/brightness and prints it.

## 5. Networking
- An **address** (IP) is where a computer is; a **name** (github.com) is looked up into an address (DNS).
- The Lantern does every lookup itself and only lets you reach addresses it looked up.
- A **firewall** decides which packets may go: GOLEM2.0's is nftables (the rules function in recipe/tools/lantern).
Try (Lantern lit): `doas lantern live`, then open a site and look again. Read the rules: `doas nft list table inet lantern`.

## 6. Git
Git keeps every version of a folder, with who changed what and why.
- `git log` (history), `git diff` (what changed), `git commit` (save a version).
- GADA's sidebar has GIT.
Try: in the practice room, `git init` a folder, change a file, commit, look at `git log`.

## Offline help pages
- `guide find WORDS` searches every guide and Info page.
- Most commands explain themselves: run them with no words, or read their first lines (for example `sed -n 1,20p /usr/local/bin/lantern`).
- The terminal's X explains a failed command in plain words.
