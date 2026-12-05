# Every decision in DECISIONS.md linked to the test that proves it (the goal board, tests/board.sh).
# tests/decisions.txt has one line per decision: "the decision's first words | how it's proven", where
# "how" is "test: WORDS" (WORDS appear in a test's OK line), "rule" (how we work, nothing to test),
# "later" (not built yet), "replaced: BY WHAT" (a newer decision took its place), "?" (needs a test).
# Prints a WARNING line for every gap; the goal board turns them into gate failures (the Council, 4 Dec).
# Usage: python3 tests/decisions.py [--new]   (--new: print lines for decisions not in the list yet)
import re, sys

def plain(s):    # the decision's words without marks, so the list can quote it simply
    s = re.sub(r"[*`~]", "", s)
    s = re.sub(r"^📝 decided by itself( \([^)]*\))?: ", "", s)
    return " ".join(s.split())

decisions = [plain(l[2:]) for l in open("DECISIONS.md") if l.startswith("- ") and not l.startswith("- (")]
links = []
for l in open("tests/decisions.txt"):
    if l.strip() and not l.startswith("#") and "|" in l:
        k, how = l.rsplit("|", 1)
        if not plain(k): print(f"WARNING: a line in tests/decisions.txt has no decision words (it would match everything): {l.strip()[:80]}"); continue
        links.append((plain(k), how.strip()))
import os
TEST_FILES = ("tests/drive.py", "tests/key-test.ps1", ".github/workflows/test.yml", "tests/speed.py", "tests/part.py",
              "tests/map-check.sh", "tests/numbers.py", "tests/info-check.sh", "tests/board.sh", "tests/docs-check.py")
# Only what a test SAYS when it passes counts (the audit, 5 Dec): ok("...") lines, and "OK: ..." lines in the shell,
# workflow and PowerShell tests; not words that merely appear somewhere in a test file.
raw = "".join(open(f).read() for f in TEST_FILES if os.path.exists(f))
tests = "\n".join(re.findall(r'ok\(f?"([^"]*)"', raw) + re.findall(r'OK[:)]?[^\n]*', raw) + re.findall(r'musts\.append\(\("([^"]*)"', raw)
                  + re.findall(r'^Ok "([^"]*)"', raw, re.M) + re.findall(r'(?:MAP|NUMBERS): [^\n"]*', raw))

counts = {"test": 0, "rule": 0, "later": 0, "replaced": 0, "?": 0, "none": 0}
for d in decisions:
    hit = [how for k, how in links if d.startswith(k)]
    if not hit:
        counts["none"] += 1
        print(f"{d[:60]} | ?" if "--new" in sys.argv else f"WARNING: decision not in tests/decisions.txt: {d[:90]}")
        continue
    how = hit[0]
    if how.startswith("test:"):
        for words in how[5:].split(";"):
            if words.strip() and words.strip() not in tests:
                print(f"WARNING: decision links to a test that doesn't exist ({words.strip()!r}): {d[:70]}")
        counts["test"] += 1
    elif how.startswith("replaced:"):          # (a newer decision took its place: that one is tested)
        counts["replaced"] += 1
    elif how in counts:
        counts[how] += 1
        if how == "?": print(f"WARNING: decision without a test yet: {d[:90]}")
    else:
        print(f"WARNING: unknown proof {how!r} for: {d[:70]}")
for k, _ in links:
    if not any(d.startswith(k) for d in decisions):
        print(f"WARNING: tests/decisions.txt names a decision that isn't in DECISIONS.md any more: {k[:70]}")
if "--new" not in sys.argv:
    print(f"{len(decisions)} decisions: {counts['test']} proven by a test, {counts['rule']} rules (nothing to test), "
          f"{counts['replaced']} replaced by a newer one, {counts['later']} not built yet, {counts['?'] + counts['none']} still need a test")
