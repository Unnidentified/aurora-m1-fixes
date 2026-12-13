# Phase 1 (macOS) parity extraction — aurora-m1-fixes#9

> Expanded evidence: see `AUDIT.md` (this directory) + `supplement/`
> for decoded timings, brightness curves, 7-day pmset statistics,
> full battery/SMC/HID inventories, and the load probe.

Extracted on the booted macOS install. For the Linux (Phase 2) agent:
start here, then open the raw files cited per section. All paths below are
relative to this archive root (`phase1-macos-parity/`).

## Capture metadata

- Captured: 2026-12-13T00:11Z (script run) + same-session follow-ups up to 00:12Z.
- Host: `MacBookPro18,3` (J314s, 14-inch M1 Pro), model `MKGR3B/A`,
  Apple M1 Pro (6 Performance + 2 Efficiency cores), 16 GB.
- OS: macOS 27.3 (build `26C5035r`), Darwin `27.3.0` kernel
  `xnu-13432.60.57~99/RELEASE_ARM64_T6000`, arm64.
- Firmware: system `20457.60.65.0.1` (see `00-baseline/host.txt`,
  `00-baseline/system_profiler-hardware.txt`).
- Method: `capture-phase1.sh` (included in the tarball) — non-sudo only
  (`sudo -n true` fails, `sudo_noninteractive_exit=1`). Sudo follow-ups
  were then run 2026-12-13 with SIP disabled (`csrutil status: disabled`,
  `spctl`: assessments disabled — `00-baseline/sip-sudo.txt`); the
  password was supplied via T3 Code's secure secret card and is not
  recorded in any file. Remaining gaps are in `SUDO-FOLLOWUPS.txt`.
- Redaction: machine serial / IOPlatformUUID / provisioning UDID / MLB
  serial / battery serial / panel serial / camera Unique ID / all MAC
  addresses / NVRAM boot-volume GUIDs / username in paths were replaced
  with `REDACTED` before packaging. Display UUIDs were kept because the
  per-panel ICC filename embeds them and Phase 2 needs the mapping.
  Verification: re-grep every redacted literal + MAC pattern (see README).

## 00 Baseline hardware / firmware

Files: `00-baseline/` (host.txt, sw_vers.txt, sysctl-hw.txt,
system_profiler-*.txt, ioreg-full.txt, ioreg-platform.txt, usb-tree.txt,
pci-tree.txt, kextstat.txt, kmutil-loaded.txt, systemextensions.txt,
nvram.txt, diskutil-list.txt, sysctl-all.txt, csrutil.txt, fdesetup.txt,
extensions-dir.txt, launchctl-print-system.txt).

Key facts:
- Model `MacBookPro18,3`, target `J314sAP`, compatible
  `J314sAP, MacBookPro18,3, AppleARM` (`ioreg-platform.txt`).
- 257 loaded kexts (`kextstat.txt`), incl. `com.apple.driver.AppleSMC
  (3.1.9)`, `AppleARMPMU (1.0)`, `AppleMultitouchDriver (1010.4)`.
- NVRAM readable without sudo (exit 0, `nvram.txt`). Notable: `auto-boot
  true`, `boot-command fsboot`, `prev-lang:kbd en:2`, `supervised false`,
  `wlancprops` carries regulatory region string `maldives`, country
  byte `4.7`. `boot-volume`/`upgrade-boot-volume` GUIDs redacted.
- SIP/FileVault state in `csrutil.txt` / `fdesetup.txt`.

## 01 Display + color (primary focus)

Files: `01-display/` (system_profiler-displays.txt,
system_profiler-graphics.txt JSON, ioreg-clcd.txt, ioreg-display.txt
[empty: no AppleDisplay class on Apple Silicon], ioreg-framebuffer.txt
[empty], ioreg-backlight.txt [empty], windowserver-displays-plutil.txt,
com.apple.windowserver.displays.plist, DisplayProductID-a04e override,
display-override-610-a04e.txt, icc/, icc-manifest.txt, icc-listing.txt,
icc-internal-summary.txt, icc-curv-probe.txt, defaults-*.txt).

Panel + active mode:
- Built-in Liquid Retina XDR, vendor `0x610`, product `0xa04e`
  (`system_profiler-graphics.txt` JSON), Display UUID
  `37D8832A-2D66-02CA-B9F7-8F30A301B230` (kept, see redaction note).
- Native panel: 3024x1964 (`DisplayWidth`/`DisplayHeight` in
  `ioreg-clcd.txt`). Default logical: **1512x982 @ 2x, 120 Hz, VRR on**
  (`windowserver-displays-plutil.txt` CurrentInfo: Wide 1512, High 982,
  Scale 2, Hz 120, IsVRR true, Depth 8). Auto-brightness: Yes.
- Override file `DisplayVendorID-610/DisplayProductID-a04e`:
  `display-refresh-rate-policy = 1` (ProMotion), `IOGFlags = 4`,
  scale-resolutions framebuffers 3600x2338, 3024x1964, 2704x1756,
  2296x1490, 2048x1330, 2560x1600(+flag), 1920x1200(+flag)
  (decoded in `display-override-610-a04e.txt`).
- TimingElements (CLCD): preferred element is 3024x1964 @ 120 Hz
  (vertical SyncRate 7864320 = 120*65536); other elements @ 60 Hz
  (3932160), 48 Hz (3145728), 50 Hz DCI-range variant (3276800).
  Horizontal totals 3104 (2592 for the low-clock element). Full blob in
  `ioreg-clcd.txt` (`TimingElements`, `ElementData` hex).

Color (the portable artifact):
- Per-panel calibrated profile (the key Phase 2 input):
  `icc/Library_ColorSync_Profiles/Color LCD-37D8832A-2D66-02CA-B9F7-8F30A301B230.icc`
  (4076 bytes, ICC v2.1, class `mntr`, RGB->XYZ).
  Tags (`icc-internal-summary.txt`, `icc-curv-probe.txt`):
  white point XYZ (0.95045, 1.00000, 1.08905) ~ D65;
  primaries rXYZ (0.51512, 0.24120, -0.00105),
  gXYZ (0.29198, 0.69225, 0.04189), bXYZ (0.15710, 0.06657, 0.78407)
  — identical to the generic `Display P3.icc` primaries;
  TRCs are measured `curv` tables (1024 entries, identical R=G=B,
  effective gamma ~2.15 @ x=0.25 rising to ~2.26 @ x=0.75), unlike the
  generic parametric curve.
- Generic profiles retained for reference: `Display P3.icc` (v4, para
  type 3: gamma 2.4, a=0.94786, b=0.05214, c=0.07739, d=0.04045, same
  primaries, D65 wtpt with `chad`), sRGB, AdobeRGB1998, ITU-709/2020,
  ROMM, DCI(P3) (`icc/System_Library_ColorSync_Profiles/`).
- `/Library/ColorSync/Profiles/Display*` also holds `LG TV-*.icc` and
  `Panasonic-TV-*.icc` (external displays, not this panel).
- No user ColorSync directory exists (`~/Library/ColorSync` absent);
  no EDID string property exists on Apple Silicon — timings live in
  CLCD `TimingElements`/`ElementData` (above). Linux reads the real
  EDID from the DRM connector; treat CLCD timings as reference only.
- Backlight/ALS: `ALSSChannelCount=4`, `ALSSWindowCount=64`,
  `ALSSSupported=No` (sensor service is separate), `AmbientBrightness`
  raw fixed-point present, `BLNitsCap=29779522`, `Brightness_Scale=70313`
  (raw values in `ioreg-clcd.txt`; divide by 65536 for 16.16 fixed point
  where applicable). `defaults-universalaccess.txt` holds Reduce
  transparency/motion style toggles. No `com.apple.CoreBrightness`
  domain (`defaults-corebrightness.txt`). Sudo-only NVRAM adds two keys
  with no non-sudo counterpart: `backlight-nits = 0x00543edb`
  (5521115; /65536 = 84.25 — units unconfirmed, likely 16.16 nits at
  capture brightness) and `battery-health` JSON (see 02).

Linux contrast (from `aurora-m1-fixes/budgie/config/display-config-shim.toml`):
the shim currently forces 3476x2256 @ 120 Hz (refresh 120001) at 2.0x.
macOS default logical is 1512x982 @2x = 3024x1964 framebuffer. Phase 2
should reconcile the shim framebuffer size against this (the 3476x2256
canvas is larger than native — verify whether Budgie/labwc needs it).

## 02 Power / sleep / thermal / battery

Files: `02-power/` (pmset-g.txt, pmset-custom.txt, pmset-assertions.txt,
pmset-batt.txt, pmset-ps.txt, pmset-therm.txt, pmset-log-tail.txt,
system_profiler-power.txt, ioreg-battery.txt, ioreg-power.txt,
ioreg-smc.txt, sysctl-thermal.txt, powermetrics-probe.txt,
powermetrics-note.txt; sudo additions: powermetrics-sudo.txt,
powermetrics-samplers-probe.txt, pmset-log-sudo-full.txt,
pmset-log-sudo-tail2000.txt, pmset-log-sleepwake.txt,
ioreg-smc-sudo.txt).

Current policy (`pmset -g custom`; identical AC/Battery except display):
- `hibernatemode 0` (RAM sleep only, no hibernatefile writes in normal
  idle sleep), `standby 1`, `powernap 0`, `SleepServices 0`,
  `tcpkeepalive 0`, `womp 0` (no wake-on-LAN), `lowpowermode 0`,
  `sleep 1` (system sleep after **1 minute** idle — aggressive),
  `displaysleep 5` (battery) / `10` (AC), `disksleep 10`,
  `ttyskeepawake 0`, `lessbright 0` (battery). No `autopoweroff` key
  present (platform default on this model).
- Capture caveat: `pmset -g` showed sleep *prevented* by
  `caffeinate` + `byper` (4h assertions in `pmset-assertions.txt`) —
  those are this session's tools, not OS defaults. Policy values above
  are the stored settings regardless.
- Relevant to #8 (lid-close): there is no `disableurllist` equivalent;
  lid close on this OS = RAM sleep (`hibernatemode 0`). Deep-sleep /
  standby-dump behavior needs a lid-close + wait test with sudo
  `pmset -g log` (see gaps).

Battery (`system_profiler-power.txt`, `ioreg-battery.txt`):
- Pack `bq40z651`, firmware `0x00000b00`, hardware rev `0x0100`,
  cell rev `0x4814` (serial redacted). Design cycles 1000;
  cycle count **205**; firmware health "Maximum Capacity 91%",
  Condition Normal (registry `MaxCapacity=100` is a different scale —
  do not conflate). At capture: 28% charge, not charging (on battery),
  pack voltage 11108 mV. `Amperage` reads as unsigned-wrapped negative
  while discharging.
- Sudo NVRAM `battery-health` JSON corroborates firmware health
  (`Maximum Capacity Percent: 91`, `ncc: 87`) — `00-baseline/nvram-sudo.txt`.
- No charge-limit (80%) NVRAM/setting was found in the readable dumps;
  macOS charge limiting uses the SMC/`pmset` offline mechanisms —
  Phase 2: compare against the Linux 80% cap (`docs/system-notes.md`)
  and decide target semantics, do not assume parity mechanism.

Thermal/SMC:
- `pmset -g therm`: no thermal/performance warnings recorded.
- SMC/PMU sensors surface as `AppleSMCKeysEndpoint` HID services
  (see `03-input/hidutil-list.txt`: PMU ibuck/vbuck/tdie/tdev nodes)
  and `AppleSMC (3.1.9)` kext.
- Sudo `powermetrics -A -n 5 -i 1000 --show-pstates --show-plimits`
  (`02-power/powermetrics-sudo.txt`, idle): thermal pressure
  **Nominal** in every sample; no plimits recorded. Combined
  CPU+GPU+ANE power ranged 262 mW–3.06 W across 1 s samples (first
  sample carries powermetrics' own startup load); a clean idle sample
  read CPU 144 mW, GPU 19 mW, ANE 0 mW (163 mW combined). P0-cluster
  HW active 1870 MHz at 12.8% residency (dominant bin 1752 MHz),
  E-cluster 1089 MHz at 19.6%, GPU 480 MHz at 2.8% residency.
- Honest limit: fan RPM / per-sensor temperatures are **not exposed**
  by powermetrics text mode on this build (no `smc` sampler:
  `powermetrics-samplers-probe.txt`) and the sudo SMC ioreg dump
  (`ioreg-smc-sudo.txt`) contains zero fan keys. Values need a
  dedicated SMC tool (none installed) — tracked as remaining gap.
- Sleep history (`pmset-log-sudo-full.txt`, 18671 lines; extracts in
  `pmset-log-sleepwake.txt`): `Total Sleep/Wakes since boot … :4`
  (boot 2026-12-12 21:08 +0100). Few sleeps this boot — lid-close /
  deep-sleep behaviour for #8 still needs a dedicated cycle test.

## 03 Input: trackpad / keyboard / HID

Files: `03-input/` (defaults-trackpad.txt, defaults-pointer.txt,
defaults-global.txt, defaults-keyboard.txt [domain absent],
ioreg-trackpad.txt, ioreg-integrated-trackpad.txt, ioreg-keyboard.txt
[empty: SPI device, not USB], ioreg-hid-devices.txt, hidutil-list.txt,
system_profiler-usb.txt).

Device: SPI `AppleMultitouchDevice` 05ac:0342 "Apple Internal Keyboard /
Trackpad" (`hidutil-list.txt`); separate `Keyboard Backlight` HID
device. Keyboard backlight curve itself is firmware-driven (no numeric
curve in readable defaults).

Trackpad preferences (`defaults-trackpad.txt`, user setting):
- Tap-to-click ON (`Clicking=1`), force-touch click reporting
  suppressed (`ForceSuppressed=1`; global `com.apple.trackpad.forceClick=0`),
  momentum scrolling ON (`TrackpadMomentumScroll=1`,
  `TrackpadScroll=1`, `TrackpadHorizScroll=1`), pinch/rotate ON,
  right-click (two-finger) ON, hand-resting/palm rejection ON
  (`TrackpadHandResting=1`), three-finger drag **OFF**
  (`TrackpadThreeFingerDrag=0`), gestures schema v12 with
  3/4-finger swipe+pinch = 2 (Mission Control / App Expose class),
  two-finger double-tap = 1, USB mouse does not stop trackpad (0).

Pointer/scroll tuning (the `maccurves` reference — see #7):
- Types: `HIDPointerAccelerationType=HIDTrackpadAcceleration`,
  `HIDScrollAccelerationType=HIDTrackpadScrollAcceleration`.
- `HIDScrollResolution` (X/Y/Z) = 26214400 (= 400 * 65536).
- Full coefficient tables are in `ioreg-trackpad.txt`:
  `HIDAccelCurves` (e.g. index 0: GainLinear 65536, TangentSpeedLinear
  484966, TangentSpeedParabolicRoot 1376256 — 16.16 fixed point),
  `HIDScrollAccelCurves` (index 0: 65536 / 393216 / 786432),
  `HIDPointerAccelerationTable`, `HIDScrollAccelerationTable`
  (hex kernels). `defaults-pointer.txt`: `ScrollS=4`, `ScrollSSize=30`,
  `ScrollV=1`, `ScrollH=1` (mouse wheel scaling class).
- Phase 2 note: #7 (maccurves vs omarchy-trackpad-plus) should fit
  libinput curves against these tables, not against defaults alone.

## 04 CPU / GPU / performance

Files: `04-cpu-gpu/` (sysctl-cpu.txt, sysctl-perf-filtered.txt,
sysctl-all-filtered.txt = full `sysctl -a`, ioreg-gpu.txt,
ioreg-gpu2.txt, system_profiler-graphics2.txt).

- CPU: Apple M1 Pro, 6P + 2E (`hw.perflevel0` Performance: L1i 192KB,
  L1d 128KB, L2 12MB shared by 3; `hw.perflevel1` Efficiency: L1i 128KB,
  L1d 64KB, L2 4MB by 2). No turbo/C-state sysctl knobs on this OS —
  frequency/P-state behaviour is firmware + XCPM; idle behaviour is
  now captured via sudo `powermetrics --show-pstates` (see 02:
  P0 1870 MHz, E 1089 MHz, bins listed) — load behaviour still open.
  Linux analogue is
  `tuned-ppd` P-core boost capping (system-notes) — target behaviour,
  not a copyable parameter.
- GPU: 14 cores, `AGXAcceleratorG13X` / Metal 4
  (`ioreg-gpu.txt`: `IONameMatched gpu,t6000`, IOSourceVersion
  363.3.1). Hardware media (VideoToolbox encode/decode) was not probed
  non-sudo; Linux VA-API/AV1-on-M1-Pro parity is a separate check.

## 05 Audio / wireless / camera / sensors

Files: `05-audio-wireless-sensors/` (system_profiler-audio.txt,
ioreg-audio.txt, defaults-audio.txt, system_profiler-bluetooth.txt,
system_profiler-airport.txt, system_profiler-camera.txt,
networksetup-hardwareports.txt, ioreg-camera.txt, ioreg-ambient.txt).

- Audio: `MacBook Pro Speakers` built-in 2ch @ 48 kHz (default output),
  `MacBook Pro Microphone` 1ch @ 48 kHz (default input). Speaker DSP/EQ
  lives in the firmware/AID8 tuning that Linux `speakerguardd-v2`
  consumes (`sgv2.voicing.j314`) — no portable EQ curve exists in
  readable macOS files; CoreAudio topology is in `ioreg-audio.txt`.
- Wireless: BCM4387 combo — Wi-Fi (0x14E4, 0x4387) fw
  `20.10.1215.0.8.7.211`, country ES, 802.11a/b/g/n/ac/ax incl.
  2.4 GHz ch 1-11 and 5 GHz ch 36-165 lists; Bluetooth BCM_4387 fw
  `24.2.643.5969` (0x004C:0x4A04). All MACs redacted; firmware strings
  retained as Linux `brcmfmac` reference. en0/en1-en3(en4-6 adapters)/
  bridge0 inventory in `networksetup-hardwareports.txt`.
- Camera: FaceTime HD Camera (Unique ID redacted). ISP properties in
  `ioreg-camera.txt` (sparse — most ISP tuning is firmware-side).
- Ambient light: see 01 (ALSS 4-channel). No separate readable lux
  curve; `defaults-ambientdisplay.txt` domain absent.

## Gaps (updated after sudo run)

Done with sudo (2026-12-13, SIP disabled):
- `sudo powermetrics -A … --show-pstates --show-plimits` idle baseline
  (`02-power/powermetrics-sudo.txt`): Nominal pressure, idle power
  samples, P-state bins. Fan RPM not exposed (see 02).
- `sudo nvram -p` (`00-baseline/nvram-sudo.txt`): exactly two extra
  keys vs non-sudo — `backlight-nits`, `battery-health`.
- `sudo pmset -g log` full (`02-power/pmset-log-sudo-full.txt`).
- `sudo system_profiler SPiBridgeDataType`
  (`05-…/system_profiler-spibridge-sudo.txt`): mBoot
  20457.60.65.0.1, Secure Boot Permissive, SIP Disabled, SSV Enabled,
  CTRR Disabled, Allow All Kernel Extensions Yes. (Boot UUID redacted.)

Still open (need directed tests, not just elevation):
1. `powermetrics` under synthetic CPU/GPU load (fan/thermal curve,
   sustained clocks) — plus an SMC tool (`istats`/`smctool`, none
   installed) for fan RPM / sensor temps.
2. `sudo pmset -g log` across an actual lid-close → deep-sleep →
   resume cycle (feeds #8): wake reason + `hibernatemode 0` standby
   timing. Only 4 sleep/wakes recorded this boot.
3. VideoToolbox hardware encode/decode capability probe (media
   parity) — needs a dedicated checker, not system_profiler.

## Preliminary Phase 2 mapping (non-binding — Phase 2 decides)

| Finding | Verdict hint | Linux mechanism |
| --- | --- | --- |
| Per-panel ICC (P3 primaries, measured curv TRC, D65) | Portable | `colord` profile for the eDP connector; verify with `colormgr` |
| 1512x982@2x 120Hz VRR default; scale-resolutions list | Reference target | Budgie display shim / labwc output config; reconcile 3476x2256 canvas |
| `hibernatemode 0`, standby, 1-min sleep, displaysleep 5/10 | Reference target | `tuned-ppd` + systemd sleep config; test lid-close (#8) |
| Battery 205/1000 cycles, 91% health | Reference only | Kernel `power_supply` + 80% charge cap already set |
| HIDAccel/HIDScrollAccel coefficient tables | Reference target | `maccurves` (patched libinput) fit vs #7 alternatives |
| Trackpad gesture map (3-finger drag OFF, momentum ON) | Portable behaviour | labwc binds + gsettings (`apply-gsettings.sh`) |
| P/E cluster sizes, AGX GPU | Incompatible (info only) | `tuned-ppd` boost caps; Asahi GPU stack |
| Speaker DSP (AID8) | Incompatible here | `speakerguardd-v2` firmware path (already Linux-side) |
| BCM4387 fw strings / ES channels | Reference | `brcmfmac` firmware version check on Linux |

## Provenance

Commands: everything in `capture-phase1.sh`, plus follow-ups
(AppleBacklightDisplay/IODisplayConnect probes, Overrides listing +
`610/a04e` plutil, CoreBrightness/windowserver defaults,
powermetrics help, CLCD ALSS greps, `icc_curv` probe, HID curve greps),
then the sudo batch (SIP disabled): `csrutil status`, `spctl --status`,
`sudo nvram -p`, `sudo powermetrics -A -n 5 -i 1000 --show-pstates
--show-plimits`, `sudo pmset -g log`, `sudo system_profiler
SPiBridgeDataType`, `sudo ioreg -c AppleSMCKeysEndpoint`.
Stdout/stderr + exit codes are recorded at the top of each capture file
(`$ <cmd>` first line). Re-run: `./capture-phase1.sh phase1-macos-parity`
from the archive root parent (non-sudo; ~1 min).
