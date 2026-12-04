# The goal board's speed and stress test (SPEED, 3 Dec): "never hang, quick as a snap".
# Runs after the virtual laptop test, on the same pendrive (password golemtest by then), started again
# cold like the Dell: 4 GB of memory, 2 processors. Types on the text port like drive.py, presses keys
# with QEMU's monitor, and reads GOLEM2.0's own stopwatch (/run/golem/speed.log, /run/golem/start-times).
#
# Targets (PLAN.md): FATE / Start panel / GADA open under 0.1 s; a page change (without sand) under
# 0.05 s; wake from sleep about 1 s; cold start to the password under 10 s; under full memory, full
# processor, Echo and a cage together and a slow pendrive, keys still answer within 0.1 s.
# For now every target is a WARNING (the goal board's first phase): it prints PASS or WARN and the
# numbers, and fails only with GOAL_STRICT=1 (the kitchen's gate, later).
import os, re, socket, sys, time

T_START = float(os.environ.get("T_START", time.time()))     # when the virtual laptop was switched on
PW = os.environ.get("PW", "golemtest")
STRICT = os.environ.get("GOAL_STRICT") == "1"
log = open("speed-typed.txt", "w")
results = []        # (target, measured, limit, unit, passed)

s = socket.socket(socket.AF_UNIX)
for _ in range(100):
    try: s.connect("ser2.sock"); break
    except OSError: time.sleep(0.2)
s.settimeout(1)
seen = ""

def wait(*words, timeout=120, password=None, quiet=False):
    global seen
    end = time.time() + timeout
    while time.time() < end:
        for w in words:
            if w in seen: seen = seen[seen.index(w) + len(w):]; return w
        try: data = s.recv(4096).decode(errors="replace")
        except socket.timeout: continue
        log.write(data); log.flush(); seen += data
        for w in words:
            if w in seen: seen = seen[seen.index(w) + len(w):]; return w
        if password and "password:" in seen.lower().split("\n")[-1]:
            seen = ""; send(password)
    if quiet: return None
    print(f"(no {words} after {timeout}s)"); return None

def send(line, pause=0.3):
    time.sleep(pause); s.sendall((line + "\r").encode())

def mon(cmd):
    m = socket.socket(socket.AF_UNIX); m.connect("mon2.sock"); m.sendall((cmd + "\n").encode()); time.sleep(0.2); m.close()

def ask(cmd, timeout=60):
    """Runs a command on the text port and returns what it printed (between two markers)."""
    global seen
    sep = " " if cmd.rstrip().endswith("&") else "; "      # (a command started in the background already ends with &)
    seen = ""; send(f"echo B''EGIN; {cmd}{sep}echo E''ND-$((40+2))")
    if wait("BEGIN", timeout=timeout, quiet=True) is None: return None
    out = ""; end = time.time() + timeout
    while "END-42" not in out and time.time() < end:
        try: d = s.recv(4096).decode(errors="replace")
        except socket.timeout: continue
        log.write(d); log.flush(); out += d
        if "password:" in out.split("\n")[-1].lower(): out += "\n"; send(PW)     # (doas asks: answer it)
    if "END-42" not in out: return None
    seen = out[out.index("END-42") + 6:]
    wait("$ ", timeout=10, quiet=True)
    return out[:out.index("END-42")].replace("\r", "")

def record(target, value, limit, unit="s"):
    ok = value is not None and value <= limit
    results.append((target, value, limit, unit, ok))
    print(f"{'PASS' if ok else 'WARN'}: {target}: {'no answer' if value is None else f'{value:.3f} {unit}'} (target under {limit} {unit})")

def speed_lines(what):
    """[(when_ms, ms)] for one kind of line in GOLEM2.0's stopwatch."""
    out = ask("cat /run/golem/speed.log") or ""
    return [(float(a), float(c)) for a, b, c in re.findall(r"^(\d+) (\S+) ([\d.]+)$", out, re.M) if b == what]

def uptime():
    out = ask("cut -d' ' -f1 /proc/uptime") or "0"
    return float(re.findall(r"[\d.]+", out)[-1])

# ---- 1. Cold start to the password -------------------------------------------------------------
r = wait("your password:", timeout=300)
cold = time.time() - T_START if r else None
record("cold start to the password (switch on -> password asked; this virtual laptop's firmware included)", cold, 10)
send(PW)
t_pw = time.time()
r = wait("login:", timeout=300)
print(f"INFO: password typed -> login screen on the text port: {time.time() - t_pw:.1f} s")
send("lilgolemwitch"); wait("assword:"); send(PW); wait("$ ", timeout=60)

print("---- the start's own stopwatch (seconds since the kernel started) ----")
print(ask("cat /run/golem-unlock-times /run/golem/start-times 2>/dev/null; echo; free -m; cat /proc/swaps; cat /proc/pressure/memory 2>/dev/null"))
times = ask("cat /run/golem/start-times") or ""
st = {b: float(a) for a, b in re.findall(r"^([\d.]+) (\S+)$", times, re.M)}
if "begin" in st and "end" in st:
    print(f"INFO: the start script (after the password): {st['end'] - st['begin']:.2f} s")
    prev = None
    for k, v in sorted(st.items(), key=lambda kv: kv[1]):
        if prev: print(f"INFO:   {prev[0]} -> {k}: {v - prev[1]:.2f} s")
        prev = (k, v)
ask("doas sh -c '/usr/local/bin/golem-setting set idle_lock never >/dev/null; /usr/local/bin/busybox killall -HUP golem-input'")   # (the idle lock would take the screen during the long quiet stretches)
mem = ask("free -m | grep Mem:") or ""
nums = re.findall(r"\d+", mem)
if len(nums) >= 2: print(f"INFO: memory after the start: {nums[1]} MB used of {nums[0]} MB")

# The Start panel opened by itself on the first screen (one password per start).
time.sleep(6)
auto = speed_lines("open-start")
if auto: print(f"INFO: the Start panel opened by itself after the login, its own stopwatch: {auto[0][1]:.0f} ms")
mon("sendkey ret"); time.sleep(1); mon("sendkey ret"); time.sleep(3)     # CONTINUE > Back to where I was

# ---- 2. Opening FATE, the Start panel and GADA (3 times each: the first and the warm ones) ------------
def opens(kind, cmd, close_key, n=3):
    got = []
    for i in range(n):
        before = len(speed_lines(kind))
        sep = " " if cmd.rstrip().endswith("&") else "; "     # ("... &; echo" would be a mistake in the shell: nothing would run)
        out = ask(f"t0=$(cut -d' ' -f1 /proc/uptime); {cmd}{sep}echo T0=$t0", timeout=60) or ""
        t0 = re.findall(r"T0=([\d.]+)", out)
        end = time.time() + 20; lines = []
        while time.time() < end:
            lines = speed_lines(kind)
            if len(lines) > before: break
            time.sleep(1)
        if len(lines) > before and t0:
            whole = (lines[-1][0] / 1000) - float(t0[0])
            got.append((whole, lines[-1][1] / 1000))
            print(f"INFO: {kind} #{i + 1}: {whole:.3f} s from the command (its own stopwatch: {lines[-1][1] / 1000:.3f} s from starting)")
        else:
            got.append((None, None)); print(f"INFO: {kind} #{i + 1}: didn't show")
            if i == 0: print(ask("tail -n 4 /tmp/start.log /tmp/panel.log /tmp/gada.log 2>&1; tail -n 4 /run/golem/speed.log; for p in /proc/[0-9]*; do c=$(cat $p/comm 2>/dev/null); case $c in panel|gada) echo \"running: $c\";; esac; done", timeout=60))
        mon(close_key); time.sleep(3)
    return got

o = opens("open-start", "doas -n /usr/local/bin/panel start 2>/tmp/start.log &", "sendkey esc")
warm = [w for w, _ in o[1:] if w is not None]
record("open the Start panel (warm)", min(warm) if warm else None, 0.1)
o = opens("open-fate", "doas sh -c 't0=$(cut -d\" \" -f1 /proc/uptime); echo T0=$t0; /usr/local/bin/panel 2>/tmp/panel.log &' 2>&1 | tail -n1 | sed 's/^/X/'", "sendkey esc")
warm = [w for w, _ in o[1:] if w is not None]
record("open FATE (warm, after the password)", min(warm) if warm else None, 0.1)
o = opens("open-gada", "doas -n /usr/local/bin/gada 2>/tmp/gada.log &", "sendkey ctrl-q")
warm = [w for w, _ in o[1:] if w is not None]
record("open GADA (warm)", min(warm) if warm else None, 0.1)

# ---- 3. Page changes and keys in FATE: at its usual level, then Ultra light (no sand) ----------------
def pages_in_fate(level):
    ask(f"doas sh -c 'sed -i /^animations=/d /etc/golem/settings.conf; echo animations={level} >> /etc/golem/settings.conf; /usr/local/bin/panel 2>/tmp/panel.log &'")
    time.sleep(6)
    before_p, before_k = len(speed_lines("page")), len(speed_lines("key"))
    for k in ["down", "down", "down", "up", "e", "down", "down", "e", "q", "down"]:
        mon(f"sendkey {k}"); time.sleep(1.6)
    p = [ms for _, ms in speed_lines("page")[before_p:]]
    k = [ms for _, ms in speed_lines("key")[before_k:]]
    mon("sendkey esc"); time.sleep(2)
    return p, k

p, k = pages_in_fate("ultra-light")
print(f"INFO: page changes, Ultra light (ms): {[round(x) for x in p]}")
record("page change without sand (Ultra light), slowest of 10", max(p) / 1000 if p else None, 0.05)
p2, k2 = pages_in_fate("auto")
print(f"INFO: page changes, Auto (ms, sand starting): {[round(x) for x in p2]}; keys (ms): {[round(x) for x in k2]}")
ask("doas sh -c 'sed -i /^animations=/d /etc/golem/settings.conf'")

# ---- 4. Sleep and wake ---------------------------------------------------------------------------
ask("doas sh -c 'echo 1 > /sys/power/pm_print_times; cat /sys/power/state /sys/power/mem_sleep'")
send("doas sh -c 'sync; dmesg -c >/dev/null; echo mem > /sys/power/state || echo freeze > /sys/power/state; echo WOKE-$((40+2))'")
time.sleep(5); mon("system_wakeup"); time.sleep(1); mon("sendkey shift")
r = wait("WOKE-42", timeout=60, quiet=True)
wait("$ ", timeout=10, quiet=True)
out = ask("dmesg | grep -E 'PM:|ACPI: PM|suspend|resume'") or ""
print(out)
ts = lambda pat: ([float(x) for x in re.findall(r"\[\s*([\d.]+)\][^\n]*" + pat, out)] or [None])[0]
entry, exit_ = ts("suspend entry"), ts("suspend exit")
woke = ts("resume of devices complete after|Waking up|Low-level resume complete|resume from|suspend debug")
wake = None
m = re.findall(r"resume of devices complete after ([\d.]+) msecs", out)
if r and entry is not None and exit_ is not None:
    # The kernel's clock stands still while asleep: entry -> exit is falling asleep + waking.
    wake = exit_ - entry
    print(f"INFO: falling asleep + waking (kernel clock): {wake:.3f} s; devices woke in {m[0] if m else '?'} ms")
record("sleep and wake again (falling asleep + waking up)", wake, 1.0)

# ---- 5. The stress test: full memory, full processor, Echo and a cage together, a slow pendrive ------
print("---- stress: a slow pendrive (8 MB/s), 2 processor eaters, Echo answering, a cage busy, then memory filling up ----")
mon("block_set_io_throttle pen 8000000 0 0 0 0 0")
ask("for i in 1 2; do (while :; do :; done) & done; echo eaters")
ask("doas sh -c '(while [ ! -e /tmp/stop-stress ]; do /usr/local/bin/echoes chat storyteller \"Once upon a time\" >/dev/null 2>&1; done) >/dev/null 2>&1 &'", timeout=60)
ask("doas sh -c '/usr/local/bin/cage new test1 >/dev/null 2>&1; /usr/local/bin/cage run test1 \"while :; do :; done\" >/dev/null 2>&1 &'", timeout=60)
time.sleep(5)
ask("(head -c 6000M /dev/zero | tail > /dev/null; echo HOG-ENDED >> /tmp/hog) >/dev/null 2>&1 & echo memory-eater")
# While all of that runs: open the Start panel and press keys; how fast do they answer?
t_hung = time.time()
alive = ask("echo PING", timeout=120)
print(f"INFO: the text port answered a command in {time.time() - t_hung:.1f} s under load" if alive is not None else "INFO: the text port did NOT answer within 120 s (hung)")
before_o, before_k = len(speed_lines("open-start")), len(speed_lines("key"))
ask("doas -n /usr/local/bin/panel start 2>/tmp/start.log &", timeout=120)
time.sleep(8)
for i in range(12):
    mon("sendkey down" if i % 3 else "sendkey up"); time.sleep(1.0)
time.sleep(3)
ok_port = ask("echo PING2", timeout=180) is not None
ks = [ms for _, ms in speed_lines("key")[before_k:]] if ok_port else []
op = [ms for _, ms in speed_lines("open-start")[before_o:]] if ok_port else []
print(f"INFO: under stress: Start panel opened in {op[0]:.0f} ms (its own stopwatch)" if op else "INFO: under stress: the Start panel didn't show")
print(f"INFO: under stress: keys answered in (ms): {[round(x) for x in ks]} ({len(ks)} of 12 seen)")
answered = len(ks) >= 10
record("stress: slowest key answer (12 keys) with everything running", max(ks) / 1000 if answered else None, 0.1)
print(ask("free -m; cat /proc/swaps; cat /proc/pressure/memory /proc/pressure/cpu /proc/pressure/io 2>/dev/null; cat /tmp/hog 2>/dev/null; tail -n 12 /run/golem/alerts.log 2>/dev/null; dmesg | grep -iE 'out of memory|killed process|oom' | tail -n 5", timeout=120))
mon("sendkey esc"); time.sleep(2)
ask("doas sh -c 'touch /tmp/stop-stress; /usr/local/bin/echoes stop >/dev/null 2>&1; killall qemu-system-x86_64 tail head 2>/dev/null; true'; kill %1 %2 2>/dev/null; pkill -f 'while :' 2>/dev/null; true", timeout=120)
mon("block_set_io_throttle pen 0 0 0 0 0 0")

# ---- Must-haves for the first flash (failures, not warnings): it never hung, and the guards are in place --
musts = []
musts.append(("keys and the text port still answered under full load (nothing hung)", ok_port and answered))
sw = ask("cat /run/golem/guard.log /proc/swaps; doas sh -c 'cat /sys/fs/cgroup/golem/cgroup.subtree_control; /usr/local/bin/golem-guard status'", timeout=60) or ""   # (the kernel groups are admin-only)
print(sw)
musts.append(("compressed memory (zram) is on", re.search(r"compressed memory: \d+ MB used of [1-9]\d* MB", sw) is not None))
musts.append(("heavy jobs have a small share and a memory limit", re.search(r"echo\s+\(heavy\)\s+using \d+ MB, limit \d+ MB, share 10", sw) is not None))
tl = ask("doas /usr/local/bin/mask truth 400 2>/dev/null | grep -c 'guard |.*stopped' || true", timeout=60) or ""
print(f"INFO: the memory guard stepped in {re.findall(r'\d+', tl)[-1:] or ['?']} time(s) during the stress")
# The rescue key: Ctrl+Alt+Backspace stops every heavy job at once.
ask("doas sh -c '/usr/local/bin/cage new test2 >/dev/null 2>&1; /usr/local/bin/cage run test2 \"while :; do :; done\" >/dev/null 2>&1 &'; sleep 6", timeout=90)
mon("sendkey ctrl-alt-backspace"); time.sleep(4)
rk = ask("doas cat /sys/fs/cgroup/golem/cages/cgroup.procs | wc -l; doas /usr/local/bin/mask truth 30 | grep -c 'rescue key'", timeout=60) or ""
n = re.findall(r"\d+", rk)
musts.append(("the rescue key (Ctrl+Alt+Backspace) stopped every heavy job", len(n) >= 2 and n[-2] == "0" and int(n[-1]) >= 1))
# A laptop without a security chip (this second start has none): it still starts, with the normal start check.
nc = ask("ls /sys/class/tpm 2>/dev/null | wc -l; grep -c mask-checked /run/golem/start-times", timeout=60) or ""
n = re.findall(r"\d+", nc)
musts.append(("a laptop without a security chip still starts (the normal start check only)", len(n) >= 2 and n[-2] == "0" and int(n[-1]) >= 1))
print("\n==== MUST-HAVES (the first flash) ====")
for what, good in musts: print(f"  {'OK' if good else 'FAIL'}  {what}")

# ---- The goal board's speed part ---------------------------------------------------------------------
print("\n==== GOAL BOARD: speed (warnings for now) ====")
for target, value, limit, unit, ok in results:
    print(f"  {'PASS' if ok else 'WARN'}  {target}: {'no answer' if value is None else f'{value:.3f} {unit}'}  (target < {limit} {unit})")
log.close()
mon("quit")
if not all(g for _, g in musts): sys.exit(1)
sys.exit(1 if STRICT and not all(r[4] for r in results) else 0)
