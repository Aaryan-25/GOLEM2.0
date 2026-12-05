# Privacy guide
Where am I: GOLEM2.0's guides > Privacy guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [The rule](#the-rule)
- [Everything that can ever leave the laptop](#everything-that-can-ever-leave-the-laptop)
- [What stays on the laptop](#what-stays-on-the-laptop)
- [How to check it yourself](#how-to-check-it-yourself)
- [How to stop each one](#how-to-stop-each-one)

## The rule
Nothing leaves the laptop unless you start it. GOLEM2.0 starts dark (no internet) every time, never checks for updates by itself (`doas update online` downloads only when you ask, with the Lantern lit), never phones home and sends nothing by itself. The test proves it: a full start, then four quiet minutes with the Lantern lit, and zero connections nobody started.

## Everything that can ever leave the laptop
Only while the Lantern is lit, and only when you do one of these:
| What you do | What goes out | To where |
|---|---|---|
| Use a website or program online | What that program sends | The site (recorded in WEAVE > Live connections) |
| SPELL > Send to Claude > Send a report (`doas report`) | Sent at once when you choose it: the version, the kernel, the hardware list (PCI and USB), the network cards and their addresses (MAC), the latest 200 kernel messages; no files unless you add them | Your own GitHub repository (golem-reports), with your token |
| SPELL > Send to Claude > Ask Claude online, or `ask` | Your question | Your own GitHub repository |
| SPELL > Send to Claude > Show Claude's task (`task`) | A request for the task file Claude left (nothing of yours) | Your own GitHub repository |
| Send the part list (`doas report parts`) | The laptop's parts (what hardware it has) | Your own GitHub repository |
| WEAVE > Clock > Set from the internet, once | A request for GitHub's front page header (for its date) | github.com |
| `asus on` (your own cloud) | The folders you chose, directly | Your Asus, through your own Headscale; no relays, no log upload |
| Add a brain from an address (ECHO > Brains) | A download request | The address you typed |
| `asus serve` (on the Asus, once) | A download request for Headscale (fingerprint-checked) | GitHub |
| `doas update online` (only when you ask) | Downloads the newest tested version's notes, then (after your yes) the version | GitHub |
| `doas laptop find` (only when you ask) | Downloads firmware files a driver asked for (after your yes; each fingerprint written down) | kernel.org |
| Install the Lab's engine (on the Asus) | A download request | GitHub and the Python package site |
| Wi-Fi itself | Your Wi-Fi card's hardware address | The Wi-Fi network you join (every device does this) |

Tailscale's own servers (tailscale.com, tailscale.io) always answer "nowhere": the Asus tunnel uses only your own Headscale. Bluetooth never carries internet. The part list is **off** at the start (the parts_send setting); only if you set it to auto does it go by itself, when the Lantern is lit.

## What stays on the laptop
Everything else: your files, the truth log, the Lantern's records (every lookup and connection), Echo's diaries and brains, your Wi-Fi passwords, your keys. Echo thinks offline, in a room with no internet.

## How to check it yourself
- WEAVE > Live connections: every connection open now, with its program, site, company and country.
- `doas lantern records`: lookups.txt (every site name asked) and connections.txt (every connection when it ended).
- SPELL > Truth log: when the Lantern was lit, by whom.

## How to stop each one
- All of it: keep the Lantern dark, or press Ctrl+Alt+Esc (panic).
- The part list: TRUE NAME > Settings: Lantern > parts_send = off (the start).
- One site: WEAVE > Lantern > Block a site.
- One program: give it the Private room (no internet) on MIMIC > The map.
- Reports: simply don't send them.
