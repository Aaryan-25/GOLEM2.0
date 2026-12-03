# Runs one part of the virtual-laptop test, so the parts can run side by side on separate virtual laptops.
# tests/drive.py is cut at its "#@ part NAMES [needs online]" lines. Every part first runs the start
# (everything before the first "#@" line: start, unlock, login, the basic checks), then only its own pieces.
# "needs online" lights the Lantern first (once), because that part doesn't do it itself.
# Usage: PART=lantern python3 tests/part.py      (PART=all runs the whole test, exactly as drive.py)
import os, sys

part = os.environ.get("PART", "all")
here = os.path.dirname(os.path.abspath(__file__))
lines = open(os.path.join(here, "drive.py")).read().split("\n")
if part != "all":
    keep, online, found = True, False, False
    for n, line in enumerate(lines):
        if line.startswith("#@ "):
            words = line[3:].split()
            keep = words[0] == "part" and part in words[1:]
            found |= keep
            if keep and "needs" in words and not online:   # (kept on the same line, so line numbers stay true)
                lines[n] = 'send(NET); wait("HTTP/2 200", timeout=90, password="arise"); wait("$ "); ok("online (Lantern lit) for this part")'
                online = True
        elif not keep:
            lines[n] = ""
    if not found: sys.exit(f"FAIL: drive.py has no part called {part!r}")
    lines.append(f'print("PASS: the {part} part works")')
code = compile("\n".join(lines), os.path.join(here, "drive.py"), "exec")
exec(code, {"__name__": "__main__"})
