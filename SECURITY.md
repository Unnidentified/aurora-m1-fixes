# Security Policy

## Supported Versions

Security fixes are applied directly to `main` for the current Aurora Fedora Remix 45 setup.

| Target | Supported |
| --- | --- |
| `main` (Aurora Fedora Remix 45, `aarch64`) | Yes |
| Older snapshots | No |

## Privilege Model and Trust Boundaries

Most components in this repository run as the unprivileged desktop user (GNOME Shell extensions, user systemd units, `aurora-trackpad` GTK UI, and XKB/dconf configs).

Privileged operations are isolated to specific root-owned boundaries:

- `/usr/local/bin/aurora-trackpad-helper` invoked through Polkit (`modules/04-touchpad/org.aurora.trackpad.policy`) validates and clamps all JSON config fields before writing `/etc/aurora-trackpad/`, udev rules, or HID feature reports (`0x21`, `0x22`, `0x23`, `0x53`).
- `aurora-force-touch.service` (`modules/04-touchpad/aurora-force-touchd.c`) runs as a constrained daemon reading `/etc/aurora-trackpad/force-touch.conf` and talking to the Apple SPI trackpad/actuator devices.
- Module installers (`install.sh`) use `sudo` explicitly for system packages, `/etc/`, `/usr/local/`, systemd system units, and firewall rules.
- Machine-specific secrets and browser profiles (Brave cookies/logins) stay outside this repository in private local backups and must never be committed.

Security-sensitive areas include:

- Input validation and privilege boundaries in `aurora-trackpad-helper` and `org.aurora.trackpad.policy`
- C memory safety, HID/evdev bounds checks, and socket handling in `aurora-force-touchd.c`
- Installer scripts under `modules/*/install*.sh` that invoke `sudo`
- Virtual keyboard injection in `modules/11-gnome-parity/aurora-cmd-clipboard@aurorasilicon.org/extension.js`

## Reporting a Vulnerability

Please do not open a public GitHub issue for security vulnerabilities.

Instead, report vulnerabilities privately through [GitHub Security Advisories](https://github.com/Unnidentified/aurora-m1-fixes/security/advisories/new) on this repository. Include:

- A description of the issue and affected file
- Steps to reproduce
- Your Aurora/Fedora version, kernel version, and desktop environment details

You should expect an initial response acknowledging receipt, followed by investigation and a fix on `main`.
