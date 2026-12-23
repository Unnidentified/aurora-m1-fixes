#!/usr/bin/env bash
# Build and install maccurves + M1 Pro ProductID 834 HIDScrollAccelerationTable
# patch onto the distro's installed libinput version.
set -euo pipefail

MODULE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MACCURVES_DIR="${MACCURVES_DIR:-$HOME/Projects/maccurves}"
SCROLL_PATCH="$MODULE_DIR/patches/libinput-product834-scroll.patch"
BACKUP_DIR="/var/lib/libinput-macos"

if [[ ! -f "$MACCURVES_DIR/patches/libinput-macos-touchpad-accel.patch" ]]; then
  echo "maccurves repo not found at $MACCURVES_DIR; skipping libinput rebuild."
  exit 1
fi

VER="${LIBINPUT_VERSION:-$(pkg-config --modversion libinput)}"
SRC="${SRC:-$HOME/src/libinput-macos-$VER}"

if [[ ! -d "$SRC/.git" ]]; then
  git clone --quiet --depth 1 --branch "$VER" https://gitlab.freedesktop.org/libinput/libinput.git "$SRC"
fi

cd "$SRC"
git checkout -- .
rm -f src/filter-macos-curve.h src/filter-macos-table.h src/filter-macos-scroll-table.h

git apply "$MACCURVES_DIR/patches/libinput-macos-touchpad-accel.patch"
git apply "$SCROLL_PATCH"

meson setup build --reconfigure --prefix=/usr --buildtype=release --strip -Dtests=false -Ddocumentation=false -Ddebug-gui=false >/dev/null
ninja -C build

REAL=""
for f in build/libinput.so.10.*; do
  [[ -e "$f" && ! -d "$f" ]] && REAL="$f" && break
done
[[ -n "$REAL" ]] || { echo "Built libinput shared library not found" >&2; exit 1; }
LINK="$(ldconfig -p | awk '/libinput\.so\.10 /{print $NF; exit}')"
LIB="$(readlink -f "$LINK")"
LIB="${LIB%.orig}"
BAK="$BACKUP_DIR/$(basename "$LIB").orig"

sudo mkdir -p "$BACKUP_DIR"
if [[ -f "$LIB.orig" ]]; then
  sudo mv -f "$LIB.orig" "$BAK"
elif ! grep -qa LIBINPUT_TOUCHPAD_ACCEL "$LIB"; then
  sudo cp -a "$LIB" "$BAK"
fi

sudo install -m755 "$SRC/$REAL" "$LIB"
sudo ldconfig
grep -qa LIBINPUT_TOUCHPAD_SCROLL_CURVE "$LIB"
echo "Installed libinput $VER with maccurves + ProductID 834 scroll curve at $LIB"
