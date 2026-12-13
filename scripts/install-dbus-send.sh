#!/usr/bin/env bash
# Install dbus-send user-locally (no sudo) from Fedora packages.
# budgie-daemon's screenlock checks for dbus-send at startup and silently
# disables swayidle (idle dim/lock and the before-sleep gtklock hook) when
# it is missing: journal shows "dbus-send is not found for screenlocking"
# and lid close then suspends without locking. Aurora does not ship
# dbus-tools by default.
# A system-wide alternative is: sudo dnf install dbus-tools
set -euo pipefail

dest_lib="$HOME/.local/lib/dbus-tools"
dest_bin="$HOME/.local/bin/dbus-send"

if [ -x "$dest_bin" ]; then
  echo "dbus-send already installed: $dest_bin"
  exit 0
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

(cd "$tmp" && dnf download dbus-tools dbus-libs)
mkdir -p "$tmp/tools" "$tmp/libs" "$dest_lib"
(cd "$tmp/tools" && rpm2cpio "$tmp"/dbus-tools-*.rpm | cpio -idmv >/dev/null 2>&1)
(cd "$tmp/libs" && rpm2cpio "$tmp"/dbus-libs-*.rpm | cpio -idmv >/dev/null 2>&1)

cp "$tmp/tools/usr/bin/dbus-send" "$dest_lib/dbus-send"
lib_file="$(find "$tmp/libs" -name 'libdbus-1.so.3.*' | head -n 1)"
cp "$lib_file" "$dest_lib/"
ln -sf "$(basename "$lib_file")" "$dest_lib/libdbus-1.so.3"
chmod +x "$dest_lib/dbus-send"

mkdir -p "$(dirname "$dest_bin")"
# shellcheck disable=SC2016
printf '#!/bin/sh\nexec env LD_LIBRARY_PATH="%s${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "%s/dbus-send" "$@"\n' \
  "$dest_lib" "$dest_lib" > "$dest_bin"
chmod +x "$dest_bin"

echo "dbus-send installed to $dest_bin (restart budgie-daemon to pick it up)."
