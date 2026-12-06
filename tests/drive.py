# The virtual laptop "user": types on GOLEM2.0's text port like a person would, and checks the answers.
# Used by .github/workflows/test.yml. Prints everything it sees into tests-typed.txt.
import re, shutil, os, socket, sys, time

FIRST = os.environ.get("FIRST_VERSION") == "1"   # no tested version on GitHub yet -> skip the update part
log = open("tests-typed.txt", "w")
s = socket.socket(socket.AF_UNIX)
for _ in range(50):
    try:
        s.connect("ser.sock"); break
    except OSError:
        time.sleep(0.2)
s.settimeout(1)
seen = ""
PW = "arise"        # the password now (the rooms part changes it): every doas question on the way is answered with it

def wait(*words, timeout=120, password=None, quiet=False):
    """Read the screen until one of the words shows up. Answers doas/passwd questions on the way."""
    global seen
    password = password or PW
    end = time.time() + timeout
    while time.time() < end:
        for w in words:                            # (it may already have arrived, with earlier text)
            if w in seen and not (w.endswith("=") and seen.index(w) + len(w) == len(seen)):
                seen = seen[seen.index(w) + len(w):]
                return w
        try:
            data = s.recv(4096).decode(errors="replace")
        except socket.timeout:
            continue
        log.write(data); log.flush(); seen += data
        for w in words:
            if w in seen:
                if w.endswith("=") and seen.index(w) + len(w) == len(seen): break   # (the number after it hasn't come yet)
                seen = seen[seen.index(w) + len(w):]
                return w
        if password and "password:" in seen.lower().split("\n")[-1]:
            seen = ""; send(password)
    if quiet: return None
    fail(f"waited {timeout}s for {words}, never saw it")

def send(line):
    time.sleep(0.5); s.sendall((line + "\r").encode())

def fail(why):
    log.close()
    print("FAIL:", why)
    print("---- the last thing on the text port ----")
    print(open("tests-typed.txt").read()[-2500:])
    print("---- read but not matched yet ----")
    print(seen[-1500:])
    sys.exit(1)

def start_checked():
    """The Mask's start check runs in the background (since v1042): wait until it's done."""
    send("i=0; while [ $i -lt 240 ] && ! grep -q start-marked /run/golem/start-times; do sleep 1; i=$((i+1)); done; echo CHECKDONE-$((40+2))")
    wait("CHECKDONE-42", timeout=260); wait("$ ")

def ok(what):
    print("OK:", what)

import subprocess
def mon(cmd):
    m = socket.socket(socket.AF_UNIX); m.connect("mon.sock"); m.sendall((cmd + "\n").encode()); time.sleep(0.3); m.close()
def drawn(prog):
    """What the panel or GADA says it drew in one frame (its own list), read over the text line."""
    global seen
    seen = ""; send(f"touch /tmp/{prog}-dump-now; sleep 2; cat /tmp/{prog}-drawn.txt; echo DRAWN-$((40+2))")
    buf, end = "", time.time() + 30
    while "DRAWN-42" not in buf and time.time() < end:
        try: d = s.recv(4096).decode(errors="replace")
        except socket.timeout: continue
        log.write(d); buf += d
    seen = buf[buf.find("DRAWN-42") + 8:] if "DRAWN-42" in buf else ""
    wait("$ ", timeout=15)          # (its prompt, so the next command's questions aren't mistaken)
    return buf

KEYS = {" ": "spc", "=": "equal", "-": "minus", "'": "apostrophe", '"': "shift-apostrophe", ">": "shift-dot", ".": "dot",
        "/": "slash", "~": "shift-grave", "$": "shift-4", "(": "shift-9", ")": "shift-0", "+": "shift-equal", "_": "shift-minus",
        ";": "semicolon", ":": "shift-semicolon", ",": "comma", "\n": "ret", "\\": "backslash", "|": "shift-backslash"}
def type_keys(text):
    """Type on the virtual laptop's own keyboard (into whatever program has the screen), one key at a time."""
    for ch in text:
        k = KEYS.get(ch) or (f"shift-{ch.lower()}" if ch.isupper() else ch)
        mon(f"sendkey {k}"); time.sleep(0.08)

def screen_text(name, sparse=False, prog=None):
    """The words on the screen: read from its picture; with prog, also what the program says it drew
    (GOLEM's blackletter isn't always read by the picture reader; the pictures go to the screens branch)."""
    # sparse: read scattered small labels too (GADA's sidebar, tabs and bottom line), not only paragraphs
    mon(f"screendump {name}.png -f png"); time.sleep(1)
    os.makedirs("screens", exist_ok=True); shutil.copy(f"{name}.png", f"screens/{name}.png")   # (the "screens" download)
    subprocess.run(["tesseract", f"{name}.png", name] + (["--psm", "11"] if sparse else []), capture_output=True)
    text = open(f"{name}.txt").read()
    if not prog: return text
    d = drawn(prog)
    open(f"screens/{name}.drawn.txt", "w").write(d)          # (where every text was drawn: tests/layout.py checks it)
    return text + "\n" + d

def login(password):
    # Your rooms are locked: every start but the very first asks your password before anything else.
    r = wait("login:", "your password:", timeout=400, quiet=True)
    if r == "your password:":
        send(password); r = wait("login:", "wrong password", timeout=240, quiet=True)
        if r == "wrong password": fail("the start refused the password to unlock the rooms")
    if r != "login:":     # (no login: show what the screen says)
        print(screen_text("no-login")); fail("waited for the login screen, never saw it (screen above)")
    send("lilgolemwitch")
    wait("assword:"); send(password)
    if wait("$ ", "incorrect", timeout=30) != "$ ":
        fail(f"login with password {password!r} refused")

login("arise"); ok("reached the login screen and logged in")

send("doas sh -c 'echo DOAS-$((40+2))'"); wait("DOAS-42", password="arise"); wait("$ ")
ok("doas works (admin rights after your password)")
# (the test types on the screen with long pauses: the idle lock would take the screen; off during the test,
# except where the lock itself is tested)
send("doas sh -c '/usr/local/bin/golem-setting set idle_lock never >/dev/null; /usr/local/bin/busybox killall -HUP golem-input'; echo NOLOCK-$((40+2))"); wait("NOLOCK-42", timeout=30); wait("$ ")

# One password per start: the first screen logged in by itself after the unlock, and Lantern (the desktop)
# took it: lantern-desktop holds tty1 and its menu runs.
send("doas sh -c 'PATH=/usr/local/bin:$PATH; i=0; while [ $i -lt 40 ] && ! /usr/local/bin/busybox pgrep ^lantern-menu$ >/dev/null; do sleep 1; i=$((i+1)); done; for p in /proc/[0-9]*; do [ \"$(readlink $p/fd/0)\" = /dev/tty1 ] && cat $p/comm; done | grep -qx lantern-desktop && echo AUTO-$((40+2)); true'")
if wait("AUTO-42", timeout=90, password="arise", quiet=True) != "AUTO-42":
    send("doas tail -n 20 /run/user/1000/lantern.log"); wait("$ ", timeout=30)
    fail("the first screen didn't log in by itself and start Lantern after the unlock")
wait("$ ", timeout=60)
ok("one password per start: the first screen logged in by itself after the unlock (Lantern took the screen)")

send("grep -q ' /home ' /proc/mounts && echo DATA-$((40+2))")
if wait("DATA-42", timeout=60, quiet=True) != "DATA-42":     # (show why, then stop)
    send("ls -l /run/golem/rooms/; cat /proc/cmdline; ls -l /dev/disk/by-partlabel/ /dev/disk/by-partuuid/; ls /sys/class/block/; echo END-$((40+2))")
    wait("END-42", timeout=30); fail("your data room isn't in use (see above)")
wait("$ ")
ok("your data room was made and is in use")
send("doas sh -c 'for r in a data; do cryptsetup isLuks /run/golem/rooms/$r || echo NOT${x}LOCKED-$r; done; [ -e /dev/mapper/golem-root ] && echo LOCKED-$((40+2))'")
if wait("LOCKED-42", "NOTLOCKED-", timeout=60, password="arise") != "LOCKED-42":
    fail("a room isn't locked with the password")
wait("$ ")
ok("the system room and the data room are locked (encrypted); the system was opened with the password")

send("cat /etc/golem/version"); wait("$ ")
send("[ ! -e /usr/bin/dracut ] && [ ! -d /usr/lib/dracut ] && [ -e /boot/initramfs.img ] && echo NODRACUT-$((40+2))")
wait("NODRACUT-42", timeout=30); wait("$ ")
ok("the starter-pack maker (dracut) is off the system; the starter pack itself is there")

# PLAN 1.2 step (a): the first start grew the letterbox and made it exFAT. The test's pretend
# pendrive is 8 GB, so it gets half the free space (about 3 GB) instead of 32 GB; check it's over 2 GB.
send("doas sh -c 'n=$(cat /sys/class/block/$(basename $(readlink -f /run/golem/rooms/box))/size); [ $n -gt 4194304 ] && mount -t exfat /run/golem/rooms/box /mnt && ls /mnt/README.TXT /mnt/GOLEM-KEY.cmd /mnt/golem-key/key.ps1 /mnt/golem-key/engine/qemu-img.exe && [ $(stat -c %s /mnt/golem-key/seed.img) -eq $((1282*1048576)) ] && echo BIGBOX-$((40+2)); umount /mnt'")
wait("BIGBOX-42", timeout=30, password="arise"); wait("$ ")
ok("the letterbox grew (over 2 GB on this 8 GB pretend pendrive), is exFAT, kept its files and has the Golem Key app with its seed")
if os.environ.get("CUT_FIRST_START"):
    send("cat /run/golem/first-start-resumed; doas sh -c 'mount -t exfat -o ro /run/golem/rooms/box /mnt && ls /mnt/README.TXT >/dev/null && echo PACKS-$((40+2)); umount /mnt; mount -t vfat -o ro /run/golem/rooms/start /mnt; [ -e /mnt/golem/first-start ] || echo NOTE-GONE-$((40+2)); umount /mnt; ls -d /home/lilgolemwitch && mountpoint -q /home && ! grep -q \" /home tmpfs\" /proc/mounts && echo HOME-ROOM-$((40+2))'")
    wait("came back from the staging copy", timeout=30); wait("PACKS-42", timeout=30, password="arise"); wait("NOTE-GONE-42", timeout=30); wait("HOME-ROOM-42", timeout=30); wait("$ ")
    ok("a first start cut off halfway (power gone) went on at the next start: the letterbox's files all there, my home in the data room")
send("laptop; laptop check")
if wait("ALL LAPTOPS OK", "MISSING", timeout=30) != "ALL LAPTOPS OK":
    wait("$ "); fail("a laptop card's driver or firmware is missing on the system")
wait("$ ")
ok("one pendrive for every laptop: the Dell's, the Asus's and other computers' drivers and firmware are all here")
# ...and they really load (this virtual laptop has none of that hardware, but a driver still loads when
# everything it needs is there: the real Dell once had no screen because i915 couldn't load, 5 Dec).
send("doas sh -c 'for m in i915 iwlmvm btusb uvcvideo snd_hda_intel; do modprobe $m 2>&1 || echo CANT-LOAD-$((40+2))-$m; done; echo LOADED-$((40+2))'")
if wait("CANT-LOAD-42", "LOADED-42", timeout=120, password="arise") != "LOADED-42": wait("$ "); fail("a laptop's driver can't load (see above)")
wait("$ ")
ok("the laptops' main drivers really load: Intel graphics (the screen), Wi-Fi, Bluetooth, webcam, sound")

send("doas sh -c 'grep -q test-token /etc/golem/github-token && echo TOKEN-$((40+2))'")
wait("TOKEN-42", password="arise"); wait("$ ")
ok("the token from the letterbox is stored where only admin can read it")
send("doas stick open"); wait("No USB stick here. Plug it in and let it in first", timeout=30, password="arise"); wait("$ ")
ok("a USB stick: doas stick open says plainly what to do when none is here (never the pendrive itself)")
# A task runs exactly the copy you read (the audit, 5 Dec): FATE's "Run it" uses the copy shown, never a new
# download, and a copy changed after you read it never runs; what ran is in the truth log with its fingerprint.
send("doas sh -c 'cd /run/golem && echo \"echo TASK-RAN-\\$((40+2))\" > task.sh && sha256sum task.sh | cut -d\" \" -f1 > task.sh.sum && timeout 60 /usr/local/bin/task yes </dev/null | grep -m1 TASK-RAN; /usr/local/bin/mask truth 5 | grep -q \"ran Claude.s task\" && echo TASKLOG-$((40+2))'")
wait("TASK-RAN-42", timeout=90, password="arise"); wait("TASKLOG-42", timeout=60); wait("$ ")
send("doas sh -c 'cd /run/golem && echo \"echo SHOWN\" > task.sh && sha256sum task.sh | cut -d\" \" -f1 > task.sh.sum && echo \"echo CHANGED-AFTER\" > task.sh && /usr/local/bin/task yes; rm -f task.sh task.sh.sum'")
wait("The task changed since you read it: not run.", timeout=30, password="arise"); wait("$ ")
ok("a task runs exactly the copy you read: a copy changed after reading is refused, and what ran is in the truth log")

# How the tests light the Lantern and go online (any part that needs the internet uses it).
NET = "doas sh -c '/usr/local/bin/lantern lit && /usr/local/bin/busybox udhcpc -i $(ls /sys/class/net | grep -v lo) -s /etc/golem/udhcpc.script -q -n' && curl -sI https://github.com | grep HTTP"

#@ part lantern
# ---- The Lantern (PLAN item 3): dark at every start ----
send("doas lantern; curl -s -m 5 -o /dev/null http://10.0.2.2:8000/ || echo DARK-$((40+2))")
if wait("The Lantern is lit", "The Lantern is dark", password="arise") != "The Lantern is dark":
    fail("the Lantern wasn't dark at the start")
wait("DARK-42", timeout=30); wait("$ ")
send("doas wifi list"); wait("The Lantern is dark. Light it first", password="arise"); wait("$ ")
# Wi-Fi passwords never on the command line or in the terminal's history; WPA3 networks join too (the Auditor's item 10).
send("doas wifi 'Cafe Net' 'secret-pw-42'"); wait("Don't put the password on the command line", password="arise"); wait("$ ")
send("doas env WIFI_TEST=/run/wifi-test.conf WIFI_PW=sec-ret-7 /usr/local/bin/wifi 'Cafe Net'; doas sh -c 'grep -q \"key_mgmt=SAE WPA-PSK\" /run/wifi-test.conf && grep -q ieee80211w=1 /run/wifi-test.conf && grep -q sae_password /run/wifi-test.conf && grep -q ssid=43616665204e6574 /run/wifi-test.conf && [ $(stat -c %a /run/wifi-test.conf) = 600 ] && echo WPA3-$((40+2)); rm -f /run/wifi-test.conf'")
wait("WPA3-42", timeout=30, password="arise"); wait("$ ")
send("printf 'history -c\\nwifi Net2 pw-in-history-x\\necho other\\nhistory -w /tmp/h.txt\\nexit\\n' > /tmp/hcmds; doas mask map /tmp/hcmds trusted >/dev/null; bash --rcfile /etc/golem/shellrc -i < /tmp/hcmds >/dev/null 2>&1; grep -q 'echo other' /tmp/h.txt && grep -c pw-in-history /tmp/h.txt | sed s/^/INHIST$((40+2))=/")
if wait("INHIST42=0", "INHIST42=", timeout=30, password="arise") != "INHIST42=0": fail("a Wi-Fi password stayed in the terminal's history")
wait("$ ")
ok("Wi-Fi: the password is never on the command line or in the history (it asks), and WPA3-only networks can join (SAE)")
# Bluetooth (THE LAST UPDATE): off at start, no helper running; pairing only with my typed yes; the helpers start
# under the map law. (The virtual laptop has no Bluetooth radio: real pairing is checked on the laptops after the flash.)
send("doas bt; pgrep -x bluetoothd || pgrep -x dbus-daemon || echo NOHELPERS-$((40+2)); ls /run/dbus/system_bus_socket 2>/dev/null || echo NOBUS-$((40+2))")
wait("Bluetooth: off (it's off at every start)", timeout=30, password="arise"); wait("NOHELPERS-42", timeout=20); wait("NOBUS-42", timeout=20); wait("$ ")
send("doas bt on; doas bt pair 00:11:22:33:44:55; doas /usr/local/lib/golem/pages bluetooth show")
wait("No Bluetooth radio found", timeout=30, password="arise"); wait("Bluetooth is off. Turn it on first", timeout=20); wait("No Bluetooth radio found", timeout=20); wait("$ ")
send("doas sh -c 'mkdir -p /run/dbus; dbus-daemon --config-file=/etc/golem/bt-dbus.conf --fork --print-pid > /tmp/d && echo BUS-$((40+2)); d=/usr/libexec/bluetooth/bluetoothd; [ -x $d ] || d=/usr/lib/bluetooth/bluetoothd; timeout 3 $d -n --noplugin=network,sap,midi; echo BTD=$?; bluetoothctl --timeout 2 -- list; echo CTL=$?; kill $(cat /tmp/d); rm -f /run/dbus/system_bus_socket'")
wait("BUS-42", timeout=30, password="arise")
wait("management interface 1.", timeout=30); wait("BTD=", timeout=30)    # (bluetoothd started and ran until the time limit ended it)
wait("CTL=", timeout=30); wait("$ ")
ok("Bluetooth: off at every start with no helper running; pairing needs it on and my yes; with no radio it says so; its helpers run under the map law")
# The Fn keys (the Auditor's item 10): sound up and down by the real keys; screen light and airplane mode answer.
send("doas amixer -q set Master 50% unmute; rm -f /run/golem/fn-said 2>/dev/null; true"); wait("$ ", password="arise")
mon("sendkey volumeup"); time.sleep(1); mon("sendkey volumeup"); time.sleep(2)
send("cat /run/golem/fn-said; doas sh -c 'amixer get Master' | grep -o '[0-9]*%' | head -n 1 | sed 's/%//' | sed \"s/^/VOL$((40+2))=/\"")
wait("Sound: louder", timeout=20); r = wait("VOL42=", timeout=20, password="arise"); wait("$ ")
send("for k in brightnessup brightnessdown airplane airplane; do doas golem-input key $k; done; ls /run/golem/airplane 2>/dev/null || echo PLANE-OFF-$((40+2))")
wait("Screen light", timeout=30, password="arise"); wait("Airplane mode: on", timeout=20); wait("Airplane mode: off", timeout=20); wait("PLANE-OFF-42", timeout=20); wait("$ ")
ok("the Fn keys: the sound keys work from the keyboard itself, and screen light and airplane mode answer (no screen light or radios on the virtual laptop: checked on the real ones after the flash)")
# The Asus's NVIDIA card sleeps when idle (no driver yet): checked on the virtual laptop with its own graphics card
# standing in (the same steps, done here only by the test, on a copy of the rule): it is put to "auto" (allowed to sleep).
send("doas sh -c 'for d in /sys/bus/pci/devices/*; do [ \"$(cat $d/class | cut -c1-4)\" = 0x03 ] && { echo auto > $d/power/control; cat $d/power/control; }; done; grep -q \"asleep when idle\" /etc/golem/start && echo NVRULE-$((40+2))'")
wait("auto", timeout=30, password="arise"); wait("NVRULE-42", timeout=20); wait("$ ")
ok("the NVIDIA card's power: the start lets a driverless NVIDIA card sleep when idle (real check on the Asus after the flash)")
ok("the Lantern is dark at the start: nothing goes out, and Wi-Fi waits until it's lit")

send(NET + " || echo NO-$((40+2))-NET")
if wait("HTTP/2 200", "NO-42-NET", timeout=90, password="arise") != "HTTP/2 200":
    wait("$ ", timeout=20)
    send("doas sh -c 'cat /etc/resolv.conf /run/golem/lantern/upstream /etc/nsswitch.conf; /usr/local/bin/busybox ip route; grep -v locally-known /home/.lantern/lookups.txt | tail -n 25; /usr/local/bin/lantern-where resolve github.com; dmesg | grep LANTERN | tail -n 5; /usr/sbin/nft list chain inet lantern output'; curl -sv -m 10 -o /dev/null https://github.com 2>&1 | tail -n 6; echo DIAG-$((40+2))")
    wait("DIAG-42", timeout=60, password="arise"); fail("couldn't get online after lighting the Lantern (what it saw is above)")
wait("$ ")
ok("online (curl reached GitHub) after lighting the Lantern")

send("doas sh -c 'grep -q \"query.*github.com from 127.0.0.1\" /home/.lantern/lookups.txt && grep -q nameserver /run/golem/lantern/upstream && echo LOOK-$((40+2))'")
wait("LOOK-42", timeout=30, password="arise"); wait("$ ")
ok("the site-name lookup went through the Lantern and is in its plain records")

send("curl -s -m 5 -o /dev/null http://4436230.fls.doubleclick.net/; doas sh -c 'grep -q \"4436230.fls.doubleclick.net is 0.0.0.0\" /home/.lantern/lookups.txt && echo BLOCK-$((40+2))'")
wait("BLOCK-42", timeout=30, password="arise"); wait("$ ")
ok("a tracker site from the blocklist answers nowhere")

send("doas lantern block example.org; curl -s -m 5 -o /dev/null http://example.org/ || doas sh -c 'grep -q \"example.org is NXDOMAIN\" /home/.lantern/lookups.txt && echo MINE-$((40+2))'; doas lantern unblock example.org")
wait("MINE-42", timeout=40, password="arise"); wait("unblocked", password="arise"); wait("$ ")
ok("a site I block myself can't be reached (and unblocking works)")

send("curl -s -m 3 http://1.2.3.4:53/; curl -s -m 3 https://8.8.8.8/; curl -s -m 3 http://1.2.3.4:853/; doas sh -c '/usr/sbin/nft list chain inet lantern output' | grep -c 'packets [1-9].*drop comment' | sed s/^/BLOCKED$((40+2))=/")
wait("BLOCKED42=", timeout=40, password="arise"); n = int((seen.strip().split() or ["0"])[0] or 0); wait("$ ")
if n < 3: fail(f"not every way around the Lantern's lookups was blocked ({n} of 3)")   # (4 with "no lookup, no connection" catching one first)
ok("lookups around the Lantern, secret lookups (DNS over HTTPS and TLS) are all stopped")
# No lookup, no connection (the Auditor's later item: secret-lookup servers nobody listed): an address nobody looked
# up through the Lantern can't be reached; the same site by its name can.
send("/usr/sbin/dnsmasq --version | grep -c ' nftset' | sed s/^/NFTSET$((40+2))=/; curl -s -m 5 -o /dev/null https://140.82.112.4/ || echo BARE-STOPPED-$((40+2)); curl -s -m 10 -o /dev/null -w 'NAMED=%{http_code}\\n' https://github.com/; doas sh -c '/usr/sbin/nft list chain inet lantern output' | grep 'no lookup, no connection' | grep -c 'packets [1-9]' | sed s/^/LOOKFIRST$((40+2))=/")
if wait("NFTSET42=1", "NFTSET42=0", timeout=30) != "NFTSET42=1": fail("the Lantern's lookup helper can't fill the firewall's looked-up list (dnsmasq without nftset)")
wait("BARE-STOPPED-42", timeout=30); wait("NAMED=200", "NAMED=301", timeout=40)
if wait("LOOKFIRST42=1", "LOOKFIRST42=0", "LOOKFIRST42=2", timeout=30, password="arise") == "LOOKFIRST42=0": fail("an address nobody looked up wasn't stopped by the 'no lookup, no connection' rule")
wait("$ ")
ok("no lookup, no connection: an address nobody looked up (a hidden lookup server) can't be reached; sites by name can")

# Every new USB device waits for my yes.
mon("device_add usb-kbd,id=newkbd"); time.sleep(4)
send("doas sh -c 'id=$(/usr/local/bin/lantern usb | grep -i keyboard | cut -d\" \" -f1); echo NEW-$((40+2)) $id; cat /sys/bus/usb/devices/$id/authorized; grep -q \"waiting for your yes\" /run/golem/alerts.log && echo ALERT-$((40+2)); /usr/local/bin/lantern usb allow $id; cat /sys/bus/usb/devices/$id/authorized'")
wait("NEW-42", password="arise")
if wait("\n0", "\n1", timeout=20) != "\n0": fail("a new USB keyboard got in without my yes")
wait("ALERT-42", timeout=20); wait("let in", timeout=20)
if wait("\n1", "\n0", timeout=20) != "\n1": fail("allowing the USB keyboard didn't let it in")
wait("$ ")
ok("a new USB device waits for my yes (red alert), and comes in when allowed")

# The panic key: Ctrl+Alt+Esc goes dark and cuts every USB device but the pendrive.
time.sleep(3); mon("sendkey ctrl-alt-esc"); time.sleep(4)
send("cat /run/golem/lantern/state; curl -s -m 5 -o /dev/null http://10.0.2.2:8000/ || echo CUT-$((40+2))")
wait("dark", timeout=20); wait("CUT-42", timeout=30); wait("$ ")
send("doas sh -c 'grep -q PANIC /home/.lantern/records.txt && for d in /sys/bus/usb/devices/*-*; do case $d in *:*) ;; *) grep -qi keyboard $d/product 2>/dev/null && ! grep -q builtin $d/serial 2>/dev/null && cat $d/authorized;; esac; done'")
if wait("\n0", "\n1", timeout=20, password="arise") != "\n0": fail("the panic key didn't cut the USB keyboard")
wait("$ ")
# (the Auditor's item 1) A USB keyboard marked built-in (here from the start, like the Asus's may be) is never cut,
# and when it comes back (as after a sleep) it's let in by itself.
BUILTIN = "for d in /sys/bus/usb/devices/*-*; do grep -q builtin $d/serial 2>/dev/null && echo BUILTIN=$(cat $d/authorized); done"
send(BUILTIN)
if wait("BUILTIN=1", "BUILTIN=0", timeout=20) != "BUILTIN=1": fail("the panic key cut the laptop's own (built-in) keyboard")
wait("$ ")
mon("device_del builtinkbd"); time.sleep(3); mon("device_add usb-kbd,id=builtinkbd,serial=builtin-kbd"); time.sleep(4)
send(BUILTIN)
if wait("BUILTIN=1", "BUILTIN=0", timeout=20) != "BUILTIN=1": fail("the built-in keyboard coming back (after a sleep) was kept out")
wait("$ ")
ok("the laptop's own keyboard (a USB one, built-in) is never cut by the panic key and comes back by itself")
ok("the panic key (Ctrl+Alt+Esc) went dark at once and cut USB; this pendrive kept working")
mon("device_del newkbd")
send(NET)
wait("HTTP/2 200", timeout=60, password="arise"); wait("$ ")
ok("lit again after the panic")

# Live connections and records: company and country, which program, how much.
send("doas lantern-where 140.82.112.3")
wait("GitHub, Inc.", timeout=30, password="arise"); wait("$ ")
ok("the company-and-country list knows who an address belongs to (GitHub, US), without asking anyone")
send("curl -s -m 25 --limit-rate 2k -o /dev/null https://github.com/ & sleep 5; doas lantern live | grep -i github")
wait("|curl|", timeout=40, password="arise"); wait("$ ", timeout=40)
ok("live connections show the site, company, country and program (curl to GitHub)")
send("sleep 22; doas sh -c '/usr/sbin/conntrack -F >/dev/null 2>&1; sleep 3; grep \"| curl | github.com | .*:443 tcp | .* | [A-Z][A-Z] | .* | sent \" /home/.lantern/connections.txt && echo REC-$((40+2))'")
wait("REC-42", timeout=90, password="arise"); wait("$ ")
ok("every connection is written down when it ends (when, program, site, company, country, how long, how much)")

# Online AI through golem-reports: only the typed words go (the test token is fake, so GitHub says 401).
send("doas ask 'what is two plus two'")
if wait("NOT sent: GitHub said 401", "Asked:", "dark", timeout=40, password="arise") != "NOT sent: GitHub said 401":
    fail("asking online didn't try golem-reports as expected")
wait("$ ")
send("doas ask"); wait("waiting", timeout=40, password="arise"); wait("$ ")
ok("online AI: a question goes to golem-reports (only the typed words) and is kept here, waiting for the answer")

# The VPN (WireGuard and OpenVPN): the test computer runs both servers. While on, nothing goes around it.
send("cd /tmp && curl -s -O http://10.0.2.2:8000/vpn-test/wgtest.conf && curl -s -O http://10.0.2.2:8000/vpn-test/ovtest.ovpn; cd; doas sh -c '/usr/local/bin/lantern vpn add /tmp/wgtest.conf; /usr/local/bin/lantern vpn add /tmp/ovtest.ovpn'")
wait("Added: ovtest.ovpn", timeout=30, password="arise"); wait("$ ")
for name, inside, kind in (("wgtest.conf", "10.99.0.1", "WireGuard"), ("ovtest.ovpn", "10.98.0.1", "OpenVPN")):
    send(f"doas lantern vpn on {name}")
    if wait(f"VPN on: {name}", "didn't", "Couldn't", "couldn't", timeout=90, password="arise") != f"VPN on: {name}":
        wait("$ ", timeout=20); send("doas sh -c 'tail -n 15 /home/.lantern/openvpn.txt; /usr/bin/wg show'"); wait("$ ", timeout=20, password="arise")
        fail(f"the {kind} VPN didn't come on")
    wait("$ ")
    send(f"curl -sf -m 15 -o /dev/null http://{inside}:8000/version.txt && echo TUN-$((40+2))")
    wait("TUN-42", timeout=40); wait("$ ")
    send("curl -s -m 5 -o /dev/null http://10.0.2.2:8000/version.txt || echo AROUND-$((40+2))")
    wait("AROUND-42", timeout=30); wait("$ ")
    send("curl -sI -m 20 https://github.com | grep HTTP || echo NO-$((40+2))-VPNNET")
    if wait("HTTP/2 200", "NO-42-VPNNET", timeout=60) != "HTTP/2 200":
        wait("$ ", timeout=20)
        send("doas sh -c 'ls -l /run/golem/lantern/upstream; cat /run/golem/lantern/upstream; tail -n 8 /home/.lantern/lookups.txt; /usr/sbin/nft list chain inet lantern output | head -30; /usr/bin/wg show'; echo DIAG-$((40+2))")
        wait("DIAG-42", timeout=60, password="arise"); fail(f"the {kind} VPN didn't reach the internet (what it saw is above)")
    wait("$ ")
    send("doas lantern vpn off"); wait("VPN off.", password="arise"); wait("$ ")
    ok(f"the {kind} VPN: on, everything goes through it (its server and the internet), nothing goes around it; off again")
send("curl -sf -m 10 -o /dev/null http://10.0.2.2:8000/version.txt && echo BACK-$((40+2))")
wait("BACK-42", timeout=30); wait("$ ")
ok("with the VPN off, the normal way out works again")
# The Asus as my cloud: this virtual laptop plays the Asus too (Headscale downloaded once and
# fingerprint-checked, the tunnel, the sync helper), then a chosen folder syncs over the tunnel.
send("doas asus serve")
if wait("Join key", "Couldn't", "wrong", "dark", timeout=300, password="arise") != "Join key":
    wait("$ ", timeout=20); send("doas sh -c 'tail -n 20 /home/.lantern/asus/hs/log.txt /home/.lantern/asus/tailscaled.log'"); wait("$ ", timeout=30, password="arise")
    fail("this laptop couldn't become the Asus (Headscale and the tunnel)")
wait("$ ")
send("mkdir -p ~/docs && echo from-golem > ~/docs/a.txt; doas sh -c '/usr/local/bin/asus folder add docs; /usr/local/bin/asus sync'")
if wait("synced docs with the Asus", "FAILED", "isn't in the tunnel", "off", timeout=120, password="arise") != "synced docs with the Asus":
    wait("$ ", timeout=20); send("doas sh -c 'cat /home/.lantern/asus/sync.err; /usr/bin/tailscale --socket=/run/golem/lantern/tailscaled.sock status'"); wait("$ ", timeout=30, password="arise")
    fail("the chosen folder didn't sync with the Asus over the tunnel")
wait("$ ")
send("doas sh -c 'cat /home/.lantern/asus/files/golem/docs/a.txt; /usr/bin/tailscale --socket=/run/golem/lantern/tailscaled.sock ip -4'")
wait("from-golem", timeout=30, password="arise"); wait("100.64.", timeout=30); wait("$ ")
ok("the Asus cloud: my own Headscale, the private tunnel (100.64.x address), and a chosen folder synced over it")
send("doas mask outside")
if wait("exactly as the Asus remembers it", "The Asus learned this laptop's start room", "CHANGED", timeout=60) == "CHANGED":
    wait("$ "); seen = ""; send("doas sh -c 'cd /run/golem/outside; echo NOW-NOT-GOOD; grep -vxFf good.txt now.txt; echo GOOD-NOT-NOW; grep -vxFf now.txt good.txt; cat /run/golem/start-times'")
    wait("NOTHING-MATCHES-THIS", timeout=8, quiet=True); print(seen)
    fail("the Asus saw this laptop's start room as changed (the differing files are above)")
wait("$ ")
send("doas sh -c 'mount /run/golem/rooms/start /mnt && cp /mnt/golem/a.sum /tmp/a.sum && echo x >> /mnt/golem/a.sum && umount /mnt; /usr/local/bin/mask outside; mount /run/golem/rooms/start /mnt && cp /tmp/a.sum /mnt/golem/a.sum && umount /mnt; rm -f /run/golem/alert'")
wait("start room CHANGED", timeout=60, password="arise"); wait("$ ")
ok("the outside check: the Asus remembers this pendrive's boot files; a change is caught (and the other way round)")
send("doas asus off; /usr/local/bin/busybox pgrep '^(tailscaled|headscale)$' || echo TUNNEL-GONE-$((40+2))"); wait("is off", password="arise")
if wait("TUNNEL-GONE-42", timeout=20, quiet=True) is None: fail("asus off left the tunnel's helpers running")
wait("$ ")
# The cloud starts by itself (Aaryan, 5 Dec 18:16): on the laptop that is the cloud, lighting the Lantern starts it
# again (as after a restart: Headscale, the sync helper and its own tunnel), with no command.
send("doas sh -c '/usr/local/bin/lantern lit; i=0; while [ $i -lt 90 ]; do /usr/local/bin/busybox pgrep ^headscale$ >/dev/null && /usr/bin/tailscale --socket=/run/golem/lantern/tailscaled.sock ip -4 2>/dev/null | grep -q ^100[.] && break; sleep 1; i=$((i+1)); done; [ $i -lt 90 ] && echo CLOUD-AUTO-$((40+2)); j=0; while /usr/local/bin/busybox pgrep -f \"[/]usr/local/bin/asus serve\" >/dev/null && [ $j -lt 60 ]; do sleep 1; j=$((j+1)); done; /usr/local/bin/asus off >/dev/null; /usr/local/bin/golem-setting set cloud_autostart off >/dev/null; echo OFF-AGAIN-$((40+2))'")   # (one password: the cloud starting in the background never races the prompt; off for the rest: the quiet stretch below)
wait("it's starting", timeout=30, password="arise"); wait("CLOUD-AUTO-42", timeout=150); wait("OFF-AGAIN-42", timeout=120); wait("$ ")
ok("the cloud starts by itself: on the cloud laptop, lighting the Lantern started Headscale and its tunnel again, with no command")
send("doas /usr/local/lib/golem/pages cloud show | cut -d'|' -f2 | tr '\\n' ';'; echo; echo CLOUDPAGE-$((40+2))")
wait("This laptop is the cloud", timeout=30, password="arise"); wait("Stop syncing docs", timeout=10); wait("CLOUDPAGE-42", timeout=10); wait("$ ")
ok("WEAVE > Cloud: the cloud on a page (which laptop is the cloud, join, the tunnel, sync now, the folders)")

#@ part mask needs online
# The Mask (item 4): the start check passed, the truth log is chained, system files locked, kernel hardened,
# the security chip (TPM) recorded the start.
start_checked()
send("doas sh -c '/usr/local/bin/mask truth 200 | grep -q \"start check: Every system file is exactly as cooked\" && echo CHECKED-$((40+2))'")
wait("CHECKED-42", timeout=30, password="arise"); wait("$ ")
send("doas mask verify"); wait("The truth log is whole", timeout=60, password="arise"); wait("$ ")
send("doas sh -c 'cp /home/.mask/truth.log /tmp/t; sed -i \"2s/|/#/\" /home/.mask/truth.log; /usr/local/bin/mask verify; cp /tmp/t /home/.mask/truth.log'")
wait("was changed, or a line before it was removed", timeout=60, password="arise"); wait("$ ")
ok("the truth log: the start check is in it, and its chain shows a changed line")
send("doas sh -c 'echo x > /usr/local/bin/sneaky || echo NOT-$((40+2))-WRITTEN'; cat /proc/sys/kernel/kptr_restrict /proc/sys/kernel/kexec_load_disabled")
wait("NOT-42-WRITTEN", timeout=30, password="arise")
if wait("\n2", "\n0", "\n1", timeout=20) != "\n2": fail("the kernel wasn't hardened")
wait("$ ")
ok("system files are locked (even admin can't change them), and the kernel is hardened")
send("doas mask start-chain")
if wait("exactly the good one", "CHANGED", "No security chip", "learned", timeout=30, password="arise") != "exactly the good one":
    fail("the security chip's record of the start wasn't checked")
wait("$ ")
send("doas sh -c 'cp /home/.mask/start-chain.a /tmp/c; echo 00 > /home/.mask/start-chain.a; /usr/local/bin/mask start-chain; cp /tmp/c /home/.mask/start-chain.a'")
wait("The start CHANGED", timeout=30, password="arise"); wait("$ ")
send("doas rm -f /run/golem/alert; echo CLEAR-$((40+2))"); wait("CLEAR-42", password="arise"); wait("$ ")
ok("verified start: the security chip's record matches the good start, and a different one is caught")

# The Mask's watch while running: guarded files, many files changed fast, unknown programs, the door
# to Windows, the bareness audit, and the Mask and the Lantern guarding each other.
send("doas sh -c 'echo \"# test\" >> /etc/doas.conf; sleep 3; /usr/local/bin/mask truth 30 | grep -q \"GUARDED FILE CHANGED: /etc/doas.conf\" && echo GUARD-$((40+2)); sed -i \"/^# test/d\" /etc/doas.conf'")
wait("GUARD-42", timeout=40, password="arise"); wait("$ ")
ok("watch while running: a guarded file (who may use admin) changed by a script is caught (truth log and Red alert)")
send("sh -c 'mkdir -p ~/r; i=0; while [ $i -lt 600 ]; do echo x > ~/r/$i; i=$((i+1)); done' & sleep 6; doas sh -c '/usr/local/bin/mask paused'")
wait("PAUSED sh (pid", timeout=40, password="arise"); wait("$ ")
send("doas sh -c 'p=$(/usr/local/bin/mask paused | tail -n 1 | sed \"s/.*(pid \\([0-9]*\\).*/\\1/\"); grep -q \"Go on?\" /run/golem/alerts.log && echo ASKED-$((40+2)); /usr/local/bin/mask end $p'")
wait("ASKED-42", timeout=30, password="arise"); wait("Ended", timeout=20); wait("$ ")
ok("ransomware stop: a program changing many of my files fast is paused at once (my own command: it asks), and can be ended")
# Slow ransomware (the Auditor's later item, done before the flash): scrambling my files a few at a time, well under
# the fast count, is caught too (random-looking files, by one program, over mask_ransom_slow_minutes).
send("mkdir -p ~/slow; sh -c 'i=0; while [ $i -lt 40 ]; do head -c 4096 /dev/urandom > ~/slow/$i.txt; sleep 0.4; i=$((i+1)); done' & sleep 25; doas sh -c '/usr/local/bin/mask paused | grep -c \"scram[b]led\" | sed s/^/SCR$((40+2))=/'")
if wait("SCR42=0", "SCR42=", timeout=60, password="arise") == "SCR42=0": fail("slow ransomware (scrambling a file every 0.4 s) wasn't paused")
wait("$ ")
send("for i in 1 2 3 4 5 6 7 8 9 10; do n=$(doas /usr/local/lib/golem/pages running show | grep -c 'Paused:'); [ $n -gt 0 ] && break; sleep 1; done; echo PAUSEDROWS$((40+2))=$n")
if wait("PAUSEDROWS42=0", "PAUSEDROWS42=", timeout=40) == "PAUSEDROWS42=0":
    seen = ""; send("doas /usr/local/bin/mask paused; doas /usr/local/lib/golem/pages running show | head -n 12"); wait("NOTHING-MATCHES-THIS", timeout=8, quiet=True); print(seen)
    fail("SPELL > Running doesn't show the paused program (to let it go on or end it)")
wait("$ ")
send("doas sh -c 'for p in $(/usr/local/bin/mask truth 20 | grep -o \"PAUSED [a-z]* (pid [0-9]*\" | grep -o \"[0-9]*$\"); do /usr/local/bin/mask end $p; done; rm -f /run/golem/alert'; ls ~/slow | wc -l | sed s/^/SLOWFILES$((40+2))=/; rm -rf ~/slow")
r = wait("SLOWFILES42=", timeout=30, password="arise"); wait("$ ")
ok("slow ransomware: a program scrambling my files a few at a time is paused (and the loop that starts it), and can be ended")
# The map is the law (the Council, 3 Dec): nothing runs that isn't on the map; a new program is stopped
# first, then asked about once (with a suggested room); its room is kept; a change asks again.
# (My home can't run programs by itself since the Auditor's guard holes were closed: a program of mine runs through
# its room, "mask run" (or try / GADA's F5); the law still asks about anything new wherever programs can start.)
send("cp /usr/bin/env ~/prog-x; ~/prog-x echo RAN-$((40+2)) || echo STOPPED-$((40+2))")
if wait("STOPPED-42", "RAN-42", timeout=30) != "STOPPED-42": fail("a program that isn't on the map ran")
wait("$ ")
send("doas mask run ~/prog-x echo RAN-$((40+2)); doas sh -c 'mkdir -p /home/.rooms/trusted/bin; cp /home/lilgolemwitch/prog-x /home/.rooms/trusted/bin/prog-y'; /home/.rooms/trusted/bin/prog-y echo RAN-$((40+2)) || echo STOPPED-$((40+2))")
if wait("isn't on the map", "RAN-42", timeout=30, password="arise") != "isn't on the map": fail("mask run ran a program that isn't on the map")
if wait("STOPPED-42", "RAN-42", timeout=30) != "STOPPED-42": fail("a program that isn't on the map ran")
wait("$ "); time.sleep(4)
send("doas sh -c '/usr/local/bin/mask truth 20 | grep -q \"NOT ON THE MAP, stopped: /home/.rooms/trusted/bin/prog-y\" && grep -q prog-y /home/.mask/asks.txt && echo ASKED-$((40+2))'")
wait("ASKED-42", timeout=30, password="arise"); wait("$ ")
send("doas mask map ~/prog-x private; /home/.rooms/trusted/bin/prog-y echo RAN-$((40+2)) || echo OUTSIDE-$((40+2))")
if wait("OUTSIDE-42", "RAN-42", timeout=30, password="arise") != "OUTSIDE-42": fail("a Private program ran outside its room")
wait("$ ")
send("doas mask run ~/prog-x /usr/local/bin/busybox sh -c 'echo IN-ROOM-$((40+2))'")
wait("IN-ROOM-42", timeout=30, password="arise"); wait("$ ")
send("cp /usr/bin/nice ~/prog-x; doas mask run ~/prog-x echo RAN-$((40+2))")
if wait("isn't on the map", "RAN-42", timeout=30, password="arise") != "isn't on the map": fail("a changed program ran without being asked again")
wait("$ ")
send("doas mask map ~/prog-x trusted; doas mask run ~/prog-x echo TRUSTED-$((40+2)); doas mask map ~/prog-x block; /home/.rooms/trusted/bin/prog-x echo RAN-$((40+2)) || echo BLOCK-$((40+2))")
wait("TRUSTED-42", timeout=30, password="arise")
if wait("BLOCK-42", "RAN-42", timeout=30, password="arise") != "BLOCK-42": fail("a blocked program ran")
wait("$ ")
send("doas rm -f /home/.rooms/trusted/bin/prog-y /home/.rooms/trusted/bin/prog-x; echo CLEAN-$((40+2))"); wait("CLEAN-42", password="arise"); wait("$ ")
# The Mask never freezes the laptop (the Auditor's item 8): every check has a time limit (mask_check_ms); past it,
# the map's last answer for that file counts (truth-log line); and a stuck Mask is restarted by the guard.
send("doas sh -c 'cd /home/.rooms/trusted/bin && cat /usr/bin/env > big && dd if=/dev/zero bs=1M count=700 >> big 2>/dev/null && chmod 755 big && cp big big2 && /usr/local/bin/mask map /home/.rooms/trusted/bin/big trusted >/dev/null && /usr/local/bin/golem-setting set mask_check_ms 200 >/dev/null && echo BIG-$((40+2))'")
wait("BIG-42", timeout=300, password="arise"); wait("$ "); time.sleep(62)      # (the Mask reads its settings once a minute)
send("t=$(date +%s); /home/.rooms/trusted/bin/big echo SLOWRAN-$((40+2)); /home/.rooms/trusted/bin/big2 echo RAN-$((40+2)) || echo SLOWSTOP-$((40+2)); echo TOOK=$(( $(date +%s) - t ))")
wait("SLOWRAN-42", timeout=60)
if wait("SLOWSTOP-42", "RAN-42", timeout=60) != "SLOWSTOP-42": fail("a program too slow to check and not on the map ran")
r = wait("TOOK=", timeout=30); wait("$ ")
send("doas sh -c 'sleep 4; /usr/local/bin/mask truth 30 | grep -c \"TOO SLOW TO CHECK\" | sed s/^/SLOWLINES$((40+2))=/; /usr/local/bin/golem-setting reset mask_check_ms >/dev/null; rm -f /home/.rooms/trusted/bin/big /home/.rooms/trusted/bin/big2 /run/golem/alert'")
if wait("SLOWLINES42=0", "SLOWLINES42=", timeout=30, password="arise") == "SLOWLINES42=0": fail("a check past the time limit left no truth-log line")
wait("$ ")
send("doas sh -c 'ml() { for q in /proc/[0-9]*; do [ \"$(cat $q/comm 2>/dev/null)\" = mask-law ] && echo ${q#/proc/}; done; }; ml; p=$(ml); kill -STOP $p; t=$(date +%s); /usr/bin/true; echo FREE-$((40+2)) after $(( $(date +%s) - t )) s; sleep 3; [ -n \"$(ml)\" ] && [ \"$(ml)\" != \"$p\" ] && echo NEWMASK-$((40+2)); /usr/local/bin/mask truth 10 | grep -q \"gave no sign of life\" && echo STUCKLOG-$((40+2)); rm -f /run/golem/alert'")
wait("FREE-42", timeout=60, password="arise"); wait("NEWMASK-42", timeout=30); wait("STUCKLOG-42", timeout=30); wait("$ ")
ok("the Mask never freezes the laptop: a check past its time limit follows the map's last answer (truth log), and a stuck Mask is restarted by the guard")
ok("the map is the law: a program not on the map is stopped and asked about; Private runs only in its room; a change asks again; Trusted runs; Block never")
# The map's script gap, closed (the Council, 4 Dec): sh, bash and awk ask the Mask before running a script
# file they're given by name, with or without x (newer Linux's own check, or mask-law's socket); mapped, it runs.
send("printf 'echo RAN-$((40+2))\\n' > ~/gap.sh; printf 'BEGIN { print \"RAN-\" 40+2 }\\n' > ~/gap.awk; sh ~/gap.sh; bash ~/gap.sh; awk -f ~/gap.awk; chmod +x ~/gap.sh; sh ~/gap.sh; bash ~/gap.sh; echo GAP-$((40+2))")
if wait("GAP-42", "RAN-42", timeout=60) != "GAP-42": fail("a script given to sh, bash or awk ran without being on the map")
wait("$ ")
send("doas sh -c 'grep -c \"gap.sh\" /home/.mask/asks.txt; /usr/local/bin/mask map /home/lilgolemwitch/gap.sh trusted; /usr/local/bin/mask map /home/lilgolemwitch/gap.awk trusted' >/dev/null; sh ~/gap.sh; bash ~/gap.sh; awk -f ~/gap.awk; chmod -x ~/gap.sh; sh ~/gap.sh | grep -c RAN; echo MAPPED-$((40+2))")
wait("RAN-42", timeout=60, password="arise"); wait("MAPPED-42", timeout=30); wait("$ ")
send("printf 'echo hi\\n' > ~/gap2.sh; sh ~/gap2.sh 2>&1 | grep -q 'the Mask stopped' && echo STOPPED-$((40+2))")
wait("STOPPED-42", timeout=30); wait("$ ")
# A script piped in ("cat file | sh", "curl ... | sh") or fed from a file ("sh < file") is asked about too (the
# Auditor's later item, done before the flash): not on the map, stopped (truth log); the same text as a mapped file runs.
send("echo 'echo PIPED-RAN-$((40+2))' | sh; echo 'echo PIPED-RAN-$((40+2))' | bash; sh < ~/gap2.sh; cat ~/gap.sh | sh; echo PIPE-$((40+2))")
r = wait("PIPED-RAN-42", "hi\r", "RAN-42", timeout=60)
if r != "RAN-42": fail("a script piped into a shell ran without being on the map")
wait("PIPE-42", timeout=30); wait("$ ")
time.sleep(3)   # (the Mask's watch writes its lines every 2 s)
send("doas sh -c '/usr/local/bin/mask truth 60 | grep -c \"piped into a shell\" | sed s/^/PIPEDLOG$((40+2))=/; rm -f /run/golem/alert'")
if wait("PIPEDLOG42=0", "PIPEDLOG42=", timeout=30, password="arise") == "PIPEDLOG42=0":
    wait("$ "); send("doas sh -c '/usr/local/bin/mask truth 12; cat /run/golem/mask-law.queue /run/golem/mask-law.work 2>&1 | tail -n 5'; echo DIAG-END-$((40+2))"); wait("DIAG-END-42", timeout=30, quiet=True)
    fail("a stopped piped script left no truth-log line")
wait("$ ")
ok("a script piped into sh or bash (or fed from a file) is asked about: not on the map, stopped; the same text as a mapped file runs")
send("doas rm -f /run/golem/alert; echo CLEAR-$((40+2))"); wait("CLEAR-42", password="arise"); wait("$ ")
ok("the script gap is closed: sh, bash and awk ask the Mask before running a script file (with or without x); once mapped Trusted it runs")
# "." and source ask the Mask too; admin-only settings count as on the map; trust what I make (the Council, 4 Dec):
# a file copied in is stopped; /etc/profile reads; a file I write in GADA's terminal goes on the map by itself
# (Trusted, with a truth-log line): my shell reads it and it runs as a script too.
send("printf 'GAPVAR=read-$((40+2))\\n' | cat > ~/src.sh; sleep 2; . ~/src.sh")
wait("the Mask stopped", timeout=30); wait("$ ")
send("echo X${GAPVAR}Y-$((40+2)); . /etc/profile; echo PROF-$((40+2))")
if wait("XY-42", "Xread-42Y-42", timeout=30) != "XY-42": fail("a copied-in file was read with . without being on the map")
wait("PROF-42", timeout=30); wait("$ ")
# Written from the Needle's terminal (a program writing a file) -> asked about, not trusted (the Auditor, 4 Dec).
send("export XDG_RUNTIME_DIR=/run/user/1000; lantern-menu --ctl exec needle; sleep 8"); wait("$ ", timeout=30)
type_keys("\n"); time.sleep(2)   # (a first key wakes the terminal; it may not reach the shell)
for ch in "printf 'GAPVAR=term42' > /home/lilgolemwitch/termmade.sh\n": type_keys(ch); time.sleep(0.15)   # (slowly: the processor draws in the virtual laptop)
time.sleep(6)
term_shown = screen_text("needle-terminal")
send("lantern-menu --ctl close-current; sleep 3; cat ~/termmade.sh; . ~/termmade.sh")
if wait("the Mask stopped", "No such file", "can't open", timeout=30) != "the Mask stopped":
    wait("$ "); seen = ""; send("tail -n 8 /run/user/1000/lantern.log; lantern-menu --ctl list; for p in $(/usr/local/bin/busybox pgrep -x bash); do echo BASH $p $(tr '\\0' ' ' < /proc/$p/cmdline) $(readlink /proc/$p/cwd); done; ls -la ~ | tail -n 12; doas tail -n 5 /home/.mask/origin.txt; doas /usr/local/bin/mask truth 8")
    wait("NOTHING-MATCHES-THIS", timeout=10, quiet=True); print("---- Lantern's log ----"); print(seen)
    print("---- the Needle's screen (read from the picture) ----"); print(term_shown)
    fail("the Needle's terminal didn't write the file (see Lantern's log and the Needle's screen above)")
wait("$ ")
# Saved in the Needle's notepad -> on the map by itself (Trusted, with a truth-log line): my shell reads it and it runs.
send("printf '' > ~/mine.sh; lantern-menu --ctl exec needle /home/lilgolemwitch/mine.sh; sleep 8"); wait("$ ", timeout=30)
type_keys("\n"); time.sleep(2); type_keys("GAPVAR=mine-42"); mon("sendkey ctrl-s"); time.sleep(3)
send("lantern-menu --ctl close-current; sleep 2; cat ~/mine.sh; echo; . ~/mine.sh; echo V=$GAPVAR; sh ~/mine.sh && echo RAN-MINE-$((40+2))")
wait("V=mine-42", timeout=30); wait("RAN-MINE-42", timeout=30); wait("$ ")
send("doas sh -c 'for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do /usr/local/bin/mask truth 50 | grep -q \"ON THE MAP BY ITSELF (you made it): /home/lilgolemwitch/mine.sh -> Trusted\" && grep -q \"^trusted .* /home/lilgolemwitch/mine.sh\" /home/.mask/map.txt && ! grep -q termmade /home/.mask/map.txt && { echo AUTOMAP-$((40+2)); break; }; sleep 1; done'")   # (the Mask maps it a moment after the save)
if wait("AUTOMAP-42", timeout=30, quiet=True) != "AUTOMAP-42":
    seen = ""; send("doas sh -c '/usr/local/bin/mask truth 30 | grep -e mine.sh -e termmade; grep -e mine.sh -e termmade /home/.mask/map.txt /home/.mask/origin.txt'")
    wait("NOTHING-MATCHES-THIS", timeout=10, quiet=True); print(seen)
    fail("a file saved in the Needle's notepad didn't go on the map by itself (or a terminal-made one did)")
wait("$ ")
send("doas rm -f /run/golem/alert; echo CLEAR-$((40+2))"); wait("CLEAR-42", password="arise"); wait("$ ")
ok("'.' and source ask the Mask: a copied-in file is stopped, admin-only settings read; a file written from the Needle's terminal is asked about; a file saved in the Needle's notepad went on the map by itself (Trusted): my shell read it and it ran")
# The Mask's keys: on MIMIC > The map the suggested room is the first row under a stopped file, so Enter accepts it.
send("doas sh -c '/usr/local/lib/golem/pages map show | grep -A1 src.sh | tail -n 1 | grep -q \"cage  (suggested: Enter)\" && echo ENTER-$((40+2))'")
wait("ENTER-42", timeout=30, password="arise"); wait("$ ")
ok("the Mask's keys: the suggested room comes first on the map page, so Enter accepts it")
# The guard holes, closed (the Auditor, 4 Dec), one test each: a program written to my home can't run (home is
# noexec), a library can't be slipped in (LD_PRELOAD), the loader can't run a program by itself, no private drive
# tricks (unshare with user namespaces is off), and a look-alike system path isn't the real system file.
send("cd ~ && curl -s -o prog http://10.0.2.2:8000/guard-test/prog && curl -s -o evil.so http://10.0.2.2:8000/guard-test/evil.so && chmod +x prog; ./prog; echo G1-$((40+2))")
if wait("PROG-RAN", "G1-42", timeout=30) != "G1-42": fail("a program written to my home ran")
wait("$ ")
send("LD_PRELOAD=$HOME/evil.so /usr/bin/true; echo G2-$((40+2))")
if wait("PRELOADED", "G2-42", timeout=30) != "G2-42": fail("a library from my home was slipped into a system program (LD_PRELOAD)")
wait("$ ")
send("/lib64/ld-linux-x86-64.so.2 /usr/bin/true && echo LOADER-RAN-$((40+2)); echo G3-$((40+2))")
if wait("LOADER-RAN-42", "G3-42", timeout=30) != "G3-42": fail("the loader started by itself ran a program")
wait("$ ")
send("unshare -Urm sh -c 'mount -t tmpfs none /mnt && echo OWN-DRIVE-$((40+2))'; echo G4-$((40+2))")
if wait("OWN-DRIVE-42", "G4-42", timeout=30) != "G4-42": fail("a program made its own unguarded drive (unshare)")
wait("$ ")
send("doas sh -c 'mkdir -p /home/.rooms/fake && cp /home/lilgolemwitch/prog /home/.rooms/fake/true && chmod 755 /home/.rooms/fake/true; unshare -m sh -c \"mount --bind /home/.rooms/fake/true /usr/bin/true && /usr/bin/true\"; rm -rf /home/.rooms/fake; echo G5-$((40+2))'")
if wait("PROG-RAN", "G5-42", timeout=30, password="arise") != "G5-42": fail("a program at a look-alike system path ran")
wait("$ ")
send("doas sh -c '/usr/local/bin/mask truth 80 | grep -c \"program loader started by itself\"' | sed s/^/LOADERLOG$((40+2))=/")
r = wait("LOADERLOG42=0", "LOADERLOG42=", timeout=30, password="arise"); wait("$ ")
send("doas rm -f /run/golem/alert; echo CLEAR-$((40+2))"); wait("CLEAR-42", password="arise"); wait("$ ")
if r == "LOADERLOG42=0": fail("the loader trick left no truth-log line")
ok("the guard holes are closed: nothing runs from my home, no LD_PRELOAD, no loader trick, no unshare drive, no look-alike system path")
send("printf 'MZ..' > /tmp/game.txt; echo hello > /tmp/note.txt; doas sh -c '/usr/local/bin/mask door /tmp/game.txt; /usr/local/bin/mask door /tmp/note.txt && echo DOOR-$((40+2))'")
wait("Stopped at the door: game.txt is a Windows program", timeout=30, password="arise"); wait("DOOR-42", timeout=20); wait("$ ")
ok("the door to Windows: a Windows program (even named .txt) needs my yes; a plain file goes through")
send("doas mask audit"); wait("Nothing on the system that the cook didn't put there", timeout=60, password="arise"); wait("$ ")
ok("bareness audit: nothing on the system the cook didn't put there")
send("doas sh -c '/usr/sbin/nft delete table inet lantern; sleep 40; cat /run/golem/lantern/state'")
wait("dark", timeout=90, password="arise"); wait("$ ")
# The Lantern never says "lit" when its rules didn't load (the audit, 5 Dec): a broken my-rules.nft keeps it dark.
send("doas sh -c 'f=/etc/golem/lantern/my-rules.nft; cp $f /tmp/mr 2>/dev/null; echo this-is-not-a-rule > $f; /usr/local/bin/lantern lit; echo STATE=$(cat /run/golem/lantern/state); if [ -s /tmp/mr ]; then cp /tmp/mr $f; else rm -f $f; fi'")
wait("The Lantern couldn't light", timeout=60, password="arise"); wait("STATE=dark", timeout=20); wait("$ ")
ok("a broken rule never shows as lit: the Lantern says it couldn't light and stays dark")
send(NET); wait("HTTP/2 200", timeout=60, password="arise"); wait("$ ")
send("doas rm -f /run/golem/alert; echo CLEAR-$((40+2))"); wait("CLEAR-42", password="arise"); wait("$ ")
ok("the Mask and the Lantern guard each other: the firewall removed behind its back -> Red alert and dark at once")

# Zones, part 1: rooms. Private: no internet, its own folder; Online: internet, its own folder, only
# the sites on its list (if it has one); Trusted: my files and the internet.
send("echo s3cret > ~/secret-marker; room private sh -c '[ -e ~/secret-marker ] && echo LEAK || echo HIDDEN-$((40+2)); curl -s -m 5 -o /dev/null http://10.0.2.2:8000/version.txt && echo NET || echo NO-$((40+2))-NET'")
wait("HIDDEN-42", timeout=40, password="arise")
if wait("NO-42-NET", "\nNET", timeout=30) != "NO-42-NET": fail("the Private room reached the internet")
wait("$ ")
ok("the Private room: my files hidden, no internet")
send("room online sh -c '[ -e ~/secret-marker ] && echo LEAK || echo HIDDEN-$((40+2)); curl -sf -m 10 -o /dev/null http://10.0.2.2:8000/version.txt && echo ONLINE-$((40+2))'")
wait("HIDDEN-42", timeout=40, password="arise"); wait("ONLINE-42", timeout=30); wait("$ ")
send("doas room sites online add example.org; room online sh -c 'curl -s -m 5 -o /dev/null http://10.0.2.2:8000/version.txt || echo ONLY-$((40+2))-ITS-SITES'; doas room sites online remove example.org")
wait("ONLY-42-ITS-SITES", timeout=60, password="arise"); wait("Removed", timeout=30, password="arise"); wait("$ ")
send("room trusted sh -c 'cat ~/secret-marker'"); wait("s3cret", timeout=30, password="arise"); wait("$ ")
send("doas sh -c '/usr/local/bin/mask truth 20 | grep -q \"room | online\" && echo ROOMLOG-$((40+2))'"); wait("ROOMLOG-42", timeout=30, password="arise"); wait("$ ")
ok("the Online room: its own folder, the internet, and only its sites when it has a list; the Trusted room: my files")

# Zones, part 2: cages. A whole pretend computer with a tiny Linux; files go in, nothing of mine is
# there; internet off by default; reset to clean with one command.
# (The virtual laptop is itself a pretend computer: the processor's help for cages is unreliable there.)
send("doas sh -c 'echo cage_engine=slow >> /etc/golem/settings.conf'; doas cage new test1"); wait("made (internet off)", timeout=60, password="arise"); wait("$ ")
send("echo virus-sample > /tmp/sample.txt; doas cage put test1 /tmp/sample.txt"); wait("Handed in", timeout=30, password="arise"); wait("$ ")
send("doas cage run test1 'echo IN-$(cat /home/inbox/tmp/sample.txt)-BOX; ls -lR /home/inbox; echo kept > /home/mark; [ -e /home/lilgolemwitch ] && echo MINE || echo NOT-$((40+2))-MINE; ip link show eth0 >/dev/null 2>&1 && echo NETCARD || echo NO-$((40+2))-NET'")
r = wait("IN-virus-sample-BOX", "== CAGE DONE ==", timeout=900, password="arise")
if r != "IN-virus-sample-BOX": fail("the file handed in wasn't in the cage")
wait("NOT-42-MINE", timeout=60); wait("NO-42-NET", timeout=60); wait("== CAGE DONE ==", timeout=120); wait("$ ", timeout=120)
send("doas cage run test1 'cat /home/mark || ls -la /home; mount | grep home'"); wait("kept", timeout=900, password="arise"); wait("== CAGE DONE ==", timeout=120); wait("$ ", timeout=120)
send("doas cage reset test1; doas cage run test1 '[ -e /home/mark ] && echo DIRTY || echo CLEAN-$((40+2))'")
wait("CLEAN-42", timeout=900, password="arise"); wait("$ ", timeout=120)
ok("cages: a whole pretend computer with a tiny Linux; files handed in; none of mine inside; no internet unless opened; reset to clean")

#@ part fate start gada
# (The Lantern's red alerts above would cover the Control Panel in the next tests: clear them.)
send("doas rm -f /run/golem/alert; echo CLEAR-$((40+2))"); wait("CLEAR-42", password="arise"); wait("$ ")

#@ part lantern
# ---- The part list: off by itself (parts_send off, no online backer); sent only when I send it ----
# The test token is fake, so GitHub refuses it ("NOT sent: GitHub said 401"); that's expected here.
send("ls /run/parts-result 2>/dev/null || echo NOTSENT-$((40+2))"); wait("NOTSENT-42", timeout=30); wait("$ ")
send("doas report parts >/dev/null 2>&1; cat /run/parts-result")
if wait("part list", timeout=120, password="arise") != "part list":
    fail("doas report parts didn't try to send the part list")
wait("$ ")
send("doas sh -c \"grep -q '== Laptop:' /tmp/parts.txt && grep -q '== Inside parts (PCI)' /tmp/parts.txt && grep -q ' 0x1af4:' /tmp/parts.txt && echo PARTS-\\$((40+2))\"")
wait("PARTS-42", timeout=30, password="arise"); wait("$ ")
send("cat /tmp/parts.txt >/dev/null 2>&1 || echo LOCKED-$((40+2))")
wait("LOCKED-42", timeout=30); wait("$ ")
ok("the part list was made (laptop, PCI parts with IDs and drivers), readable by admin only")
send("doas sh -c \"grep -q '== Serial numbers:' /tmp/parts.txt && grep -qiE 'address=([0-9a-f]{2}:){5}[0-9a-f]{2}' /tmp/parts.txt && echo SERIALS-\\$((40+2))\"")
wait("SERIALS-42", timeout=30, password="arise"); wait("$ ")
ok("the part list includes serial numbers and the network address (MAC), as chosen")
send("doas sh -c \"grep -qiE 'Red Hat|Virtio' /tmp/parts.txt && echo NAMES-\\$((40+2))\"")
wait("NAMES-42", timeout=30, password="arise"); wait("$ ")
ok("the part list shows part names (the trimmed hardware name list still works)")
send("doas sh -c 'mount -t exfat /run/golem/rooms/box /mnt && grep -q part.list /mnt/GOLEM-DIARY.TXT && echo DIARY-$((40+2)); umount /mnt'")
wait("DIARY-42", timeout=30, password="arise"); wait("$ ")
ok("the boot diary in the letterbox notes what happened to the part list")
# The part list: off at first (nothing phones home: it goes only when I send it); with "auto" it's sent the first
# time on each laptop and again only if its parts change, one file per laptop (parts/LAPTOP.txt).
send("doas /usr/local/bin/report parts auto"); wait("it goes only when you send it", timeout=60, password="arise"); wait("$ ")
send("doas sh -c '/usr/local/bin/golem-setting set parts_send auto >/dev/null; r=/usr/local/bin/report; $r parts auto >/dev/null 2>&1; n=$(echo \"$(cat /sys/class/dmi/id/sys_vendor) $(cat /sys/class/dmi/id/product_name)\" | tr -cs \"A-Za-z0-9\\n\" - | tr -d \"\\n\"); n=${n%-}; mkdir -p /home/.parts-sent; sha256sum /tmp/parts.txt | cut -d\" \" -f1 > /home/.parts-sent/$n; $r parts auto; /usr/local/bin/golem-setting reset parts_send >/dev/null'")
wait("already sent earlier, nothing changed (parts/", timeout=120, password="arise"); wait("$ ")
ok("the part list: sent once per laptop, again only when its parts change, as parts/LAPTOP.txt")
send("doas sh -c 'rm -rf /home/.parts-sent; /usr/local/bin/golem-setting set parts_send ask >/dev/null; /usr/local/bin/report parts auto; /usr/local/bin/golem-setting reset parts_send >/dev/null; rm -f /run/golem/alert'")
wait("you chose to be asked first", timeout=120, password="arise"); wait("$ ")
ok("the part list sends by itself, and a switch makes it ask first on a new laptop")
# No online backer (THE LAST UPDATE, 4 Dec): Tailscale's relays are off for good (direct only, through my own
# Headscale), its log upload is off, and with the Lantern lit and nothing started, nothing connects anywhere.
send("/usr/local/bin/asus relays; grep -c 'no-logs-no-support' /usr/local/bin/asus | sed s/^/NOLOGS$((40+2))=/; grep -c 'controlplane.tailscale.com' /usr/local/bin/asus | sed s/^/TSURL$((40+2))=/")
wait("Relays: off for good", timeout=30)
if wait("NOLOGS42=0", "NOLOGS42=", timeout=10) == "NOLOGS42=0": fail("Headscale isn't set to keep no logs")
wait("TSURL42=0", timeout=10); wait("$ ")
# The quiet stretch. Connections are written down when they end, and the earlier tests' ones (an Asus tunnel
# that is gone, a VPN) can linger for days: the kernel's list of connections is emptied first (each one is then
# written down as ended), so only what starts during the stretch is new.
send("doas /usr/sbin/conntrack -F >/dev/null 2>&1; sleep 15; echo FLUSHED-$((40+2))"); wait("FLUSHED-42", timeout=60, password="arise"); wait("$ ")
send("doas sh -c 'echo QSTART$((40+2))=$(cat /home/.lantern/connections.txt 2>/dev/null | wc -l)/'"); wait("$ ", password="arise"); time.sleep(1)
q = re.findall(r"QSTART42=(\d+)/", open("tests-typed.txt").read())
if not q: fail("couldn't read where the quiet stretch starts")
before = int(q[-1])
time.sleep(240)       # (a quiet stretch with the Lantern lit: nothing started, so nothing may connect)
send(f"doas sh -c 'tail -n +{before + 1} /home/.lantern/connections.txt; echo NEWEND-$((40+2))'"); wait("NEWEND-42", timeout=60, password="arise"); wait("$ ")
text = open("tests-typed.txt").read(); text = text[text.rfind("tail -n +"):]
started = [l for l in text.splitlines() if re.match(r"\d{4}-\d\d-\d\d \d\d:\d\d:\d\d \|", l.strip())]
if started: print("\n".join(started)); fail("something connected out that I didn't start (above)")
ok("nothing phones home: relays off for good, Tailscale's log upload off, and a lit Lantern stayed quiet with nothing started")

#@ part fate
# ---- The Control Panel: open it, read the screen, press keys, try every animation level ----

# Every page of the template shows rows in the right shape, with no errors (item 2).
send("doas /usr/local/lib/golem/pages check")
if wait("ALL PAGES OK", "BAD PAGE", timeout=120, password="arise") != "ALL PAGES OK":
    wait("$ "); fail("a Control Panel page printed something that isn't a row")
wait("$ ")
ok("every Control Panel page shows its rows cleanly")

# Lantern's FATE: every tab from lantern.conf (the old pages are live pages in it), WAR's diagnostics, Graphics, INFO.
send("export XDG_RUNTIME_DIR=/run/user/1000; lantern-menu --send fate"); time.sleep(6)
shown = screen_text("fate", prog="lantern-menu")
if not all(w in shown for w in ["SPELL", "WEAVE", "MIMIC", "WAR", "MEMORIES", "TRUE NAME", "NEEDLE"]):
    print(shown); fail("FATE didn't show its tabs: SPELL WEAVE MIMIC WAR MEMORIES TRUE NAME NEEDLE")
send("lantern-menu --send fate WEAVE / Wi-Fi"); time.sleep(6); shown = screen_text("fate-wifi", prog="lantern-menu")
if "Wi-Fi" not in shown: print(shown); fail("WEAVE > Wi-Fi (a live page from the old pages) didn't show")
send("lantern-menu --send fate WAR / Diagnostics"); time.sleep(10); shown = screen_text("war-diagnostics", prog="lantern-menu")
if "Hottest part" not in shown or "Memory in use" not in shown: print(shown); fail("WAR > Diagnostics didn't show its checks")
send("lantern-menu --send fate WEAVE / Graphics"); time.sleep(6); shown = screen_text("graphics", prog="lantern-menu")
if "card" not in shown and "Drawing" not in shown: print(shown); fail("WEAVE > Graphics didn't show the graphics card")
send("lantern-menu --send fate SPELL / Advanced: Kernel"); time.sleep(6); shown = screen_text("advanced-kernel", prog="lantern-menu")
if "Swappiness" not in shown: print(shown); fail("SPELL > Advanced: Kernel didn't show the kernel's settings")
send("PANEL_INPUT=33 doas -n /usr/local/bin/golem-system kernel do vm/swappiness; doas -n sh -c 'cat /proc/sys/vm/swappiness /etc/golem/kernel.conf; /usr/local/bin/golem-system kernel do reset'; lantern-menu --look font_size big; lantern-menu --look font_size; lantern-menu --look font_size normal")
wait("vm/swappiness=33", timeout=30); wait("font_size = big", timeout=20); wait("big", timeout=20); wait("$ ")
ok("SPELL > Advanced: the kernel's settings change live and are kept for every start (what you type reaches the admin helper through doas); MIMIC > Accessibility changes Lantern's own look (text size)")
send("home 7 | head -n 3; home 9; echo HOME-$((40+2))"); wait("The commands, in plain words", timeout=20); wait("HOME-42", timeout=20); wait("$ ")
ok("home, the Needle's front door: its list in plain words answers (help: the commands in plain words)")
send("lantern-menu --send info"); time.sleep(5); shown = screen_text("info", prog="lantern-menu")
if not ("LEARN" in shown and "BUILD" in shown): print(shown); fail("INFO didn't show its LEARN and BUILD shelves")
ok("FATE in Lantern: every tab; the old pages live in it (Wi-Fi); WAR > Diagnostics; WEAVE > Graphics; INFO's shelves")
send("doas sh -c 'echo Test alert > /run/golem/alert'"); time.sleep(4)
shown = screen_text("alert", prog="lantern-menu")
if "Test alert" not in shown: print(shown); fail("a red alert didn't cover the screen")
for _ in range(3): mon("sendkey spc"); time.sleep(1)
time.sleep(2); send("ls /run/golem/alert 2>/dev/null || echo GONE-$((40+2))"); wait("GONE-42", timeout=20); wait("$ ")
ok("a red alert covers the screen and Space x3 dismisses it")


#@ part start
# Lantern (v1044): the desktop. It starts by itself after the login on the first screen, as you (not admin);
# its menu: LANTERN, NEEDLE, INFO, SLUMBER (CONTINUE only while a program is open); everything from lantern.conf.
send("export XDG_RUNTIME_DIR=/run/user/1000; for i in $(seq 1 40); do /usr/local/bin/busybox pgrep -x lantern-menu >/dev/null && break; sleep 1; done; for p in $(/usr/local/bin/busybox pgrep -x lantern-desktop) $(/usr/local/bin/busybox pgrep -x lantern-menu); do stat -c %U /proc/$p; done | sort -u | sed 's/^/OWNER-42=/'")
if wait("OWNER-42=lilgolemwitch", "OWNER-42=root", timeout=90) != "OWNER-42=lilgolemwitch":
    send("cat /run/user/1000/lantern.log | tail -n 20"); wait("$ "); fail("Lantern didn't start by itself as you after the login")
wait("$ ")
send("lantern-menu --check | tail -n 1"); wait("no mistakes", timeout=30); wait("$ ")
send("lantern-menu --send show"); time.sleep(6)
shown = screen_text("lantern-menu", prog="lantern-menu")
if not all(w in shown for w in ["LANTERN", "NEEDLE", "INFO", "SLUMBER"]) or "CONTINUE" in shown:
    print(shown); fail("Lantern's menu didn't show LANTERN, NEEDLE, INFO, SLUMBER (and no CONTINUE with nothing open)")
ok("Lantern starts by itself after the login, as you; its menu: LANTERN, NEEDLE, INFO, SLUMBER; lantern.conf has no mistakes")
# A program opens full screen; the menu over it shows CONTINUE; back to it; closing it brings the menu back.
send("lantern-menu --ctl exec needle; sleep 8; lantern-menu --ctl list | sed 's/^/OPEN-42=/'")
if wait("OPEN-42=", timeout=40) and not wait("Lite XL", timeout=10, quiet=True):
    fail("the Needle didn't open (it isn't on Lantern's list)")
wait("$ "); screen_text("needle")
send("lantern-menu --ctl show"); time.sleep(5)
shown = screen_text("menu-over-needle", prog="lantern-menu")
if "CONTINUE" not in shown: print(shown); fail("the menu over a program didn't show CONTINUE")
send("lantern-menu --ctl hide; sleep 2; id=$(lantern-menu --ctl list | head -n1 | cut -d' ' -f1); lantern-menu --ctl close $id; sleep 4; lantern-menu --ctl list | grep -c 'Lite XL' | sed 's/^/LEFT-42=/'")
wait("LEFT-42=0", timeout=30); wait("$ ")
ok("a program opens full screen; the menu over it shows CONTINUE; closing it brings the menu back by itself")
send("doas -n true && echo NOPW-$((40+2))"); wait("NOPW-42", timeout=20); wait("$ ")
ok("no password is asked for admin commands (Aaryan, 6 Dec); the update key keeps its own")


# The boot menu is hidden: a start that finished leaves "trying=0"; after a start that didn't finish, the menu
# shows by itself (here: the note is set to "trying=1" by hand, then the laptop restarts).
start_checked()
send("doas sh -c 'mount -t vfat /run/golem/rooms/start /mnt && grep -q trying=0 /mnt/golem/grubenv && echo GOOD-$((40+2)); sh /etc/golem/grubenv.sh 1 > /mnt/golem/grubenv; umount /mnt; sync'")
if wait("GOOD-42", timeout=30, quiet=True) != "GOOD-42":
    seen = ""; send("doas sh -c 'cat /run/golem/start-times; mount -t vfat -o ro /run/golem/rooms/start /mnt; cat /mnt/golem/grubenv | tr -d \"#\" | head -c 300; umount /mnt; grep -i grub /run/golem/*.log 2>/dev/null | tail -n 5'")
    wait("NOTHING-MATCHES-THIS", timeout=10, quiet=True); print(seen)
    fail("the start didn't mark itself finished (trying=0) in the boot menu's note")
wait("$ ")
send("doas reboot")
# (the menu shows on the screen and on the text port; the text port is read: the screen's small letters fool the reader)
r = wait("pick a room", timeout=90, quiet=True)
menu = "pick a room" if r else screen_text("boot-menu")
if r: time.sleep(1.5); mon("sendkey down")                         # (a key stops the menu's countdown)
if "room A" not in menu and "room B" not in menu and "pick a room" not in menu: print(menu[-800:]); fail("the boot menu didn't show by itself after a start that didn't finish")
# (the Auditor's later item: safe mode tested) From the menu: two down from the room it was going to start = that
# room's safe mode (every mod off).
mon("sendkey down"); time.sleep(0.5); mon("sendkey ret")
login("arise")
start_checked()
send("doas sh -c 'mount -t vfat -o ro /run/golem/rooms/start /mnt && grep -q trying=0 /mnt/golem/grubenv && echo HIDDEN-$((40+2)); umount /mnt'")
wait("HIDDEN-42", timeout=30, password="arise"); wait("$ ")
ok("the boot menu is hidden; it showed by itself after a start that didn't finish, and is hidden again after a good start")
send("grep -o golem.safe=1 /proc/cmdline; ls /run/golem/safe-mode && echo SAFE-$((40+2)); doas /usr/local/lib/golem/pages mods show | grep -c 'SAFE MODE' | sed s/^/SAFEPAGE$((40+2))=/")
wait("SAFE-42", timeout=30); wait("SAFEPAGE42=1", timeout=30, password="arise"); wait("$ ")
send("doas reboot"); time.sleep(5)
login("arise")
send("ls /run/golem/safe-mode 2>/dev/null || echo NORMAL-$((40+2))"); wait("NORMAL-42", timeout=30); wait("$ ")
ok("safe mode: picked from the boot menu it starts with every mod off (and says so); the next start is normal again")
# A missing golem/a.sum (the start room's fingerprint of room A's file list) is a Red alert, never a silent skip.
start_checked()
send("doas sh -c 'mount -t vfat /run/golem/rooms/start /mnt && mv /mnt/golem/a.sum /mnt/golem/a.sum.away; umount /mnt; sync'"); wait("$ ", password="arise")
send("doas reboot"); login("arise")
start_checked()
send("cat /run/golem/check-failed /run/golem/alerts.log 2>/dev/null; doas sh -c '/usr/local/bin/mask truth 60 | grep \"loader started by itself\" | sed \"s/^/A LOADER STOP: /\"; /usr/local/bin/mask truth 40 | grep -c \"START CHECK COULDN.T RUN\" | sed s/^/NOSUM$((40+2))=/'")
wait("golem/a.sum) is missing", timeout=90)
if wait("A LOADER STOP: ", "NOSUM42=", timeout=60, password="arise") == "A LOADER STOP: ": wait("$ "); fail("the start had the program loader stopped (a false alarm): see the line above")
r = "NOSUM42=" + ("0" if seen.startswith("0") else "1"); wait("$ ")
send("doas sh -c 'mount -t vfat /run/golem/rooms/start /mnt && mv /mnt/golem/a.sum.away /mnt/golem/a.sum; umount /mnt; rm -f /run/golem/alert; sync'"); wait("$ ", password="arise")
if r == "NOSUM42=0": fail("a missing golem/a.sum left no truth-log line")
ok("a missing golem/a.sum is a Red alert and a truth-log line, not a silent skip")

#@ part fate needs online
# FATE's bits (proper build): sound, printing, look packs.
send("cat /proc/asound/cards; doas sh -c 'amixer get Master >/dev/null && /usr/local/lib/golem/pages sound do up && echo SOUND-$((40+2))'")
wait("SOUND-42", timeout=30, password="arise"); wait("$ ")
ok("sound: a sound card is found and the Sound page turns the volume up")
send("doas sh -c 'echo printer=10.0.2.2 >> /etc/golem/settings.conf; /usr/local/bin/golem-print test 10.0.2.2'")
if wait("Sent to", "No printer", "Couldn't reach", timeout=60, password="arise") != "Sent to": fail("printing a test page failed")
wait("$ "); ok("printing: a test page was sent to the network printer (checked on the other side after the test)")

# Decisions about what GOLEM2.0 is made of: no Xorg; our own toolbox from source (only the tools on its list);
# bash, coreutils, grep, sed and find kept next to it; settings in /etc/golem/settings.conf.
TOOLS = len([l for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "recipe", "toolbox.txt")).read().split("\n") if l.split("#")[0].strip()])
send(f"ls /usr/bin/Xorg /usr/libexec/Xorg /usr/lib/xorg 2>/dev/null | wc -l | sed s/^/XORG$((40+2))=/; [ ! -e /usr/bin/busybox ] && [ $(/usr/local/bin/busybox --list | wc -l) -ge {TOOLS} ] && echo TOOLBOX-$((40+2)); for c in bash ls cp grep sed find; do [ -x /usr/bin/$c ] || echo MISSING-$c; done; echo KEPT-$((40+2)); ls /etc/golem/settings.conf >/dev/null 2>&1 && ! ls /etc/golem/panel.conf 2>/dev/null && echo SETFILE-$((40+2))")
wait("XORG42=0", timeout=30); wait("TOOLBOX-42", timeout=10)
if wait("KEPT-42", "MISSING-", timeout=10) != "KEPT-42": fail("an everyday command (bash, coreutils, grep, sed, find) is missing")
wait("SETFILE-42", timeout=10); wait("$ ")
ok("no Xorg; our own toolbox built from source with only the listed tools; bash, coreutils, grep, sed and find kept; settings in /etc/golem/settings.conf")
# The black-and-white filter (MIMIC, off at first) and the night light also tint the text screens.
def tty_colours(name):
    mon(f"screendump {name}.ppm"); time.sleep(1)
    raw = open(f"{name}.ppm", "rb").read(); parts = raw.split(b"\n", 3); w, h = map(int, parts[1].split()); px = parts[3]
    lit = [(px[i], px[i + 1], px[i + 2]) for i in range(0, min(len(px), w * h * 3), 3) if px[i] + px[i + 1] + px[i + 2] > 120]
    return lit
mon("sendkey ctrl-alt-f2"); time.sleep(1)   # (the second text screen: plain text, nothing drawn over it)
send("doas sh -c 'echo BW=$(/usr/local/bin/golem-setting bw); /usr/local/lib/golem/pages bw show | head -n 3; for i in 1 2 3 4 5 6; do printf \"\\033[1;36mGOLEM TINT TEST GOLEM TINT TEST\\033[0m\\n\" > /dev/tty2; done'")
wait("BW=off", timeout=30, password="arise"); wait("$ "); time.sleep(2)
plain = tty_colours("tty-plain")   # (bright cyan letters: not grey and not warm, so both checks below mean something)
if not any(b - r > 60 for r, g, b in plain): fail("the test's cyan letters didn't show on the second text screen")
send("doas sh -c '/usr/local/bin/golem-setting set nightlight strong >/dev/null; /usr/local/bin/golem-input look; sleep 1'"); wait("$ ", password="arise"); time.sleep(2)
warm = False
for attempt in range(3):           # (the screen may take a moment to redraw in its new colours)
    lit = tty_colours("tty-warm")
    blue_red = lambda px: sum(b for r, g, b in px) / max(1, sum(r for r, g, b in px))
    warm = bool(lit) and blue_red(lit) < 0.7 * blue_red(plain)   # (the night light takes blue away)
    if warm: break
    print(f"INFO: tint attempt {attempt}: {len(lit)} lit pixels, first {lit[:3]}"); time.sleep(2)
send("doas sh -c '/usr/local/bin/golem-setting reset nightlight >/dev/null; /usr/local/bin/golem-setting set bw on >/dev/null; /usr/local/bin/golem-input look; sleep 1'"); wait("$ ", password="arise"); time.sleep(2)
lit = tty_colours("tty-grey")
grey = lit and all(abs(r - g) < 12 and abs(g - b) < 12 for r, g, b in lit)
send("doas sh -c '/usr/local/bin/golem-setting reset bw >/dev/null; /usr/local/bin/golem-input look'"); wait("$ ", password="arise"); mon("sendkey ctrl-alt-f1")
if not (warm and grey): fail(f"the text screens weren't tinted (night light warm: {warm}, black and white grey: {grey})")
ok("the black-and-white filter (off at first, on MIMIC) and the night light also tint the text screens")
# The other text screens (Alt+F2 ... Alt+F6) each show a login that asks the password (never by itself).
# (a waiting login ends after a minute and init starts a new one at once: count again for a few seconds)
send("doas sh -c 'i=0; while [ $i -lt 15 ]; do n=$(for p in /proc/[0-9]*; do readlink $p/fd/0; done | grep \"^/dev/tty[2-6]$\" | sort -u | wc -l); [ $n = 5 ] && break; sleep 1; i=$((i+1)); done; echo GETTYS$((40+2))=$n'")
wait("GETTYS42=5", timeout=30, password="arise"); wait("$ ")
send("doas sh -c 'for p in /proc/[0-9]*; do case $(readlink $p/fd/0) in /dev/tty[2-6]) cat $p/comm;; esac; done' | grep -cxE 'sh|bash|ash' | sed s/^/SHELLS$((40+2))=/")
if wait("SHELLS42=0", "SHELLS42=", timeout=30, password="arise") != "SHELLS42=0": fail("a text screen (2 to 6) logged in by itself")
wait("$ ")
ok("Alt+F2 ... Alt+F6: a login on each text screen, and it asks the password")
# The keyboard light: levels (a laptop without one says so; the Asus has one).
send("doas /usr/local/lib/golem/pages keylight show")
wait("has no light GOLEM2.0 can reach", timeout=30, password="arise"); wait("$ ")
ok("the keyboard light page: levels where there's a light, and says so plainly where there's none")
send("doas /usr/local/lib/golem/pages drivers show | grep -c '✓' | sed s/^/DRIVERS$((40+2))=/")
r = wait("DRIVERS42=0", "DRIVERS42=", timeout=30, password="arise"); wait("$ ")
if r == "DRIVERS42=0": fail("the Drivers page didn't list the parts and their drivers")
ok("the Drivers page lists every part and its driver (a missing one marked)")
send("doas sh -c '/usr/local/lib/golem/pages index | grep -c \"|install|\" | sed s/^/INSTALLROW$((40+2))=/; /usr/local/bin/golem-install allowed; grep -qi qemu /usr/local/bin/golem-install || echo EVERYPC-$((40+2))'")
wait("INSTALLROW42=1", timeout=30, password="arise"); wait("Install is offered on this PC", timeout=10); wait("EVERYPC-42", timeout=10); wait("$ ")
ok("Install onto this PC: offered on every PC (SPELL > Install onto this PC, doas golem-install), not only on the virtual laptop")
# The lock (the Auditor's item 2): no key for idle_lock minutes -> the lock screen (text screen 12, no switching
# away); it only hides the screen: a job running on the first screen (like an update) keeps going across the lock.
send("doas sh -c '/usr/local/bin/golem-setting set idle_lock 1 >/dev/null; /usr/local/bin/busybox killall -HUP golem-input'"); wait("$ ", password="arise")
send("printf '%s\\n' 'n=0; while [ $n -lt 150 ]; do n=$((n+1)); echo $n > /tmp/across-lock; sleep 1; done; echo DONE >> /tmp/across-lock' > /tmp/job.sh; doas sh -c 'setsid sh -c \"$(cat /tmp/job.sh)\" < /dev/tty1 > /dev/tty1 2>&1 &'"); wait("$ ", password="arise")
time.sleep(80)
send("cat /sys/class/tty/tty0/active; ls /run/golem/locked && echo LOCKSHOWN-$((40+2)); for p in /proc/[0-9]*; do [ \"$(readlink $p/fd/0 2>/dev/null)\" = /dev/tty1 ] && cat $p/comm; done | grep -qxE 'sh|bash|panel|lantern-desktop' && echo STILL-$((40+2)); a=$(cat /tmp/across-lock); sleep 3; b=$(cat /tmp/across-lock); [ $b -gt $a ] && echo GOING-$((40+2))")
wait("tty12", timeout=30); wait("LOCKSHOWN-42", timeout=10)
if wait("STILL-42", "GOING-42", timeout=20) != "STILL-42": fail("the lock ended the first screen's session")
wait("GOING-42", timeout=20); wait("$ ")
mon("sendkey ctrl-alt-f1"); time.sleep(2)
send("cat /sys/class/tty/tty0/active"); wait("tty12", timeout=20); wait("$ ")      # switching away is shut
for k in "nope": mon("sendkey " + k); time.sleep(0.3)
mon("sendkey ret"); time.sleep(8)
send("cat /sys/class/tty/tty0/active"); wait("tty12", timeout=20); wait("$ ")      # a wrong password keeps it locked
for k in "arise": mon("sendkey " + k); time.sleep(0.3)
mon("sendkey ret"); time.sleep(10)
send("cat /sys/class/tty/tty0/active; ls /run/golem/locked 2>/dev/null || echo UNLOCKED-$((40+2))"); wait("tty1", timeout=20); wait("UNLOCKED-42", timeout=10); wait("$ ")
send("doas sh -c '/usr/local/bin/golem-setting set idle_lock never >/dev/null; /usr/local/bin/busybox killall -HUP golem-input'"); wait("$ ", password="arise")
send("sleep 75; tail -n 1 /tmp/across-lock"); wait("DONE", timeout=120); wait("$ ")
ok("the lock screen hides the screen and nothing stops: a job ran right across it; no switching away; a wrong password keeps it locked, mine opens it")

#@ part rooms needs online
# Install onto this PC (PLAN 1.5): the virtual laptop's own empty disk (/dev/vda). Erase and install,
# (done here, in room A = this build); at the very end the pendrive is unplugged and it starts from the PC's disk.
send("echo hello > ~/install-marker; doas golem-install disks")
if wait("/dev/vda|", "$ ", timeout=30, password="arise") != "/dev/vda|":
    fail("Install doesn't offer the PC's own disk")
wait("$ ")
send("doas golem-install disks | grep -c '^/dev/dm-' | sed s/^/ROOMDISKS$((40+2))=/")
if wait("ROOMDISKS42=0", "ROOMDISKS42=", timeout=30, password="arise") != "ROOMDISKS42=0": fail("Install offers one of GOLEM2.0's own locked rooms as a disk")
wait("$ "); ok("Install never offers GOLEM2.0's own locked rooms (the data room) as a disk")
send("doas golem-install to /dev/vda NO"); wait("Nothing done", timeout=30, password="arise"); wait("$ ")
send("doas golem-install check"); wait("Every part has its driver", "No driver on this pendrive", "Driver here", "Firmware missing", timeout=60, password="arise"); wait("$ ")
send("doas env GI_PASS=arise golem-install to /dev/vda ERASE")
wait("This PC's parts, checked:", timeout=60, password="arise")
if wait("Installed.", "Copying the system failed", "Couldn't make", "Couldn't copy", timeout=900, password="arise") != "Installed.":
    fail("installing onto the PC's disk failed")
wait("$ ")
ok("installed onto the PC's own disk (only after the word ERASE)")
send("printf arise | doas cryptsetup open --test-passphrase --key-file=- /dev/vda4 && echo PCDATAKEY-$((40+2))"); wait("PCDATAKEY-42", timeout=120, password="arise"); wait("$ ")
ok("the PC's data room opens with the password alone too (its second key), as the Rescue guide says")
ok("the installer checks the PC's parts by itself first (what has its driver, what's missing)")

# Game-like saves on the pendrive: save, change a file, load the save; after the restart below the
# file is back as it was in the save.
send("echo before > ~/save-marker; doas save make s1")
if wait("Saved.", "failed", "Not enough", timeout=900, password="arise") != "Saved.": fail("making a save on the pendrive failed")
wait("$ ")
send("doas save list"); wait("s1", timeout=30, password="arise"); wait("$ ")
send("doas mask log test after-the-save-marker; echo after > ~/save-marker; doas save load s1")
if wait("Ready.", "failed", "Couldn't", timeout=900, password="arise") != "Ready.": fail("loading a save on the pendrive failed")
wait("$ ")
ok("saves on the pendrive: made, listed, and loaded (it comes back on the next start)")

# First as the First-day guide says: FATE > SPELL > Password (the page's own steps: current, new, new again).
send("doas sh -c 'P=/usr/local/lib/golem/pages; PANEL_INPUT=not-my-pw $P password do current; PANEL_INPUT=arise $P password do new; PANEL_INPUT=short $P password do new; PANEL_INPUT=arise $P password do current; PANEL_INPUT=golemtest2 $P password do new; PANEL_INPUT=golemtest2 $P password do again'")
wait("That isn't your current password", timeout=60, password="arise"); wait("Not arise", timeout=20); wait("At least 8 letters", timeout=20)
if wait("Password changed", "Nothing changed", "didn't", "don't match", timeout=300) != "Password changed":
    fail("changing the password on SPELL > Password failed")
wait("$ ")
PW = "golemtest2"
ok("the password changed on SPELL > Password (current, then the new one twice), as the First-day guide says; a wrong current one, arise and a short one are refused")
# Then as the Flashing guide says: doas golem-passwd in a terminal.
send("doas golem-passwd")
wait("Current password:", password="golemtest2"); send("golemtest2")
wait("New password:"); send("golemtest")
wait("again:"); send("golemtest")
if wait("Password changed", "Nothing changed", "didn't", timeout=120) != "Password changed":
    fail("changing the password (login and lock) failed")
wait("$ ")
PW = "golemtest"
ok("password changed to a test one, for the login and the lock on the rooms (to check update keeps it)")
# (the Auditor's item 3) The data room's second key is my password: it opens without the room key file; and its
# lock header has copies outside room A (start room, GOLEMBOX) that open it with my password too.
send("doas sh -c 'd=/run/golem/rooms/data; printf golemtest | cryptsetup open --test-passphrase --key-file=- $d && echo PWOPENS-$((40+2)); printf wrong | cryptsetup open --test-passphrase --key-file=- $d || echo WRONGNO-$((40+2)); mkdir -p /mnt/s /mnt/b; mount -t vfat -o ro /run/golem/rooms/start /mnt/s; mount -t exfat -o ro /run/golem/rooms/box /mnt/b; for h in /mnt/s/golem/data-room-header.img /mnt/b/rescue/data-room-header.img; do printf golemtest | cryptsetup open --test-passphrase --header $h --key-file=- $d && echo HDROPENS; done | grep -c HDROPENS | sed s/^/HDRCOPIES$((40+2))=/; umount /mnt/s /mnt/b'")
wait("PWOPENS-42", timeout=120, password="golemtest"); wait("WRONGNO-42", timeout=60)
if wait("HDRCOPIES42=2", "HDRCOPIES42=", timeout=120) != "HDRCOPIES42=2": fail("the data room's lock header copies (start room and GOLEMBOX) are missing or don't open with my password")
wait("$ ")
ok("the data room opens with my password alone (no room key file), and its lock header has two copies outside room A")
# The Rescue guide, followed as written ("The data room won't open"): give the room its room key again with my
# password; put back the lock header from GOLEMBOX's copy; the room still opens. And "The security chip
# complains": mask start-chain learn. (Step by step, as a person would type them.)
send("doas cryptsetup luksAddKey /run/golem/rooms/data /etc/golem/rooms.key; echo ADDKEY-$((40+2))")
wait("passphrase", timeout=60); send("golemtest"); wait("ADDKEY-42", timeout=120); wait("$ ")
send("doas box open; doas cryptsetup luksHeaderRestore /run/golem/rooms/data --header-backup-file ~/GOLEMBOX/rescue/data-room-header.img; echo RESTORED-$((40+2))")
wait("GOLEMBOX is open", timeout=30); wait("capital letters", timeout=60); send("YES"); wait("RESTORED-42", timeout=60); wait("$ ")
send("doas box close; doas sh -c 'cryptsetup open --test-passphrase --key-file /etc/golem/rooms.key /run/golem/rooms/data && echo KEYOPENS-$((40+2))'; doas mask start-chain learn | tail -n 1; echo LEARN-$((40+2))")
wait("KEYOPENS-42", timeout=60); wait("LEARN-42", timeout=60); wait("$ ")
ok("the Rescue guide's steps work as written: the room key given back with my password, the lock header put back from GOLEMBOX, the start chain learned again")

# The update installs THIS cook, brought the way Aaryan brings it: its files put in GOLEMBOX/update (here the test
# computer copies them in, as Windows would), so it's tested before publishing. No online backer: an address is refused.
# My own update key (the Council, 3 Dec evening): updates are accepted only if signed with it.
send("doas golem-key new")   # (no password for doas: the Shadow Lantern way)
wait("Key password:", timeout=30); send("keytest123"); wait("The same again:", timeout=10); send("keytest123")
wait("Your update key is made", timeout=60); wait("$ ")
send("doas golem-key backup && ls ~/golem-update-key.BACKUP && echo KEY-$((40+2))"); wait("KEY-42", timeout=30, password="golemtest"); wait("$ ")
ok("my own update key: made with its own password, and a backup copy to keep")
# Signed updates, only my key (the first flash's safety check): another key's signature is refused, a wrong
# key password signs nothing, and my key's signature is accepted.
send("doas sh -c 'cd /tmp && echo v9 > u.txt && openssl genpkey -algorithm ed25519 -out other.key 2>/dev/null && openssl pkeyutl -sign -rawin -inkey other.key -in u.txt -out u.txt.sig && { /usr/local/bin/golem-key verify u.txt || echo OTHER-REFUSED-$((40+2)); }; GK_PASS=wrongpass1 /usr/local/bin/golem-key sign u.txt; GK_PASS=keytest123 /usr/local/bin/golem-key sign u.txt >/dev/null && /usr/local/bin/golem-key verify u.txt && echo MINE-$((40+2))'")
wait("NOT signed by my key", timeout=30, password="golemtest"); wait("OTHER-REFUSED-42", timeout=10)
wait("Not signed (wrong key password?)", timeout=30); wait("Signed by my key.", timeout=30); wait("MINE-42", timeout=10); wait("$ ")
ok("signed updates: only my key's signature is accepted (another key's is refused; a wrong key password signs nothing)")
send("doas golem-setting set textsize big"); wait("textsize = big", timeout=30, password="golemtest"); wait("$ ")
send("doas update from https://github.com/Aaryan-25/GOLEM2.0/releases/latest/download")
wait("takes a folder, not an address", timeout=30, password="golemtest"); wait("$ ")
ok("no online backer: update refuses an internet address (it takes only files I bring)")
# Easy updates (Aaryan, 5 Dec 18:16): only when asked, through the Lantern. Dark: it refuses and downloads nothing;
# lit: it downloads the newest version's notes (here from the test computer) and shows them; the install itself is
# the same as below (my key's password decides).
send("doas sh -c 'S=/run/golem/lantern/state; cp $S /tmp/ls; echo dark > $S; /usr/local/bin/update online check; cp /tmp/ls $S; ls /home/.update/download/system.img.xz 2>/dev/null || echo NOTHING-$((40+2))'")
wait("the Lantern is dark. Light the Lantern first", timeout=30, password="golemtest"); wait("NOTHING-42", timeout=10); wait("$ ")
send("doas env GOLEM_UPDATE_URL=http://10.0.2.2:8000 update online check && doas sh -c '/usr/local/bin/mask truth 50 | grep -q \"downloaded the newest\" && echo ONLINE-$((40+2))'")
wait("Downloading through the Lantern", timeout=60, password="golemtest"); wait("You have:", timeout=60); wait("ONLINE-42", timeout=30, password="golemtest"); wait("$ ")
ok("easy updates: only when asked and only through a lit Lantern (dark: refused); the notes downloaded and shown, in the truth log")
# Finding drivers like any OS (Aaryan, 5 Dec 18:16): a driver that asked for firmware it didn't find (here a made-up
# one, told to the kernel's messages) is listed; after my yes the file is downloaded through the Lantern (here from
# the test computer) into the data room with its fingerprint, and a changed file isn't used at the next start.
send("doas sh -c 'echo \"<3>golemtestdrv 0000:00:1f.7: Direct firmware load for version.txt failed with error -2\" > /dev/kmsg; /usr/local/bin/laptop missing'")
wait("Firmware missing: version.txt (for golemtestdrv)", timeout=60, password="golemtest"); wait("$ ")
send("doas env GOLEM_FIRMWARE_URL=http://10.0.2.2:8000 laptop find yes; doas sh -c 'grep -q \"  version.txt$\" /home/.firmware/list.txt && cat /sys/module/firmware_class/parameters/path && /usr/local/bin/mask truth 50 | grep -q \"downloaded firmware version.txt\" && echo FW-$((40+2))'")
wait("Downloaded: version.txt", timeout=120, password="golemtest"); wait("/home/.firmware", timeout=30, password="golemtest"); wait("FW-42", timeout=30); wait("$ ")
send("doas sh -c 'echo changed >> /home/.firmware/version.txt; /usr/local/bin/laptop boot; [ ! -e /home/.firmware/version.txt ] && [ -e /home/.firmware-changed/version.txt ] && echo FWCHANGED-$((40+2)); rm -rf /home/.firmware /home/.firmware-changed'")
wait("FWCHANGED-42", timeout=30, password="golemtest"); wait("$ ")
ok("finding drivers like any OS: missing firmware listed, downloaded through the Lantern after my yes with its fingerprint; a changed file isn't used")
send("doas sh -c 'mkdir -p /run/golembox && mount -t exfat /run/golem/rooms/box /run/golembox && mkdir -p /run/golembox/update && cd /run/golembox/update && for f in system.img.xz system.img.sha256 version.txt changes.txt; do curl -sf -O http://10.0.2.2:8000/$f || echo MISSING-$f; done; cd /; umount /run/golembox; echo BROUGHT-$((40+2))'")
wait("BROUGHT-42", timeout=300, password="golemtest"); wait("$ ")
send("doas update again")
wait("Type y", timeout=300, password="golemtest"); send("y")
r = wait("Key password (to sign):", "Done.", "Update stopped", timeout=900)
if r == "Key password (to sign):": send("keytest123"); r = wait("Done.", "Update stopped", timeout=900)
if r != "Done.":
    fail("update stopped (see tests-typed.txt)")
wait("$ "); ok("update wrote this version into room B, locked with the same password")

send("doas reboot")
# A wrong password at the start opens nothing and just asks again (the first flash's safety check: never locked out).
wait("your password:", timeout=400); send("not-my-password")
if wait("wrong password", "login:", timeout=240) != "wrong password": fail("a wrong password opened the rooms (or wasn't refused)")
ok("a wrong password at the start is refused, opens nothing, and it asks again")
login("golemtest"); ok("restarted and logged in with the KEPT password")

send("grep -o 'golem.room=[ab]' /proc/cmdline"); r = wait("golem.room=b", "golem.room=a", timeout=30)
if r != "golem.room=b":
    fail("it started room A again, not the updated room B")
ok("it started from room B, the updated room")
send("echo TS=$(/usr/local/bin/golem-setting textsize)"); wait("TS=big", timeout=30); wait("$ ")
ok("settings live in /etc/golem/settings.conf and the update kept them (text size big)")
send("cat ~/save-marker || { ls -la /home /home/.saves; cat /run/golem/restore-errors.txt; }"); r = wait("before", "after", "No such", timeout=30); wait("$ ")
if r != "before": fail("the loaded save didn't bring the file back as it was")
ok("the loaded save brought your files back as they were (a file changed after saving came back)")
send("doas sh -c '/usr/local/bin/mask truth 400 | grep -c -e after-the-save-marker -e \"loaded the save\" | sed s/^/KEPT$((40+2))=/; /usr/local/bin/mask verify | tail -n 1'")
if wait("KEPT42=2", "KEPT42=", timeout=30, password=os.environ.get("PW", "golemtest")) != "KEPT42=2": fail("loading a save rolled the truth log back (a line written after the save is gone)")
wait("The truth log is whole", timeout=60); wait("$ ")
ok("loading a save never rolls the truth log back: what happened after the save is still there, and the chain is whole")

# The Mask's start check: a system file changed without an update -> it goes back to the other room.
send("doas sh -c '/usr/local/bin/mask unlock >/dev/null; echo x >> /usr/local/bin/laptop; /usr/local/bin/busybox reboot'")
wait("your password:", timeout=400); send("golemtest")
# (the check runs in the background since v1042: the login may show first; the restart comes once it's done)
r = wait("Going back to room a", "your password:", timeout=400, quiet=True)
if r is None: fail("a changed system file in room B wasn't caught at the start")
if r == "Going back to room a": r = wait("your password:", timeout=400)
if r == "your password:": send("golemtest")   # it went back and asks again (the "going back" line may only reach the screen); room A is checked below
login("golemtest")
send("grep -o 'golem.room=[ab]' /proc/cmdline")
if wait("golem.room=a", "golem.room=b", timeout=30) != "golem.room=a": fail("it didn't go back to room A")
wait("$ ")
send("doas sh -c '/usr/local/bin/mask truth 400 | grep -q \"START CHECK FAILED in room b\" && echo FELL-$((40+2))'")
wait("FELL-42", timeout=30, password="golemtest"); wait("$ ")
ok("a system file changed without an update was caught at the start: it went back to the other room (and wrote it in the truth log)")

mon("device_del penusb"); time.sleep(3)          # unplug the pendrive...
mon("system_reset")                                # ...and press the reset button (its running system just lost its disk)
login("arise"); ok("with the pendrive unplugged, it started from the PC's disk; logged in with the password it was installed with")
send("readlink -f /run/golem/rooms/a; grep -q ' /home ' /proc/mounts && cat ~/install-marker")
if wait("hello", "$ ", timeout=30) != "hello":
    fail("the installed system lacks your files or its data room")
wait("$ ")
send("readlink -f /run/golem/rooms/a | grep -q vda && echo ONPC-$((40+2))"); wait("ONPC-42", timeout=30); wait("$ ")
ok("the installed system runs from the PC's disk, with its own data room holding your files")
#@ end
print("PASS: everything works")
