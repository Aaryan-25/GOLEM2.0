# FAQ
Where am I: GOLEM2.0's guides > FAQ. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [Everyday](#everyday)
- [Safety](#safety)
- [Updates and the future](#updates-and-the-future)

## Everyday
**Why is there no internet after I start?** The Lantern is dark at every start, on purpose. WEAVE > Lantern, Enter on "The Lantern" (it turns lit).

**Why can't I run `./myprogram`?** Your home can't run programs by itself (that closes several tricks). A script: `sh FILE`. A program: `try FILE`, or F5 in GADA.

**My USB stick does nothing.** It waits for your yes: WEAVE > Lantern, the "USB waiting" row. Then `doas stick open`: it appears as ~/STICK. `doas stick close` before you pull it out.

**How do I send reports to Claude the first time?** GOLEM2.0 needs a **token** from GitHub (a password-like code) for your private repository golem-reports. On GitHub: Settings > Developer settings > Personal access tokens > Fine-grained tokens > Generate. Choose only the repository golem-reports, and under Repository permissions set Contents to Read and write. Copy the token. Save it as `github-token.txt` in GOLEMBOX (from Windows), or type it with `doas report setup`. GOLEM2.0 moves it where only admin can read it. It can do nothing but write reports there and read Claude's task.

**Where are my files?** In your home folder, /home/lilgolemwitch, inside the locked data room. GOLEMBOX is the part Windows can read.

**How do I copy files to Windows?** `doas box open`: GOLEMBOX appears as ~/GOLEMBOX. Copy files in, then `doas box close` before unplugging.

**Does the lock stop my download?** No. The lock only hides the screen; everything keeps running.

**What's the password the very first time?** `arise`. Change it at once ([First day](first-day.md)).

**The screen is too small / text too small.** MIMIC > Text size.

**Can I put GOLEM2.0 on my laptop itself?** Yes: FATE > SPELL > Install onto this PC. It erases that whole disk, Windows too. See the [Handbook](handbook.md), "Installing onto a PC".

**Will it work on another PC?** Usually: the pendrive carries graphics and Wi-Fi drivers for most PCs (Intel, AMD, NVIDIA's open driver, Realtek, and the Dell's and Asus's Qualcomm and MediaTek). Other Wi-Fi cards' firmware (Marvell, Broadcom, newer Qualcomm and MediaTek) comes with `doas laptop find`, through the Lantern: first connect with a cable or your phone (WEAVE > Phone key). Newer NVIDIA cards may not show the panels (their firmware is too big to carry). Check WEAVE > Drivers.

**Can I use a mouse?** GOLEM2.0 is made for the keyboard: FATE, the Start panel and GADA use keys only. A mouse or touchpad still works for programs that use one.

## Safety
**Is my data safe if I lose the pendrive?** Yes, as long as your password is strong: every room but GOLEMBOX is encrypted.

**Can a program I allowed spy on me?** Only within its room. Trusted programs can do anything you can: give programs you don't fully trust Private or a Cage.

**Something said "ransomware?" and paused a program.** If it's yours (a backup, a big copy), let it go on (SPELL > Running). If not, end it and load a save.

**What leaves my laptop?** Only what you start: the [Privacy guide](privacy.md) lists every case.

## Updates and the future
**Will GOLEM2.0 update itself?** Never by itself. You bring a new version (GOLEMBOX/update or a USB stick), or ask for the newest tested one with `doas update online` (the Lantern lit). Either way it installs only after your update key's password.

**Will there be new versions?** This flash is meant to be the final system. Any change you make yourself goes through the [Developer guide](developer.md): cook, test, sign, bring it in.

**What if I lose my update key?** GOLEM2.0 keeps working; only new versions can't be installed. Keep its backup ([Backup and restore](backup.md)).
