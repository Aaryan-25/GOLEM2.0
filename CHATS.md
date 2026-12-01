# The chats

Several chats work on GOLEM2.0 at the same time. Each has one job, one branch and its own files.

## Two kinds of chats
- **Guided chats** (Council, Flavours, Control Panel, Lantern, Mask, Echo, Terminal): work exactly like the chat that started GOLEM2.0. Keep me in the loop for every single thing, explain in easy language, give me options at every step, and ask before long work.
- **Free chats** (Bareness, Speed, Tester): work on their own, without asking at each step. They only stop and ask me before:
  - removing or changing something I use (a feature, a page, a command, a look),
  - anything that touches my laptops' disks or my files,
  - publishing a version (Tester).
  After each piece of work they write what they did, in plain words, under their name in PLAN.md (what changed, why, the before/after numbers).

## How every chat works
1. Read README.md, CHATS.md, PLAN.md, DECISIONS.md, IDEAS.md and MAP.md first.
2. Guided chats: keep me in the loop for every single thing; easy language; options at each step; ask before long work. Free chats: see above.
3. Work only on your own branch. **Never push to main.**
4. Only touch your own files and your own PLAN.md items. Need something from another chat's area? Tell me what and why.
5. When something is ready, open a pull request (guided chats ask me first). The **Tester** cooks it, tests it, and merges it if everything passes; it asks me before publishing a version.
6. Keep it bare and hidden-free: every file explained in MAP.md, every download fingerprinted, nothing added I didn't ask for.
7. Claude never runs on my laptops; it reaches them only through GitHub (reports, tasks, updates).
8. Write my new decisions into DECISIONS.md (with the date) and keep your PLAN.md items' status up to date.

## Who does what
| Chat | Job | Branch | Owns |
|---|---|---|---|
| **Council** | Talk, plan, decide; tick-lists; sorts out overlaps | `council` | PLAN.md, DECISIONS.md, IDEAS.md, CHATS.md |
| **Bareness** | As small as possible, nothing hidden (size and truth are one job) | `bareness` | recipe lists (parts, toolbox, firmware, drivers), the "make it light" step, MAP.md |
| **Speed** | Fast everywhere, proven with numbers | `speed` | timing in the start script, the panel's drawing speed and Auto level, measuring tools |
| **Tester** | Tests everything; the only one who merges into main and publishes versions | `tester` | tests/, .github/workflows/, releases |
| **Flavours** | golem-dell, golem-asus, Golem Key (app + installable), installing onto a PC, driver workarounds | `flavours` | flavour lists, the installer, the Golem Key app |
| **Control Panel** | Finish the panel; Devices page (projector, webcam, printer…) | `panel` | recipe/panel/ |
| **Lantern** | Everything to the outside, including USB ports | `lantern` | recipe/lantern/, tools wifi and phone |
| **Mask** | Truth log, integrity (anti-virus), process watch, bareness audit | `mask` | recipe/mask/ |
| **Echo** | My own AIs: offline, each its own person, powers only through extensions I allow | `echo` | recipe/echo/ |
| **Terminal** | My terminal and editor (old Golem's GADA, rethought for GOLEM2.0) | `terminal` | recipe/terminal/ |

Shared files (README.md, build.sh outside your own step, start script outside your own part): change them only after telling me, and mention it in your pull request so the Tester can check for clashes.

## Keeping it manageable
- **The Council is the hub.** I mostly talk to the Council. It reads PLAN.md and tells me which chat needs me today, and for what.
- **"Waiting on Aaryan"**: every chat that needs me adds one line to the "Waiting on me" section of PLAN.md (which chat, what, how long it takes me). I never have to check every chat.
- **Waves**: not every chat runs at once.
  - Wave 1 (now): Council, Tester, Bareness.
  - Wave 2: Speed, Flavours, Control Panel.
  - Wave 3: Lantern, Mask, Echo, Terminal.
  A new wave starts when the Council and I agree the last one is settled.
- **Free chats need almost nothing from me**; I read their notes in PLAN.md when I like.
- The full prompt for every chat is in CHAT-PROMPTS.md.
