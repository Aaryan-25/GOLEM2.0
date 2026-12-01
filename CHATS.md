# The chats

Several chats work on GOLEM2.0 at the same time. Each has one job, one branch and its own files.

## How every chat works
1. Read README.md, CHATS.md, PLAN.md, DECISIONS.md, IDEAS.md and MAP.md first.
2. Keep me in the loop for every single thing; easy language; options at each step; ask before long work.
3. Work only on your own branch. **Never push to main.**
4. Only touch your own files and your own PLAN.md items. Need something from another chat's area? Tell me what and why.
5. When something is ready: ask me, then open a pull request. The **Tester** cooks it, tests it, and (with my OK) merges it.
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

Shared files (README.md, build.sh outside your own step, start script outside your own part): change them only after telling me, and mention it in your pull request so the Tester can check for clashes.
