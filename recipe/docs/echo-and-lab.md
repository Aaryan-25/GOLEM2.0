# Echo and Lab guide
Where am I: GOLEM2.0's guides > Echo and Lab guide. Back: [Start here](start.md). Words: [Glossary](glossary.md).

## Contents
- [Echo in one paragraph](#echo-in-one-paragraph)
- [The engine and a brain](#the-engine-and-a-brain)
- [Your first Echo](#your-first-echo)
- [The helper: answers from the guides](#the-helper-answers-from-the-guides)
- [What an Echo can and can't do](#what-an-echo-can-and-cant-do)
- [The Lab](#the-lab)
- [From a Lab run to an Echo](#from-a-lab-run-to-an-echo)

## Echo in one paragraph
An Echo is your own AI, offline. Each one is a folder you can read: its card (who it is), its brain, rules, notes, diary and remembered list. It thinks in a room of its own: no internet, your files hidden unless you allow a folder. Everything it does is in the truth log. Ctrl+Alt+End stops every Echo at once.

## The engine and a brain
1. **The engine** (llama.cpp) is already on the pendrive, in GOLEMBOX/packs, fingerprint-checked. ECHO > Chat > Install Echo's engine, or `doas echoes install`. Nothing is downloaded.
2. **A brain** is one GGUF file (Llama, Qwen, Gemma, Mistral, Phi...). Bring it on a USB stick (`doas stick open`: it's in ~/STICK) or in GOLEMBOX, then `doas echoes brain local NAME /PATH/FILE.gguf`. (`doas echoes brain add NAME ADDRESS FINGERPRINT` downloads one instead, with the Lantern lit, and checks its fingerprint.) A small brain (1-3 B) suits the Dell; the Asus can take bigger ones.

## Your first Echo
1. `doas echoes new friend BRAIN`
2. `doas echoes set friend who "a calm helper who answers briefly"`
3. ECHO > Chat, or `doas echoes chat friend "hello"`.
4. Its answer goes into its diary (its memory). `doas echoes recipe friend` shows exactly what its brain receives, as a plain file you can edit.

## The helper: answers from the guides
Make an Echo called **helper** (best on the Asus): `doas echoes new helper BRAIN`. Then:
- `guide ask "how do I pair headphones?"` finds the best passages of every guide and Info page, and the helper answers from them only.
- `guide simpler PAGE` says a page's Info in easier words.
Without a helper, `guide ask` shows the passages themselves.

## What an Echo can and can't do
- It can't reach the internet, can't see your files (unless you allow a folder, read only), can't run commands unless you allow "suggest" (then each one waits for your y).
- Extensions give it tools, each asked first and logged.
- `doas echoes allow NAME folder DIR` (a folder it may read), `doas echoes allow NAME commands suggest` (or `none`).
- `doas echoes save NAME` takes a snapshot; `doas echoes carry NAME box` (or `asus`) takes it elsewhere.

## The Lab
The Lab is for learning how brains learn, on your own text. Its commands are admin ones, like Echo's: put `doas` before each. Its engine (Python and PyTorch) is a download you start, several GB (`doas lab install`, with the Lantern lit), fingerprint-checked, and lives only in the Lab's room on the Asus. This version has no NVIDIA driver, so the Lab learns on the processor: small runs only, and qlora (made for the graphics card) may not run.
- `lab methods`: from-scratch, lora, qlora, feedback (your thumbs), teacher, mix, notes, squeeze, each with "when it fails".
- `lab new RUN METHOD DATA`, `lab fit RUN` (will it fit in memory?), `lab start RUN`, then `lab curve RUN` and `lab samples RUN`.
- The same seed, data and settings give the same result.

## From a Lab run to an Echo
`doas lab echo RUN NAME`: the run's brain becomes one GGUF file, and a new Echo uses it.
