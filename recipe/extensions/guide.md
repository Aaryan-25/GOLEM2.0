# GOLEM2.0 extensions: the guide

One kind of extension works everywhere in GOLEM2.0: in Echo, in GADA (the editor and the terminal),
in FATE (the Control Panel) and in the Start panel. It can also read the Lantern and the Mask, but it
can never change them.

## What an extension is

An extension is one folder. Make it in your home (for example `~/my-ext`), then add it and switch it on:
`doas golem-ext add ~/my-ext`, then `doas golem-ext on my-ext` (or TRUE NAME > Extensions). GOLEM2.0 keeps its
copy in `/home/.golem/extensions/NAME/` (admin's). The folder has:

- **`card.txt`**: what it is, in plain words. One `key=value` per line:
  - `name=` its name, as you'd say it
  - `does=` what it does, in one sentence
  - `plugs=` where it plugs in, separated by commas: `echo`, `gada`, `terminal`, `fate`, `start`,
    `lantern` (read only), `mask` (read only)
  - `touches=` what it touches, in plain words (files, the internet, devices, nothing)
  - `room=` the room it asks for: `private` (no internet, its own folder: the usual), `online`,
    `trusted` (not `cage`: an extension runs inside GOLEM2.0's pages)
- **`run`**: the working part, in any language GOLEM2.0 can run (a shell script starting with
  `#!/usr/local/bin/sh` always works).
- **pictures**, if it needs them (PNG, black and white), next to `run`.

It is off until you switch it on: `doas golem-ext on NAME`. Switching it on puts it on the map, and
the Mask gives it its room. You say yes by typing your password. `doas golem-ext off NAME` switches it
off. `golem-ext` lists every extension.

## How it talks: short notes

GOLEM2.0 starts `run` in its room and sends it **short notes**, one per line, on its input. The
extension answers on its output, also one note per line, and ends each answer with `done`.

Notes GOLEM2.0 sends:

| note | when | from |
|---|---|---|
| `hello PLACE` | when it starts | everywhere |
| `open PATH` | a file was opened or changed, followed by the file as `text LINE` notes and then `textend` | GADA |
| `select TEXT` | you selected text | GADA |
| `save PATH` | you saved | GADA |
| `failed COMMAND<TAB>RESULT`, then `out LINE`... `outend` | a command failed in the terminal | terminal |
| `key NAME` / `input TEXT` / `click X Y` | its panel is selected and you pressed a key, typed a line, clicked | GADA |
| `prompt` | before an Echo answers (add something to what it reads) | Echo |
| `use TEXT` | an Echo asked to use it (`USE name: TEXT`), after your yes | Echo |
| `page` | its page in FATE or the Start panel is shown | FATE, Start |
| `lantern STATE`, `mask LINE` | what the Lantern and the Mask say (read only) | Lantern, Mask |

Notes an extension answers with:

| note | what happens |
|---|---|
| `show TEXT` | a line of text in its panel (or the answer, for an Echo) |
| `heading TEXT`, `heading2 TEXT`, `code TEXT` | a big line, a smaller big line, a line in equal-width letters |
| `clear` | its panel starts empty again |
| `picture FILE` | shows a picture from its own folder in its panel (PNG, black and white) |
| `prompt TEXT` | adds TEXT to what an Echo reads before answering, or a piece to the terminal's prompt |
| `suggest COMMAND` | offers a command; it runs only after your **y** |
| `say TEXT` | a short message on the bottom line |
| `done` | the end of this answer |

## Where it shows

- **GADA**: the EXTEND tab (Ctrl+5) lists them. Enter on one that's on opens its **panel** beside the
  code. Alt+Right goes to the panel, Alt+Left goes back, Ctrl+Alt+Left and Ctrl+Alt+Right make it
  narrower or wider, and Ctrl+Alt+Down puts it below the code. While the panel is selected it gets
  your keys and clicks.
- **Echo**: an Echo's extensions are switched on per Echo (`echoes ext on NAME ECHO`). It reads their
  `prompt` pieces before answering, and can ask to use one (you're asked once, always or never).
- **FATE and the Start panel**: its page (TRUE NAME > Extensions) shows what it answers to `page`.

## Example 1, for Echo: Clock

`card.txt`:

```
name=Clock
does=Tells an Echo today's date and the time.
plugs=echo
touches=nothing (only the laptop's clock)
room=private
```

`run`:

```
#!/usr/local/bin/sh
while read -r kind rest; do
    case "$kind" in
    prompt) echo "prompt Today is $(date '+%A %d %B %Y'), and the time is $(date +%H:%M)." ;;
    use)    echo "show It is $(date +%H:%M) on $(date '+%A %d %B %Y')." ;;
    esac
    echo done
done
```

## Example 2, for Echo: Calculator

When an Echo writes `USE calculator: 12*7+3`, and you said yes, it gets `show 12*7+3 = 87` back. The
full code is in `/usr/local/share/golem/extension-examples/calculator/run`.

## Example 3, for GADA: a simple Markdown preview

GADA sends `open PATH`, then each line as `text LINE`, then `textend`, every time the file is opened
or changed. The extension answers `clear`, then `heading`, `show` and `code` lines, and its panel shows
the file as it will look. The full code is in `/usr/local/share/golem/extension-examples/markdown-preview/run`.

## Try them

```
doas golem-ext examples           # copies the three examples in (each one off)
doas golem-ext on markdown-preview
```

Then open a `.md` file in GADA, press Ctrl+5 (EXTEND), choose *markdown-preview*, and press Enter.

## The rules

- An extension runs in its room. It sees only its own folder, unless it's Trusted.
- It is on the map by its fingerprint: if its `run` changes, the Mask stops it and asks again.
- It can read the Lantern and the Mask, but never change them.
- A command it suggests runs only after your **y**.
