# Golem Key guide
Where am I: GOLEM2.0's guides > Golem Key guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [What it is](#what-it-is)
- [Before the first use](#before-the-first-use)
- [Starting it on a Windows laptop](#starting-it-on-a-windows-laptop)
- [Inside it](#inside-it)
- [Closing it](#closing-it)
- [If something goes wrong](#if-something-goes-wrong)

## What it is
The Golem Key app runs your GOLEM2.0 inside Windows, from the pendrive, on someone else's laptop. Nothing is installed on that laptop and nothing is left behind. It's slower than starting from the pendrive, but needs no restart and no BIOS change.

## Before the first use
Start GOLEM2.0 once from the boot menu (on your own laptop). That first start grows GOLEMBOX and prepares the app: its engine (a small QEMU), and a copy of your system (seed.img) with your password.

## Starting it on a Windows laptop
1. Plug in the pendrive. Windows shows GOLEMBOX.
2. Double-click `GOLEM-KEY.cmd`.
3. If Windows says "Windows protected your PC": More info, Run anyway (it's your own file).
4. It opens full screen and asks your password, like the real start.

## Inside it
- It uses half the laptop's memory (at most 4 GB).
- The internet is off at every start. Light the Lantern first (WEAVE > Lantern), then `doas wifi` (or WEAVE > Wi-Fi) plugs it in through Windows' connection; `doas wifi off` unplugs it.
- It has its own pendrive file, made from the copy of your system: your files on the real pendrive aren't in it.
- Windows sees only GOLEMBOX.

## Closing it
Always from inside: SPELL > Power > Switch off, SLUMBER on the Start panel, or `doas poweroff`. The window's own close button does nothing on purpose: closing it there would be like pulling the plug. Wait until the window closes by itself, then unplug the pendrive.

## If something goes wrong
- Nothing happens on double-click: start GOLEM2.0 once from the boot menu first.
- Very slow: the laptop has little memory, or no hardware support for pretend computers (it still works, slowly).
- The test that proves it: tests/key-test.ps1, on GitHub's own Windows computer.
