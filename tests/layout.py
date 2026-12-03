# Layout check for the goal board: reads what the panel/GADA says it drew (screens/*.drawn.txt, one line
# per text: "x,y WIDTHxHEIGHT brightness text", then "screen WxH") and warns about texts that
# overlap, are cut off at the screen's edge, sit cramped against each other, or show the same words twice.
# Usage: python3 tests/layout.py [--strict] FILES...   (--strict: exit 1 if anything is found; the gate, later)
import re, sys

LINE = re.compile(r"^\s*(-?\d+),\s*(-?\d+)\s+(\d+)x(\d+)\s+([\d.]+)\s(.*)$")
strict = "--strict" in sys.argv
found = 0
for path in [a for a in sys.argv[1:] if a != "--strict"]:
    boxes, W, H = [], None, None
    for line in open(path, errors="replace"):
        m = re.match(r"^screen (\d+)x(\d+)", line)
        if m: W, H = int(m[1]), int(m[2]); continue
        m = LINE.match(line.rstrip("\n"))
        if not m or float(m[5]) < 0.5 or not m[6].strip(): continue      # (faint glows and blanks aren't layout)
        x, y, w, h = (int(m[i]) for i in range(1, 5))
        b = (x, y, w, h, m[6].strip())
        if not any(abs(x - o[0]) <= 3 and abs(y - o[1]) <= 3 and b[4] == o[4] for o in boxes):   # (one text drawn twice for its look)
            boxes.append(b)
    problems = []
    for i, (x, y, w, h, t) in enumerate(boxes):
        if W and (x < 0 or y < 0 or x + w > W or y + h > H):
            problems.append(f"cut off at the edge: {t!r} at {x},{y} ({w}x{h}) on {W}x{H}")
        for (x2, y2, w2, h2, t2) in boxes[i + 1:]:
            ox = min(x + w, x2 + w2) - max(x, x2); oy = min(y + h, y2 + h2) - max(y, y2)
            if ox > 2 and oy > h * 0.25:
                problems.append(f"overlap: {t!r} and {t2!r} at {x},{y} / {x2},{y2}")
            elif oy > h * 0.5 and -3 <= ox <= 2:
                problems.append(f"cramped: {t!r} and {t2!r} touch side by side at {x},{y}")
            elif t == t2 and len(t) > 3:
                problems.append(f"same words twice: {t!r} at {x},{y} and {x2},{y2}")
    name = path.split("/")[-1].replace(".drawn.txt", "")
    if not W: problems.append("no screen size in the dump (an old panel?)")
    print(f"{name} ({W}x{H}, {len(boxes)} texts): {'clean' if not problems else str(len(problems)) + ' warnings'}")
    for p in problems[:15]: print("   WARNING:", p)
    if len(problems) > 15: print(f"   ... and {len(problems) - 15} more")
    found += len(problems)
print(f"Layout: {found} warnings in {len(sys.argv) - 1 - strict} screens")
sys.exit(1 if strict and found else 0)
