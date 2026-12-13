# Phase 2 evaluation: macOS parity findings vs Linux/Budgie (issue #9)

Phase 1 archive: PR #11 (`docs/macos-parity-phase1/`, untouched by this
PR). This document audits every Phase 1 category against the current
Linux setup in this repo and records adopt / trial / reference /
discard verdicts with reasoning. Trial artifacts live in
`proposed/`; nothing here rewrites live configs sight-unseen.

Host honesty: this evaluation was prepared from the macOS host against
the repo. Checks that need the running Linux system (reboot
persistence, visual/trackpad feel, lid-close) are written as an
explicit test protocol (§7) — no Linux result below is claimed as
observed. Static checks that could run here did run (§8).

## Verdict summary

| Phase 1 finding | Verdict | Linux mechanism |
| --- | --- | --- |
| Per-panel ICC (P3 primaries, measured `curv` TRC, D65) | **Adopt (trial script)** | colord user profile (`proposed/apply-phase2-trial.sh`) |
| Live shim 3476x2256@2x (1738x1128 logical) | **Keep** — deliberate denser workspace, inside macOS's offered logical range | `budgie/config/display-config-shim.toml` unchanged |
| macOS-default shim variant 3024x1964@2x (1512x982 logical) | Trial (optional A/B) | `proposed/display-config-shim.macos-default.toml` |
| VRR (`IsVRR=true`, 120 Hz) vs shim `adaptive_sync=0` | Trial | Flip to `1`, verify no flicker/black screen (§7) |
| `sleep 1` (1 min), `displaysleep 5/10`, `disksleep 10` | Discard 1-min; reference for idle timers | gsettings idle-delay protocol (§2) |
| `hibernatemode 0` + `standby 1` (RAM sleep, no hibernate) | Reference target for #8 | systemd `HandleLidSwitch=suspend` verify |
| `lowpowermode 0`, `womp 0`, `powernap 0`, `tcpkeepalive 0` | Reference (match = defaults) | balanced profile; WoL off verify |
| Battery 205/1000 cycles, 91% health; no macOS charge cap | **Keep Linux 80% cap** (deliberate divergence) | macsmc charge threshold (already set) |
| `tuned-ppd` P-core boost capping (system-notes plan) | **Adopt existing plan** + verify protocol | `tuned` + `tuned-ppd` (§2) |
| HID pointer/scroll accel coefficient tables | Reference target for #7 | `maccurves` fit measurement (§3, `proposed/hid-curves.md`) |
| Tap-to-click ON, natural scroll, momentum | **Adopt (trial script)** | gsettings touchpad keys |
| Palm rejection (`TrackpadHandResting=1`) | Already matched | `disable-while-typing true` (keep) |
| 3-finger drag OFF; swipe/pinch gesture class 2 | Keep labwc swipes; do not add drag | `patches/labwc/` (unchanged) |
| CPU idle bins/clusters (P0 1870 MHz, E 1089 MHz idle) | Reference only | Verify per-profile freq caps (§4) |
| AGX GPU / Metal / VideoToolbox | Incompatible parameters | Asahi stack; `vainfo` checklist (§4) |
| Speaker DSP (AID8 firmware), 48 kHz built-ins | Incompatible here (already correct on Linux) | `speakerguardd-v2` verify (§5) |
| BCM4387 Wi-Fi/BT firmware strings, ES channels | Reference only | `brcmfmac`/`iw` verify (§5) |
| ALSS 4-channel ambient light, auto-brightness | Trial (guarded in script) | gsettings ambient-enabled if present |
| FaceTime camera / ISP | Incompatible (firmware ISP) | V4L2 presence check (§5) |
| NightShift/TrueTone curves | Nothing found to port | No readable curve in Phase 1 (no CoreBrightness domain) |

## 1. Display + color

Numbers (Phase 1 archive): panel 0x610:0xa04e, native 3024x1964,
macOS default logical 1512x982 @120 Hz VRR; macOS also offers logical
1800x1169 (3600x2338 framebuffer) down to 1024x665 — "scaled" modes
render at the listed framebuffer and are compositor-scaled to the
panel. The live Linux shim (3476x2256 @2x = 1738x1128 logical) sits
between macOS default and max, and `scripts/apply-gsettings.sh`
documents it as intentional (with text-scaling 1.046, ~9% smaller
text than native). **Verdict: keep the live shim.** The earlier
"larger than native" flag is resolved: framebuffer-larger-than-panel
is exactly how macOS scaled modes work, not an error.

Remaining display trials (both optional, reversible):
1. A/B the `proposed/` macOS-default shim (1512x982 logical) if the
   denser workspace ever feels wrong; rollback is one `cp` (the trial
   script backs up first).
2. `adaptive_sync` 0→1 for ProMotion-class VRR. macOS runs VRR
   (`IsVRR=true`); whether the Asahi/wlroots path sustains it on this
   eDP panel is a live test (§7) — flicker or blackouts mean revert.

ICC: the per-panel profile (ICC v2.1, Display-P3 primaries identical
to generic Display P3, D65 white point, measured 1024-point `curv`
TRCs with effective gamma ~2.15–2.26) is the one directly portable
color artifact. A loose copy ships in `proposed/MacBookPro18-3-panel.icc`
(sha256 `ccbcc821…f25`, verified identical to the Phase 1 manifest
entry). Adopt via colord: the trial script installs it to
`~/.local/share/color/icc/` (survives reboots; `colormgr get-devices`
verifies assignment). Expected benefit vs no profile / generic gamma
2.2 assumption: correct per-panel gamma + exact P3 primaries in
color-managed apps. This is a measurement-target adoption, not a
calibration claim — no colorimeter was involved on either OS.

## 2. Power, sleep, battery

pmset → Linux mapping (Phase 1: `hibernatemode 0`, `standby 1`,
`powernap 0`, `lowpowermode 0`, `womp 0`, `tcpkeepalive 0`,
`sleep 1`, `displaysleep 5` batt / `10` AC, `disksleep 10`):

- `sleep 1` minute: **discard**. One-minute system sleep is host-OS
  aggressiveness with caffeinate culture around it; adopting it under
  Budgie would break off-screen builds/calls. Linux idle targets to
  trial instead: display off ~5 min, suspend ~15–20 min via
  `gsettings set org.gnome.desktop.session idle-delay 300` (+ suspend
  tuning in tuned/ppd) — protocol in §7.
- `hibernatemode 0`: **reference for #8**. macOS lid-close = RAM sleep
  only. Linux analogue to verify: `HandleLidSwitch=suspend` (not
  `hybrid-sleep`) in `/etc/systemd/logind.conf.d/`, then the §7
  lid-close/deep-sleep/resume cycle. Standby-dump timing has no
  direct systemd equivalent — nothing to copy, behaviour to compare.
- `lowpowermode 0` / `powernap 0` / `womp 0` / `tcpkeepalive 0`:
  reference = balanced defaults; verify Wake-on-LAN stays off.
- Battery: 205 cycles, 91% firmware health (`battery-health` JSON
  agrees; raw registry capacities 6075 mAh design / 5255 mAh nominal
  are a different scale — do not conflate, per Phase 1). No macOS
  charge-limit setting exists in readable dumps, and the Linux 80%
  cap is a deliberate longevity choice documented in
  `docs/system-notes.md`: **keep it**. Arithmetic for expectations:
  80% of design ≈ 87.9% of current full charge (80/91), so the cap
  engages inside the normal daily band — intended behaviour.
- `tuned-ppd`: the system-notes plan (replace placeholder
  `power-profiles-daemon` with `tuned` + `tuned-ppd` so Power Saver
  caps P-core boost on Apple Silicon) is **adopted as-is**; Phase 1
  adds targets to verify against, not new tunables. macOS exposes no
  copyable boost knob (XCPM/firmware; idle P0 bins peak at the
  3228 MHz step in `powermetrics-sudo.txt`). Verification is
  procedural (§7): per-profile `scaling_max_freq` on the P policies
  must actually drop in powersave, and `tuned-adm active` must show
  the ppd profile. No invented tuned profile file is shipped — a
  wrong `tuned` plugin config for ASi would be worse than none.

## 3. Input: trackpad curves, gestures, keyboard

Decoded tables ship in `proposed/hid-curves.md` (generated from the
Phase 1 archive, 10 entries each, 16.16 fixed point):

- Pointer (`HIDTrackpadAcceleration`): linear tangent speed
  7.40→7.00, parabolic-root speed 21→12, parabolic gain 0→1.88,
  cubic gain 0→0.36 across indices 0→3.0. I.e. macOS blends from a
  pure linear gain into parabolic/cubic terms as its internal speed
  index rises — a soft knee, not libinput-adaptive's threshold snap.
- Scroll (`HIDTrackpadScrollAcceleration`): linear gain 1.00→0.55,
  linear tangent 6.0→7.8, parabolic root constant 12.0, parabolic
  gain 0→2.40. Scroll resolution 26214400 raw (= 400 fixed-point).
- Tangent-speed units are HID-native; mm/s conversion needs device
  calibration (libinput reports the same SPI device, so fit
  comparatively — §7 speed-sweep protocol — rather than unit-algebra).

Verdicts:
- **Reference target for #7**: either `maccurves` (current
  system-notes choice, patched libinput) or `omarchy-trackpad-plus`
  must reproduce these endpoint curves under measured speed sweeps
  before either claims macOS feel. The tables above are the target;
  GNOME `adaptive` + `speed 0.1` (current `apply-gsettings.sh`) is a
  placeholder until measured — do not tune speed by feel alone.
- **Adopt (trial script)**: tap-to-click ON (`Clicking=1`) and
  natural scrolling ON (macOS trackpad default; momentum stays a
  libinput property). Both are one gsettings command to undo.
- **Keep**: `disable-while-typing true` already matches
  `TrackpadHandResting=1` palm policy; `accel-profile 'adaptive'`
  until the #7 fit lands.
- Gestures: macOS 3/4-finger swipe+pinch (class 2) maps to the labwc
  workspace swipes already patched in this repo; three-finger *drag*
  is OFF on macOS — do not bind drag. Keyboard backlight curve is
  firmware-side on both OSes (separate HID device in Phase 1); no
  port available. Function-key row: Phase 1 found no remapping
  defaults worth porting (keyboard domain absent).

## 4. CPU / GPU / media

- CPU: 6P+2E with two P clusters (powermetrics P0/P1) — Linux cpufreq
  policies must be read, not assumed (§7: record
  `scaling_policy`/`scaling_max_freq` per policy per
  `powerprofilesctl` mode; powersave must cap P policies visibly).
  Idle bins from Phase 1 (P0 HW-active 1870 MHz, 1752 MHz dominant;
  E 1089 MHz; combined idle ~163 mW clean sample) are sanity targets
  for "is the Linux idle governor sane", not settings to copy.
- GPU: AGXG13X/Metal parameters do not transfer to the Asahi Vulkan
  stack. **Incompatible** — nothing to integrate.
- Media: Phase 1 did not probe VideoToolbox capabilities (needs a
  dedicated checker). Linux side is a checklist (`vainfo` codec list
  vs actual playback), tracked as still-open from Phase 1.

## 5. Audio, wireless, camera, ambient light

- Audio: macOS exposes only built-in 48 kHz speaker/mic devices; the
  tuning that matters (AID8) already lives Linux-side in
  `speakerguardd-v2` (`sgv2.voicing.j314`). **Incompatible/no-op** —
  verify the sink exists after `aurora-speaker-upgrade` (§7); there
  is no EQ curve in Phase 1 to port.
- Wireless: BCM4387 firmware strings (`wl0 … 20.10.1215…`, BT
  `24.2.643.5969`, country ES) are reference only — version strings
  are not comparable across OS vendor trees. Verify on Linux:
  `dmesg | grep brcmfmac`, `iw reg get` (expect ES or unset),
  channel list vs Phase 1 (2.4 GHz 1–11, 5 GHz 36–165 subset).
- Camera: FaceTime HD via firmware ISP — **incompatible**. Presence
  check only (`/dev/video*`, `v4l2-ctl --list-devices`).
- Ambient light (ALSS 4-channel, auto-brightness on): **trial**,
  guarded in the trial script (sets `ambient-enabled` only if the
  gsd power schema exposes it). Phase 1 found no numeric lux curve,
  so this is behaviour parity, not curve parity.
- NightShift/TrueTone: no curve, domain, or setting was extractable
  in Phase 1. **Nothing to port**; Linux night-light remains a
  separate user choice.

## 6. Persistence checklist (run on Linux, §7)

| Item | Survives reboot? | Verify with |
| --- | --- | --- |
| Live display shim (kept) | Yes — file in `~/.config/budgie-desktop/` | `wlr-randr`, visual logical size |
| Trial macos-default shim | Yes — same file (backup: `.bak-phase2`) | Same + rollback one `cp` |
| ICC colord profile | Yes — `~/.local/share/color/icc/` | `colormgr get-devices` after reboot |
| Tap-to-click / natural-scroll | Yes — dconf user db | `gsettings get …` after reboot |
| `tuned-ppd` profile | Yes — tuned service | `tuned-adm active`, `powerprofilesctl get` |
| 80% charge cap | Yes — if set via sysfs-persisting service/udev | `charge_control_end_threshold` after reboot |
| Lid-close suspend | Yes — logind drop-in | §7 cycle + `journalctl -b -1` wake reason |
| `maccurves` (when #7 lands) | Depends on install method | Reboot + speed-sweep spot check |

## 7. Linux live-test protocol (not yet run — needs the Linux boot)

1. Display: `wlr-randr` shows 120 Hz at chosen logical size; A/B
   shim (optional); try `adaptive_sync=1` 10 min (flicker/black =
   revert). ICC: assign profile, reboot, `colormgr get-devices`
   still lists it; grayscale/photo sanity in a color-managed app.
2. Power: `powerprofilesctl set power-saver|balanced|performance`;
   record `scaling_max_freq` per cpufreq policy per mode (P policies
   must cap in powersave). Lid-close → wait ≥ standby-scale interval
   → resume (feeds #8): record wake reason in `journalctl`, success =
   clean resume, no hybrid-sleep disk writes.
3. Battery: read charge threshold sysfs after reboot (§6); confirm
   charging stops at 80%.
4. Input feels: speed sweeps (`libinput debug-events` while moving
   at controlled speeds) vs `proposed/hid-curves.md` endpoints;
   tap-to-click + natural-scroll daily check for 2 days.
5. Audio/wireless/camera presence checks per §5; `vainfo` capture
   for the media-parity gap.
6. Reboot once; re-run §6 verify column top to bottom.

## 8. Checks run from here (macOS host, this PR)

- `bash -n` on repo scripts + `proposed/apply-phase2-trial.sh`.
- `python3 -m py_compile` per AGENTS.md; `git apply --stat` patch sanity.
- TOML parse (python `tomllib`) of live + proposed shims.
- ICC sha256 equality: loose copy == Phase 1 manifest value.
- HID table regeneration: 10 pointer + 10 scroll entries re-decoded
  from the archive (script output = `proposed/hid-curves.md`).
- Secret scan of new docs (Phase 1 literals + MAC regex): clean.
- PR #11 branch/head untouched (`ee38f17` at last push; re-verified
  after this PR).

## Adopted vs discarded (explicit, per issue Phase 2)

Adopt/trial now (artifacts shipped): per-panel ICC via colord,
tap-to-click + natural-scroll, guarded ambient auto-brightness,
optional macOS-default shim A/B, `tuned-ppd` verification protocol.
Keep as-is: live shim values, 80% battery cap, `speakerguardd-v2`,
labwc swipes, disable-while-typing. Reference only: HID tables (for
#7), pmset timers/`hibernatemode 0` (for #8), idle CPU bins, BCM4387
strings. Discard: macOS 1-minute sleep, any AGX/Metal parameter
transfer, camera/ISP and speaker-DSP "ports" (firmware-side).
Incompatible/redundant: NightShift curve port (nothing found),
EDID-as-file workflow (Linux reads DRM EDID directly).

