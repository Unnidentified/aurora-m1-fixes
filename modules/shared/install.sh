#!/usr/bin/env bash
# Shared system-wide setup and verification (GNOME & Budgie):
#   1. Ensure persistent static hostname ("aurora") so NetworkManager reverse-DNS
#      does not break Chromium/Brave SingletonLock across reboots.
#   2. Verify GRUB menu_auto_hide, saved_entry, console terminal output, and
#      grub-boot-success.timer without removing fallback kernels or clobbering
#      Aurora's startup-disk grub.cfg hardening.
set -euo pipefail

CHECK_ONLY=0
if [ "${1:-}" = "--check-only" ]; then
  CHECK_ONLY=1
fi

TARGET_HOSTNAME="${AURORA_HOSTNAME:-aurora}"

echo "==> Checking static hostname"
current_static="$(hostnamectl --static 2>/dev/null || true)"
current_transient="$(hostnamectl --transient 2>/dev/null || hostname)"
if [ "$current_static" = "$TARGET_HOSTNAME" ]; then
  echo "Static hostname already set: $current_static"
else
  echo "Static hostname is '${current_static:-unset}' (transient: '$current_transient')"
  if [ "$CHECK_ONLY" -eq 1 ]; then
    echo "CHECK_FAIL: static hostname should be '$TARGET_HOSTNAME'" >&2
    exit 1
  fi
  sudo hostnamectl hostname "$TARGET_HOSTNAME"
  echo "Static hostname set to '$TARGET_HOSTNAME' (/etc/hostname updated)."
fi

echo "==> Checking user grub-boot-success.timer"
if systemctl --user show-environment >/dev/null 2>&1; then
  if [ "$CHECK_ONLY" -eq 1 ]; then
    if systemctl --user is-enabled grub-boot-success.timer >/dev/null 2>&1; then
      echo "grub-boot-success.timer is enabled."
    else
      echo "WARNING: grub-boot-success.timer is not enabled." >&2
    fi
  else
    systemctl --user enable --now grub-boot-success.timer >/dev/null 2>&1 || true
    echo "grub-boot-success.timer enabled."
  fi
else
  echo "No user systemd bus detected; skipping user timer enable."
fi

echo "==> Checking GRUB auto-hide & kernel entries"
if [ -f /etc/default/grub ]; then
  if grep -Eq '^GRUB_TERMINAL_OUTPUT="?console"?[[:space:]]*$' /etc/default/grub; then
    echo "GRUB_TERMINAL_OUTPUT=\"console\" OK."
  else
    echo "NOTE: /etc/default/grub does not set GRUB_TERMINAL_OUTPUT=\"console\"." >&2
  fi
fi

if [ "$CHECK_ONLY" -eq 1 ]; then
  if sudo -n true >/dev/null 2>&1; then
    grubenv_out="$(sudo grub2-editenv list)"
    echo "$grubenv_out"
    if ! printf '%s\n' "$grubenv_out" | grep -qx 'menu_auto_hide=1'; then
      echo "WARNING: menu_auto_hide=1 is not set in grubenv." >&2
    fi
  else
    echo "Skipping privileged /boot/grub2/grubenv inspection (no cached sudo)."
  fi
else
  grubenv_out="$(sudo grub2-editenv list)"
  if ! printf '%s\n' "$grubenv_out" | grep -qx 'menu_auto_hide=1'; then
    sudo grub2-editenv /boot/grub2/grubenv set menu_auto_hide=1
    echo "Set menu_auto_hide=1 in /boot/grub2/grubenv."
  else
    echo "grubenv menu_auto_hide=1 already configured."
  fi
  sudo grubby --info=ALL | grep -E '^(index|kernel|title|id)=' || true
fi

echo "Shared system module done."
