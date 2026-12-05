# Flashing guide
Where am I: GOLEM2.0's guides > Flashing guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).

> **WARNING: flashing ERASES THE WHOLE PENDRIVE.** Everything on it is gone for good. Copy anything you need off it first. Pick the pendrive, never another drive.

> **WARNING: BitLocker.** Before you change any BIOS setting (step 5), save Windows' BitLocker recovery key (step 4). If you skip it, Windows may lock itself and ask for a key you don't have.

## Contents
- [What you need](#what-you-need)
- [1. Download the flash file](#1-download-the-flash-file)
- [2. Check its fingerprint](#2-check-its-fingerprint)
- [3. Write it to the pendrive](#3-write-it-to-the-pendrive)
- [4. Save the BitLocker recovery key](#4-save-the-bitlocker-recovery-key)
- [5. The BIOS: Secure Boot off](#5-the-bios-secure-boot-off)
- [6. Start GOLEM2.0 from the pendrive](#6-start-golem20-from-the-pendrive)
- [7. The first start](#7-the-first-start)
- [If something goes wrong](#if-something-goes-wrong)

## What you need
- A Windows laptop with internet (only for this guide; GOLEM2.0 itself never needs it).
- A USB pendrive of at least 16 GB. Bigger is better: your files live on it. A fast USB 3 pendrive makes GOLEM2.0 quicker.
- About 30 minutes.

## 1. Download the flash file
1. Open the releases page: https://github.com/Aaryan-25/GOLEM2.0/releases
2. Open the newest one marked "(tested)".
3. Download two files: `golem2.img.xz` (the flash file, a few GB) and `golem2.img.xz.sha256` (its fingerprint).
Do not unpack the `.xz` file: the flashing program reads it as it is.

## 2. Check its fingerprint
The fingerprint proves the file is exactly the one that was tested, not damaged or changed on the way.
1. Press Start, type `powershell`, press Enter.
2. Type this and press Enter (change the folder if you saved it somewhere else):
   `Get-FileHash $HOME\Downloads\golem2.img.xz -Algorithm SHA256`
3. Open `golem2.img.xz.sha256` with Notepad. The long number in it must be the same as the "Hash" PowerShell shows. Upper or lower case doesn't matter.
4. Different? Don't flash it. Download it again. Still different: something is wrong; don't use it.

The release is also signed by GitHub for this repository's own Check. If you have GitHub's `gh` tool: `gh attestation verify golem2.img.xz -R Aaryan-25/GOLEM2.0` must say it's verified.

## 3. Write it to the pendrive
We use Rufus (free, no install needed). balenaEtcher works the same way if you prefer it.
1. Download Rufus from https://rufus.ie (the "Portable" one is fine) and open it.
2. Plug in the pendrive. Unplug every other USB drive, so you can't pick the wrong one.
3. **Device**: choose the pendrive. Check its size and name. **This drive will be erased.**
4. **Boot selection**: SELECT, then pick `golem2.img.xz`.
5. Press START. If Rufus asks how to write, choose "DD Image". Say OK to the warning that everything will be erased.
6. Wait until it says READY. Close Rufus. Windows may say the pendrive needs formatting: **say Cancel**. That's normal; Windows can't read GOLEM2.0's locked rooms.

## 4. Save the BitLocker recovery key
Your laptops' Windows probably uses BitLocker (or "Device encryption"). Changing BIOS settings can make it ask for the recovery key at the next Windows start.
1. Press Start, type `cmd`, right-click "Command Prompt", "Run as administrator".
2. Type `manage-bde -protectors -get C:` and press Enter.
3. Write down the 48-digit "Password" under "Numerical Password". Or open https://account.microsoft.com/devices/recoverykey on your phone: the same key is kept there if you sign in with a Microsoft account.
4. Keep it somewhere that isn't this laptop (paper, your phone).
5. Optional but safer: in the same window type `manage-bde -protectors -disable C: -RebootCount 2`. BitLocker then doesn't ask at the next two starts.
No BitLocker on this laptop? Step 2 says so ("not found" or "Protection Off"). Then just go on.

## 5. The BIOS: Secure Boot off
GOLEM2.0's start isn't signed by Microsoft, so Secure Boot must be off. Do this once per laptop.

**Dell Latitude 3180**
1. Switch it off. Switch it on and press **F2** again and again until the BIOS opens.
2. Secure Boot > Secure Boot Enable: untick it. Apply, then Exit.
3. (Boot Sequence must say UEFI, which is how it comes.)

**Asus TUF FX506LH**
1. Switch it off. Hold **F2**, then switch it on; keep holding F2 until the BIOS opens.
2. Press **F7** for Advanced Mode. Security > Secure Boot > Secure Boot Control: Disabled.
3. Save and exit (F10, then OK).
4. In Windows, switch off Fast Startup (Control Panel > Power Options > Choose what the power buttons do > untick "Turn on fast startup"). Otherwise the Asus may skip the boot menu keys.

## 6. Start GOLEM2.0 from the pendrive
Plug in the pendrive, then:
- **Dell**: switch on and press **F12** again and again. Choose the pendrive under "UEFI BOOT".
- **Asus (the Esc trick)**: switch on and press **Esc** again and again, right from the start, until the boot menu opens. Choose the pendrive (UEFI).

GOLEM2.0 starts at once: its own menu is hidden. To see it (to choose room A or B, or safe mode), hold **Esc** right after choosing the pendrive. On the Asus that means: Esc to open Asus's boot menu, choose the pendrive, then hold Esc again.

## 7. The first start
1. The first start takes a minute or two longer: GOLEM2.0 grows GOLEMBOX, makes your data room and prepares the Golem Key app. Don't switch off. (If the power goes anyway, it just goes on at the next start.)
2. The very first start asks nothing: it locks your system room with the first password, `arise` (a minute or two). From the next start it asks `GOLEM2.0: your password:`: type `arise` (nothing shows while you type; that's normal). Then it logs you in by itself as `lilgolemwitch`: one password per start.
3. **Change the password at once**: FATE (the Control Panel) > SPELL > Password, or `doas golem-passwd`. Then read [Backup and restore](backup.md): your password can never be recovered.
4. Then the [First day](first-day.md) walks you through the rest.

## If something goes wrong
- Rufus says the drive is in use: close File Explorer windows showing the pendrive, try again.
- The laptop doesn't show the pendrive in its boot menu: is Secure Boot off? Try another USB port.
- Windows asks for the BitLocker key: type the key you saved in step 4.
- GOLEM2.0 stops during its first start: switch off and on again; it goes on from where it stopped. More in the [Rescue guide](rescue.md).
