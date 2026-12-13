# macOS Phase 1 parity archive (aurora-m1-fixes#9)

Raw extraction from the booted macOS install on the 14-inch M1 Pro
(`MacBookPro18,3` / J314s, macOS 27.3). Start with `HIGHLIGHTS.md` in
this directory — it distills every category with file pointers.
This README covers packaging, redaction, and re-runs.

## Contents

- `HIGHLIGHTS.md` — distilled findings per subsystem (read first).
- `capture-phase1.sh` — provenance: every command that produced the
  `00-baseline/` … `05-audio-wireless-sensors/` dumps. Each capture
  file starts with `$ <command>` plus its exit code.
- `SUDO-FOLLOWUPS.txt` — root-only probes still outstanding.
- `00-baseline/` hardware/firmware inventory (system_profiler, full
  ioregistry, kexts, NVRAM, sysctl -a).
- `01-display/` display + color: system_profiler/GPU JSON, CLCD
  TimingElements, WindowServer modes, `610/a04e` override, and all
  readable ICC profiles under `icc/` (per-panel profile included).
- `02-power/` pmset policy/assertions/log, battery + SMC ioreg.
- `03-input/` trackpad/keyboard defaults + HID acceleration tables.
- `04-cpu-gpu/` sysctl + AGX GPU ioreg.
- `05-audio-wireless-sensors/` audio/Bluetooth/Wi-Fi/camera dumps.

## Redaction

Before packaging, the following were replaced with `REDACTED` in all
text captures: machine serial, IOPlatformUUID, provisioning UDID,
MLB serial (including hex-encoded forms), battery serial, display
(product) serial, camera Unique ID, console session UUID, every MAC
address, NVRAM boot-volume GUIDs, and the username in paths
(`/Users/<user>/...`). Display UUIDs were intentionally kept: the
per-panel ICC filename embeds them and Phase 2 needs the mapping.
Binaries (ICC profiles, display override plist) are unmodified
originals (sha256 in `01-display/icc-manifest.txt`).

Verified after redaction: zero hits for each literal and for the
MAC regex across all `.txt`/`.md`/`.json` files.

## Re-run (on the Mac)

```sh
./capture-phase1.sh phase1-macos-parity   # non-sudo, ~1 min
```

Root-only follow-ups are listed in `SUDO-FOLLOWUPS.txt` (powermetrics,
full pmset log across lid-close, full nvram, SPiBridge).

## Tarball

`phase1-macos-parity.tar.gz` (repo copy) contains this directory.
Extract with `tar -xzf phase1-macos-parity.tar.gz`.
