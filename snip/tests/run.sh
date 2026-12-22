#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Usage: tests/run.sh [binary] [output dir for screenshots]
# Tests on a private virtual display. Needs Xvfb, metacity, xsetroot, libXrandr,
# python3-xlib, python3-pil and python3-gi.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
app=$(realpath "${1:-$here/../build/screencap-thing}")
out=$(realpath "${2:-$(mktemp -d)}")
home=$(mktemp -d); pids=
trap 'kill $pids 2>/dev/null || true; wait 2>/dev/null || true; rm -rf "$home"' EXIT

# Nothing here may reach the real session: own home and runtime dir, and a bus
# without service directories, so it cannot start portals, gvfs or keyrings
# (a second document portal unmounts the real one).
mkdir -m 700 "$home/run"
cat > "$home/bus.conf" <<'EOF'
<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <type>session</type>
  <listen>unix:tmpdir=/tmp</listen>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
EOF
export DISPLAY=:97 HOME="$home" XDG_CONFIG_HOME="$home/.config" \
  XDG_RUNTIME_DIR="$home/run" GDK_BACKEND=x11 NO_AT_BRIDGE=1 \
  GIO_USE_VFS=local GSETTINGS_BACKEND=memory
unset WAYLAND_DISPLAY XAUTHORITY DBUS_SESSION_BUS_ADDRESS AT_SPI_BUS_ADDRESS GNOME_KEYRING_CONTROL

"${XVFB:-Xvfb}" $DISPLAY -screen 0 3840x1080x24 -noreset -nolisten tcp >/dev/null 2>&1 & pids=$!
sleep 1
python3 "$here/monitors.py"
xsetroot -solid '#d8dde6'
dbus-run-session --config-file="$home/bus.conf" -- sh -c '
  metacity >/dev/null 2>&1 & wm=$!
  "$1" --daemon & app=$!
  sleep 1
  rc=0; python3 "$2" "$1" "$3" || rc=$?
  kill $app $wm; exit $rc' sh "$app" "$here/e2e.py" "$out"
