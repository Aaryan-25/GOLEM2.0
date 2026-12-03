# The chats

Three chats work on GOLEM2.0. Each has one job, one branch and its own files.

| Chat | Job | How it works | Branch |
|---|---|---|---|
| **Council** | My advisor: talk, plan, decide; the daily "today" summary; tick-lists; chooses with me what the Builder makes next | Guided | `council` |
| **Builder** | Builds new things, **one at a time**, in the order in PLAN.md | Guided | `builder` |
| **Keeper** | Keeps GOLEM2.0 small, fast, honest (nothing hidden) and working: cuts, measures, speeds up, tests everything, merges what passes | Free | `keeper` |

## Guided and free
- **Guided** (Council, Builder): work like the chat that started GOLEM2.0. Keep me in the loop for every single thing, explain in easy language, give me options at every step, ask before long work. Nothing is added unless I asked for it.
- **Free** (Keeper): works on its own, without asking at each step. It only stops and asks me before:
  - removing or changing something I use (a feature, page, command or look),
  - anything that touches my laptops' disks or my files,
  - publishing a version (what `doas update` offers).
  After each piece of work it writes what it did, in plain words, under "Keeper" in PLAN.md (what changed, why, before/after numbers).
  To save tokens it does **one job per session** (one item, or the waiting pull requests), reports it, and stops until I say "next"; it **bundles tests** (one cook and test for several small changes).

## How they work together
You ⇄ Council (decide what's next) → Builder (builds it, asks me along the way) → Keeper (tests it, lets it into main if it passes, then makes it smaller and faster) → `doas update` on my pendrive (only after I say yes).

## Rules for every chat
1. Read README.md, CHATS.md, PLAN.md, DECISIONS.md, IDEAS.md and MAP.md first. Never re-argue DECISIONS.md.
2. My older work is for reference: Aaryan-25/golem and Aaryan-25/shilp. Use what fits, but never bring anything in without telling me.
3. Work only on your own branch. Only the Keeper merges into main, and only what passes every test. **One exception:** the Council writes its own pages (PLAN.md, DECISIONS.md, IDEAS.md, CHATS.md, CHAT-PROMPTS.md) straight into main, after showing me the change.
4. Keep it bare and hidden-free: every file explained in MAP.md, every download fingerprinted.
5. Claude never runs on my laptops; it reaches them only through GitHub (reports, tasks, updates).
6. Anything that needs me goes into "Waiting on me" in PLAN.md (which chat, what, how long it takes me).
7. New decisions go into DECISIONS.md with the date; keep your PLAN.md items up to date.
8. **The Builder keeps the Council aware**: after every small step it pushes its `builder` branch (even half-done) and updates its line in PLAN.md on that branch (e.g. "🔨 now: …, step 2 of 4"). The Council reads it from there.
9. **When the Keeper's test finds a bug**: a small one (a typo, one wrong line) the Keeper fixes itself, re-tests, and notes the fix on the pull request. A big one it doesn't merge: it writes what failed as a comment on the pull request and a line in PLAN.md, and the Builder fixes it on its own branch. Slow or big but working: it merges, then improves it later as its own job, with before/after numbers.
10. **C where speed matters, scripts for small tools**: anything that runs all the time, draws on screen or handles lots of data is written in C; short tools that run for a moment stay small shell scripts (easier to read, fewer tokens). The Keeper rewrites a script in C only if its numbers show it's slow.
11. **Choices first, then building; questions go to the Council**: before each new Builder step, Aaryan and the Council settle its choices and write them into PLAN.md and DECISIONS.md. The Builder then only builds. It may ask Aaryan only quick yes/no surprises itself; any other question it writes as a "❓ for the Council" line in PLAN.md on its branch and pushes, and the Council asks Aaryan. **Small things** (they don't change something Aaryan uses, touch his laptops or files, or publish a version) the Builder decides by itself, picking the option it would recommend, and informs him: a "📝 decided by itself" line in PLAN.md and DECISIONS.md, which the Council always reports.
12. **The Builder saves tokens**: it bundles several small steps into one cook and test; builds look-alike things from one template (e.g. one "list plus choices" page that each Control Panel page reuses); and explains briefly while working alone, saving full plain-word explanations for when it reports.
13. **Old files as recipes**: the Builder may use any file from Aaryan-25/golem and Aaryan-25/shilp as a recipe (its logic and decisions) and write it straight in C or shell for GOLEM2.0, without asking first, noting each one with "📝 based on old Golem: <file>". No Python comes in.
14. **Reuse existing open code when it costs fewer tokens**: before writing something new, the Builder looks for well-known open-source code or tools that already do it (small, widely used, readable), and uses them when that's cheaper than writing our own: pinned and fingerprint-checked if downloaded, or copied with its source and licence noted in MAP.md. Each one noted with "📝 taken from <project>". The other rules still hold (no Python outside the Lab's room; C for things that run all the time).

## Keeping it manageable
- I mostly talk to the **Council**; it tells me when the Builder needs me.
- The **Keeper** needs almost nothing from me: I open it and say "next" when I want another job done.
- Tokens: the Keeper and the Builder use the most (cooking and testing). The Council is light.
- The full prompt for each chat is in CHAT-PROMPTS.md.
