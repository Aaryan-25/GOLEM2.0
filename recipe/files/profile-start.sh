# After you log in on the first text screen, the Start panel opens (once per login).
case "$(/usr/local/bin/busybox readlink /proc/self/fd/0)" in /dev/tty1) [ -z "$GOLEM_START" ] && export GOLEM_START=1 && /usr/local/bin/start ;; esac
