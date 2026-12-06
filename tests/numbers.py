# No hidden numbers (the Council, 3 and 4 Dec): every number in GOLEM2.0's own code is either a setting (its
# starting value, read through the settings) or says on its own line, or in a marked block, why it is fixed.
# The goal board runs this; any number that is neither fails the cook.
#
# Not counted (structural, never a choice): 0, 1 and 2; hexadecimal and octal values (bit masks, file modes,
# fingerprint maths); numbers inside text in quotes and in comments; array and buffer sizes in brackets
# ("[4096]"); numbers in "#define NAME" and "#include" lines; numbers that are part of a name (SDLK_F5, tty1);
# in shell scripts also file modes (chmod 600), positional values ($3, shift 2) and file descriptors (2>, >&3).
# A setting: the line reads it (gset/gseti/setting/setting_i/golem-setting/get/gs) and the number is its
#   starting value; that starting value must match settings/settings.txt.
# Fixed on purpose: the line (or a comment line right above it) carries "fixed:" with the reason, or sits between "fixed-numbers: REASON" and
#   "end fixed-numbers" lines (a comment in the file's own language).
# Use: python3 tests/numbers.py [--list]      (--list: every unmarked number, file:line, to work through)
import re, sys, subprocess

# theirs: vendor/ folders hold others' code as it came; desktop/ and needle/ are our own other
# projects (Aaryan-25/lantern, Aaryan-25/needle), whose numbers live in lantern.conf and crt.conf
THEIRS = ("recipe/desktop/", "recipe/needle/")
files = [f for f in subprocess.run(["git", "ls-files", "recipe"], capture_output=True, text=True).stdout.split()
         if not f.startswith(THEIRS) and re.search(r"\.(c|h)$", f) or f.startswith("recipe/tools/") or f in (
             "recipe/panel/pages", "recipe/panel/start-pages", "recipe/files/start", "recipe/files/udhcpc.script",
             "recipe/files/gada-shellrc", "recipe/panel/golem-watch", "recipe/cage/cage-init", "recipe/unlock/golem-unlock.sh")]
settings = {}
for l in open("recipe/settings/settings.txt"):
    if l.strip() and not l.startswith("#"):
        a = l.split("|")
        if len(a) >= 3: settings[a[1]] = a[2]

READS = re.compile(r'(gseti?|setting_i|setting|golem-setting|\bget|\bgs|sett)\s*\(?\s*"?([a-z_0-9]+)"?')
NUM = re.compile(r'(?<![\w.$#%-])(\d+(?:\.\d+)?)f?(?![\w.])')

def strip(line, c):
    line = re.sub(r'"(?:\\.|[^"\\])*"', '""', line)                 # text in double quotes
    if not c: line = re.sub(r"'[^']*'", "''", line)                 # (shell) text in single quotes
    else: line = re.sub(r"'(?:\\.|[^'\\])'", "''", line)            # (C) one letter
    line = re.sub(r"//.*$", "", line) if c else re.sub(r"(^|\s)#.*$", "", line)
    line = re.sub(r"/\*.*?\*/", "", line)
    line = re.sub(r"\[\s*\d+\s*\]", "[]", line)                     # array and buffer sizes
    if not c:                                                        # (shell) file modes, positional values, file descriptors
        line = re.sub(r"(chmod|mknod -m|mode=|install -m)\s*[0-7]{3,4}\b", "", line)
        line = re.sub(r"\$\{?\d|\bshift \d|\d?[<>]&\d|\bexec \d|\b\d[<>]", "", line)
    line = re.sub(r"\b0[xX][0-9a-fA-F]+\b", "", line)               # hexadecimal
    line = re.sub(r"\b0[0-7]{2,}\b", "", line)                       # octal (file modes)
    return line

bad, mismatch = [], []
for f in files:
    c = bool(re.search(r"\.(c|h)$", f))
    try: src = open(f, encoding="utf-8", errors="replace").read().split("\n")
    except OSError: continue
    region, in_comment = False, False
    for n, raw in enumerate(src, 1):
        if "fixed-numbers:" in raw: region = True; continue
        if "end fixed-numbers" in raw: region = False; continue
        if region or "fixed:" in raw or (n > 1 and "fixed:" in src[n - 2] and src[n - 2].strip().startswith(("#", "/*", "//"))): continue
        s = raw.strip()
        if c and (s.startswith("#define") or s.startswith("#include") or s.startswith("*") or s.startswith("/*")): continue
        if not c and (s.startswith("#") or s == ""): continue
        line = strip(raw, c)
        nums = [m for m in NUM.findall(line) if m not in ("0", "1", "2", "0.0", "1.0", "2.0")]
        if not nums: continue
        reads = READS.findall(raw)
        named = [k for _, k in reads if k in settings]
        if named:      # a setting's starting value written next to where it's read: must match settings.txt
            for k in named:
                m = re.search(r'%s"?\s*,\s*"?(\d+(?:\.\d+)?)' % re.escape(k), raw)
                if m and m.group(1) != settings[k].strip():
                    mismatch.append(f"{f}:{n}: {k} starts at {m.group(1)} here, {settings[k].strip()} in settings.txt")
            continue
        bad.append(f"{f}:{n}: {', '.join(nums)}    {raw.strip()[:110]}")

# Every setting does something: its name is read somewhere in GOLEM2.0's own code.
code = "".join(open(f, encoding="utf-8", errors="replace").read() for f in subprocess.run(
    ["git", "ls-files", "recipe"], capture_output=True, text=True).stdout.split() if not f.endswith("settings.txt"))
unused = [k for k in settings if k not in code]
for k in unused: mismatch.append(f"recipe/settings/settings.txt: the setting {k} isn't read anywhere (it would do nothing)")
for m in mismatch: print("NUMBERS: " + m)
if "--list" in sys.argv:
    for b in bad: print(b)
print(f"NUMBERS: {len(bad)} lines with a number that is neither a setting nor marked fixed (with why); "
      f"{len(mismatch)} starting values that differ from settings.txt")
if not bad and not mismatch: print("NUMBERS: no hidden numbers: every number is a setting or says why it is fixed")
sys.exit(1 if bad or mismatch else 0)
