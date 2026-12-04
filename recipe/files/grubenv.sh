# grubenv.sh 0|1 [on|off]: the boot menu's note (golem/grubenv in the start room), in GRUB's own format: a
# header, "trying=N" and "safe_menu=1|0" (the mods_safe_key setting: the safe-mode entries in the menu, on at
# first), then # up to exactly 1024 bytes (GRUB writes into the same blocks, so the size never changes).
# trying=1: a start began; GOLEM2.0 writes trying=0 when a start finishes, so the menu only shows by
# itself after a start that didn't finish.
safe=1; [ "$2" = off ] && safe=0
h="# GRUB Environment Block
trying=$1
safe_menu=$safe
"
printf '%s' "$h"
n=$((1024 - ${#h})); while [ $n -gt 0 ]; do printf '#'; n=$((n - 1)); done
