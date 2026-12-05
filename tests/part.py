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
    if not found and part != "speed":       # (the speed part: only the start here; tests/speed.py does the rest)
        sys.exit(f"FAIL: drive.py has no part called {part!r}")
# The map law never blocks GOLEM2.0 itself (the first flash's safety check): after the part, the truth log may
# only show programs stopped that the tests stopped on purpose.
lines.append('send("doas sh -c \'/usr/local/bin/mask truth 100000 | grep \\"NOT ON THE MAP\\" | grep -v -e /home/lilgolemwitch/prog-x -e /home/lilgolemwitch/gap -e /home/lilgolemwitch/src.sh -e /home/lilgolemwitch/termmade.sh -e /home/lilgolemwitch/pasted.sh -e /home/lilgolemwitch/t1.sh -e /home/lilgolemwitch/prog -e golem-fake -e \\"/usr/bin/true (fingerprint\\" -e /home/.rooms/fake/ -e prog-y -e /home/.rooms/trusted/bin/prog -e /home/.rooms/trusted/bin/big -e /tmp/gada-run\' > /tmp/maplaw.txt; cat /tmp/maplaw.txt; [ -s /tmp/maplaw.txt ] && echo MAPBAD-$((40+2)) || echo MAPOK-$((40+2))")')
pw = "golemtest" if part in ("rooms", "all") else "arise"      # (the rooms part changes the password)
lines.append('if wait("MAPOK-42", "MAPBAD-42", timeout=60, password="' + pw + '") != "MAPOK-42": fail("the map law stopped something GOLEM2.0 needs (see above)")')
lines.append('wait("$ "); ok("the map law stopped nothing GOLEM2.0 needs")')
lines.append('send("sync; echo SYNCED-$((40+2))"); wait("SYNCED-42", timeout=60); wait("$ ")')   # (the diary reaches the letterbox before the laptop is switched off)
lines.append(f'print("PASS: the {part} part works")')
code = compile("\n".join(lines), os.path.join(here, "drive.py"), "exec")
exec(code, {"__name__": "__main__", "__file__": os.path.join(here, "drive.py")})
