# Every guide is there and can be trusted (the Council, 4 Dec; the goal board runs this):
# - every guide listed in "Start here" exists; each starts with its title and "Where am I", and has its contents;
# - every link between guides points to a guide and a heading that exist;
# - the Settings book is exactly what recipe/docs/make-settings.sh makes from settings.txt;
# - no sentence longer than 40 words (plain words, short sentences);
# - every one of GOLEM2.0's own words in capitals (FATE, SPELL...) is in the glossary;
# - the Flashing guide warns that flashing erases the pendrive, about BitLocker, and gives the Esc trick;
#   the Rescue guide has the Esc trick and BitLocker too; the README points to the guides.
# Prints "FAIL: ..." for each problem, else one OK line.
import os, re, subprocess, sys
D = "recipe/docs"; bad = []
def slug(h): return re.sub(r"[^a-z0-9 -]", "", h.strip().lower()).replace(" ", "-")
docs = {f: open(os.path.join(D, f)).read() for f in os.listdir(D) if f.endswith(".md")}
start = docs.get("start.md", "")
for f in re.findall(r"\]\(([a-z0-9-]+\.md)\)", start):
    if f not in docs: bad.append(f"Start here lists {f}, which doesn't exist")
for f in docs:
    if f != "start.md" and f"({f})" not in start: bad.append(f"{f} isn't listed in Start here")
for f, t in docs.items():
    lines = t.splitlines()
    if not lines or not lines[0].startswith("# "): bad.append(f"{f} doesn't start with its title")
    if not any(l.startswith("Where am I:") for l in lines[:3]): bad.append(f"{f} has no 'Where am I' at the top")
    if "## Contents" not in t: bad.append(f"{f} has no contents")
    heads = {slug(l.lstrip("#")) for l in lines if l.startswith("#")}
    for target, anchor in re.findall(r"\]\(([a-z0-9-]*\.md)?(?:#([a-z0-9-]+))?\)", t):
        if target and target not in docs: bad.append(f"{f} links to {target}, which doesn't exist"); continue
        if anchor:
            th = heads if not target else {slug(l.lstrip("#")) for l in docs[target].splitlines() if l.startswith("#")}
            if anchor not in th: bad.append(f"{f} links to #{anchor} in {target or f}, which isn't a heading there")
    for l in lines:
        if l.startswith("|") or l.startswith("    ") or "`" in l and len(l) > 400: continue
        for s in re.split(r"(?<=[.!?])\s+", re.sub(r"`[^`]*`|\([^)]*\)", "x", l)):
            if len(s.split()) > 40: bad.append(f"{f}: a sentence of {len(s.split())} words (40 at most): {s[:60]}...")
made = subprocess.run(["sh", "docs/make-settings.sh"], cwd="recipe", capture_output=True, text=True).stdout
if made != docs.get("settings.md"): bad.append("settings.md isn't current: from recipe/, sh docs/make-settings.sh > docs/settings.md")
gloss = docs.get("glossary.md", "")
known = set(re.findall(r"\*\*([^*]+)\*\*", gloss))
caps = {"FATE", "GADA", "ECHO", "SPELL", "WEAVE", "MIMIC", "TRUE NAME", "CONTINUE", "SLUMBER", "MEMORIES", "GOLEMBOX"}
for f, t in docs.items():
    for w in caps:
        if w in t and w not in known: bad.append(f"{f} uses {w}, which isn't in the glossary")
for w in ("Lantern", "Mask", "cage", "map", "truth log", "Red alert", "room", "practice room", "panic key", "rescue key"):
    if w not in known: bad.append(f"the glossary has no entry for {w}")
fl = docs.get("flashing.md", "")
for need in ("ERASES THE WHOLE PENDRIVE", "BitLocker", "Esc trick", "fingerprint"):
    if need not in fl: bad.append(f"the Flashing guide doesn't say: {need}")
rs = docs.get("rescue.md", "")
for need in ("Esc trick", "BitLocker"):
    if need not in rs: bad.append(f"the Rescue guide doesn't say: {need}")
lp = docs.get("laptops.md", "")     # plug it in and it starts (Aaryan, 5 Dec 18:16): USB first, for both laptops
for need in ("## Plug it in and it starts (USB first)", "Boot Sequence", "Boot Option #1", "BitLocker", "Install onto this PC"):
    if need not in lp: bad.append(f"the Laptop notes don't say how to start from USB first: {need}")
if "recipe/docs/start.md" not in open("README.md").read(): bad.append("the README doesn't point to the guides (recipe/docs/start.md)")
for b in sorted(set(bad)): print("FAIL: " + b)
if not bad: print(f"OK: every guide is there and works ({len(docs)} guides: links, contents, the Settings book, short sentences, the glossary, the flashing warnings, plug it in and it starts: USB first)")
sys.exit(1 if bad else 0)
