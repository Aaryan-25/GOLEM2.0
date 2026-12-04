# Laptop notes
Where am I: GOLEM2.0's guides > Laptop notes. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [Both laptops](#both-laptops)
- [Dell Latitude 3180](#dell-latitude-3180)
- [Asus TUF FX506LH](#asus-tuf-fx506lh)
- [Another laptop](#another-laptop)
- [Checked only on the real laptops](#checked-only-on-the-real-laptops)

## Both laptops
- One pendrive for both: GOLEM2.0 recognises which laptop it's on and loads its drivers (`laptop` says which).
- Secure Boot must be off ([Flashing guide](flashing.md)). Save the BitLocker key first.
- The Fn keys work: screen light, sound, airplane mode.
- WEAVE > Drivers lists every part and whether it has its driver.

## Dell Latitude 3180
- Boot menu: **F12**. BIOS: **F2**.
- Wi-Fi and Bluetooth: Intel AC-7265 (or a Qualcomm card, also carried). Graphics: Intel HD 500. 4 GB of memory, so one cage at a time, and Echo answers slowly with a small brain.
- Charge limit: set in the BIOS (F2 > Power Management > Primary Battery Charge Configuration > Custom, stop at 80%).
- Faster: keep animations on auto or light (MIMIC > Animations); keep Echo and the Lab on the Asus; a fast USB 3 pendrive matters most.

## Asus TUF FX506LH
- Boot menu: **Esc** again and again from power-on (the Esc trick). BIOS: **F2** (F7 for Advanced Mode).
- Switch off Windows' Fast Startup, or the keys at power-on may be missed.
- Graphics: Intel UHD 630 is used. The NVIDIA GTX 1650 has no driver in this version, so it's put to sleep when unused and doesn't drain the battery. The HDMI port is wired to the NVIDIA card, so it may not work.
- Wi-Fi and Bluetooth: Intel AX201, MediaTek MT7921 or Realtek, depending on the model: all are carried.
- The keyboard light works (MIMIC > Keyboard light); it pulses on a Red alert.
- The practice room and the Echo helper live here (more memory).
- Charge limit: WEAVE > Battery > Stop charging at 80%.
- Its keyboard and touchpad may be USB inside: GOLEM2.0 counts them as built-in, so they're never cut.

## Another laptop
It may work: the pendrive carries drivers for common parts. Check WEAVE > Drivers. See the [Porting guide](porting.md).

## Checked only on the real laptops
The virtual test laptop can't check these, so they're checked by hand after the flash. Bluetooth pairing (a keyboard, a mouse, headphones). The Fn keys' screen light and airplane mode. The NVIDIA card asleep (WEAVE > Battery shows it). WPA3 Wi-Fi, the keyboard light, sleep and wake. The speed targets ([Developer guide](developer.md), known limits).
