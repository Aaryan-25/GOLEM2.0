#!/bin/bash
# The starter pack's unlock step (a dracut module): asks your password and opens the system room.
check() { return 0; }
depends() { echo dm; return 0; }
installkernel() { instmods dm_mod dm_crypt xts aesni_intel aes_generic sha256_generic sha512_generic; }
install() {
    inst_multiple cryptsetup stty sleep modprobe
    inst_hook initqueue/settled 20 "$moddir/golem-unlock.sh"
}
