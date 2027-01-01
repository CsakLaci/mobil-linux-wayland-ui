if [ -z "$WAYLAND_DISPLAY" ] && [ -e /dev/dri/card0 ]; then
    mkdir -p /tmp/wayland
    chmod 0700 /tmp/wayland
    export XDG_RUNTIME_DIR=/tmp/wayland
    /usr/bin/weston --config=/etc/xdg/weston/weston.ini >/var/log/weston.log 2>&1 &
fi
