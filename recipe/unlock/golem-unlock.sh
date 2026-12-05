#!/bin/sh
# Opens the system room (it's locked with your password), every start, before anything else reads it.
# On the very first start the room isn't locked yet: it's locked here with "arise" (your password
# until you change it) and opened at once. The room this start uses: golem.root= (from the boot menu).
[ -e /tmp/golem-unlocked ] && return 0 2>/dev/null
spec=$(getarg golem.root=)
case "$spec" in
    PARTUUID=*)  dev=/dev/disk/by-partuuid/${spec#PARTUUID=} ;;
    PARTLABEL=*) dev=/dev/disk/by-partlabel/${spec#PARTLABEL=} ;;
    *) return 0 2>/dev/null ;;
esac
[ -b "$dev" ] || return 0 2>/dev/null                 # (not here yet: dracut calls again)
export DM_DISABLE_UDEV=1
modprobe -q dm_mod 2>/dev/null; modprobe -q dm_crypt 2>/dev/null     # (the lock's drivers, before anything else)
say() { for c in /dev/console /dev/ttyS0; do [ -c $c ] && printf '%s' "$1" > $c 2>/dev/null; done; }
if ! cryptsetup isLuks "$dev"; then
    say "
GOLEM2.0: first start: locking your system room with the first password, arise (a minute or two). Nothing to type now; from the next start, type arise (until you change it)...
"
    # fixed-numbers: the lock's strength: argon2id with 256 MB of memory
    printf 'arise' | cryptsetup reencrypt --encrypt --type luks2 --reduce-device-size 32M \
        --pbkdf argon2id --pbkdf-memory 262144 --disable-locks --key-file=- -q "$dev" \
        || { say "GOLEM2.0: locking failed: this start goes on unlocked. Restart to try again; if it keeps failing, see the Rescue guide.
"; return 0 2>/dev/null; }
    # end fixed-numbers
    printf 'arise' | cryptsetup open --key-file=- "$dev" golem-root && : > /tmp/golem-unlocked
    return 0 2>/dev/null
fi
# Ask on the screen and on the text port (whichever answers first), hidden.
ask() {
    rm -f /tmp/pw.*; pids=""
    for c in /dev/console /dev/ttyS0; do
        [ -c $c ] || continue
        ( stty sane -echo < $c 2>/dev/null; printf '\nGOLEM2.0: your password: ' > $c
          read -r p < $c && printf '%s' "$p" > /tmp/pw.${c##*/}.tmp && mv /tmp/pw.${c##*/}.tmp /tmp/pw.${c##*/}
          stty echo < $c 2>/dev/null; printf '\n' > $c ) &
        pids="$pids $!"
    done
    while [ ! -e /tmp/pw.console ] && [ ! -e /tmp/pw.ttyS0 ]; do sleep 0.2; done   # (whichever answers first)  # fixed: looks every 0.2 s for a typed password (screen or text port)
    sleep 0.2; kill $pids 2>/dev/null  # fixed: gives the other password reader 0.2 s to stop
    for c in /dev/console /dev/ttyS0; do [ -c $c ] && stty echo < $c 2>/dev/null; done
    cat /tmp/pw.console 2>/dev/null || cat /tmp/pw.ttyS0
}
read -r up _ < /proc/uptime; echo "asked $up" >> /run/golem-unlock-times      # (the stopwatch: when the password was asked)
while :; do
    pw=$(ask)
    printf '%s' "$pw" | cryptsetup open --key-file=- "$dev" golem-root 2>/dev/null && break
    say "GOLEM2.0: wrong password, try again.
"
done
pw=""; rm -f /tmp/pw.*
read -r up _ < /proc/uptime; echo "opened $up" >> /run/golem-unlock-times
: > /tmp/golem-unlocked
