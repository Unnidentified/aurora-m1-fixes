# Expanded Phase 1 audit: macOS hardware/display/power/input evidence

Deepened follow-up to `HIGHLIGHTS.md` for issue #9. Everything here is
evidence extracted from the booted macOS install (27.3, build
`26C5035r`) on `MacBookPro18,3` (J314s, M1 Pro, 16 GB). No Linux
recommendations are made in this document — the Phase 2 agent reads
this audit plus the Phase 1 archive and decides itself. Raw/decoded
tables behind every number live in `supplement/` (this directory) and
in `phase1-macos-parity.tar.gz` (Phase 1 capture, unchanged).

Method additions since `HIGHLIGHTS.md`: SIP disabled throughout
(`csrutil status: disabled`, `spctl`: assessments disabled); sudo
batch via secure secret card; one bounded 14 s all-core load probe
under `powermetrics`; full decode passes (ICC tags for all 28 copied
profiles, CLCD timing elements, 7-day `pmset` log statistics, battery
`BatteryData` fields, SMC/PMU inventory, HID properties in three
layers). Redaction as in `HIGHLIGHTS.md`, extended to CoreBrightness
user UUIDs, Thunderbolt Domain UUIDs/UIDs, NVMe serial, and the
byhost UUID key. Display UUID kept (ICC filename mapping).

## Supplement index (`supplement/`)

| File | Contents | Source |
|---|---|---|
| `timings-decode.txt` | 7 CLCD timing elements decoded | `01-display/ioreg-clcd.txt` |
| `timings-elementdata-words.txt` | ElementData u32 words | same |
| `clcd-scalars.txt` | ~110 CLCD scalar props (3 pipe nodes) | same |
| `icc-all-summary.txt` | Tag summaries, all 28 ICC profiles | `01-display/icc/` |
| `icc-curv-steps.txt` | Internal TRC curve at 64-step intervals | internal ICC |
| `corebrightness-sudo.txt` | Auto-brightness/kbd/NightShift prefs (sudo) | `defaults read com.apple.CoreBrightness` (sudo) |
| `pmset-stats.txt` | 7-day sleep/wake/assertion statistics | `02-power/pmset-log-sudo-full.txt` |
| `battery-full.txt` | All BatteryData + battery scalars, conversions | ioreg-full + ioreg-battery |
| `smc-inventory.txt` | 347-node SMC/PMU tree, 76 PMU products | `02-power/ioreg-smc-sudo.txt` |
| `powermetrics-load.txt` | All-core load probe (8 samples) | sudo powermetrics + busy workers |
| `hid-full.txt` | Trackpad scalars, 3 preference layers, table headers | `03-input/ioreg-trackpad.txt`, hidutil |
| `hid-defaults-template.txt` | Effective HID defaults (accel prefs, key repeat) | SMC dump `HIDEventServiceProperties` |
| `hid-keyboard-backlight-excerpt.txt` | Keyboard Backlight node excerpt | ioreg-full |
| `firmware-inventory.txt` | Raw firmware/version grep (all captures) | 00-baseline + 05 |
| `kexts-relevant.txt` | 49 matching loaded-kext lines with versions | `00-baseline/kextstat.txt` |
| `sysctl-relevant.txt` | Relevant sysctl keys present + searched absences | `sysctl -a` |
| `usb-tb-tables.txt` | USB (none attached) + Thunderbolt buses | system_profiler |
| `defaults-keys.txt` | Key inventories: global/universalaccess/byhost/trackpad | Phase 1 defaults captures |
| `audio-ioreg-summary.txt` | Audio class probe results (empty classes) | ioreg probes |
| `system_profiler-nvme-sudo.txt` | Internal SSD model/revision/volumes | sudo SPNVMeDataType |
| `display-models-dir.txt` | Overrides/Models listing (TIFF thumbnails only) | sudo ls |
| `sudo-diff.txt` | Sudo vs non-sudo full ioreg class delta | both full dumps |
| (not committed) | `ioreg-sudo-full.txt`, `system_profiler-sudo-full.txt` | Compared locally, proven redundant (see §0) |

## 0. Baseline consolidation

Firmware / version inventory (curated; raw grep in supplement):

| Component | Version / identifier | Source |
|---|---|---|
| System firmware | `20457.60.65.0.1` | SPHardware |
| iBridge boot ROM (mBoot) | `20457.60.65.0.1` | SPiBridge (sudo) |
| Secure Boot / SIP / SSV / CTRR | Permissive / Disabled / Enabled / Disabled; all kexts allowed | SPiBridge |
| Kernel | Darwin 27.3.0 `xnu-13432.60.57~99` RELEASE_ARM64_T6000 | `host.txt` |
| GPU driver | AGXG13X `IOSourceVersion 363.3.1`, vendor `0x106b` | `04-cpu-gpu/ioreg-gpu.txt` |
| Wi-Fi BCM4387 (0x14E4,0x4387) | `wl0: Aug 11 2026 … 20.10.1215.0.8.7.211 FWID 01-46bb1917` | SPAirPort |
| Bluetooth BCM_4387 (0x004C:0x4A04) | `24.2.643.5969` | SPBluetooth |
| Battery gauge `bq40z651` | fw `0x00000b00` (= GasGauge 2816), hw `0x0100`, cell `0x4814` | SPPower / BatteryData |
| Internal SSD APPLE SSD AP0512R | rev `591.40.3`, TRIM Yes, SMART Verified | supplement NVMe |
| Thunderbolt NHI | kext `AppleThunderboltNHI (7.2.81)`, IOThunderboltFamily `9.3.3` | kexts-relevant |

Relevant loaded kexts (selection; full filtered list in supplement):
`AppleSMC (3.1.9)`, `AppleARMPMU (1.0)`, `AppleMultitouchDriver
(1010.4)`, `IOHIDFamily (2.0.0)`, `IOAudio2Family (1.0)`,
`AudioDMAController-T600x (620.2)`, `AppleEmbeddedAudioLibs (600.6)`,
`IOBluetoothFamily (9.0.0)`, `AppleBluetoothModule (1)`,
`AppleBCMWLANCore (1.0.0)`, `AppleH13CameraInterface (11.4.0)`,
`AppleH11ANEInterface (10.203.200)`, `IOThunderboltFamily (9.3.3)`.
257 kexts loaded total. CLCD/display drivers are kernel-internal on
Apple Silicon (no separate loaded kext line).

Storage (sudo SPNVMe): 512 GB internal, GPT. Volumes: iSCPreboot,
Macintosh HD 414 GB (APFS), `Aurora Fedora Remix - Data` 2.5 GB
(APFS), `EFI - AUROR` FAT32, `disk0s5` 1.07 GB Linux filesystem,
`disk0s6` 75.9 GB Linux filesystem, Recovery. (Dual-boot layout as
found; serial redacted in supplement copy.)

Thunderbolt: 3 buses (receptacles 1–3), each "Up to 40 Gb/s",
`Status: No device connected` at capture; Domain UUIDs/UIDs redacted
in supplement. USB: `system_profiler SPUSBDataType` enumerates no
devices (internal keyboard/trackpad are SPI, see §3).

Sudo vs non-sudo full dumps: class-inventory delta is nil — no class
exists only under sudo; counts differ by −3 `RootDomainUserClient`
and −1 `IOSurfaceRootUserClient` (session churn). Byte sizes:
ioreg 5,055,789 (sudo) vs 5,053,588; system_profiler 5,911,511 (sudo)
vs 5,933,788. Conclusion: non-sudo full captures already expose the
same device tree; sudo adds values (CoreBrightness, powermetrics,
NVMe detail, SPiBridge policy), not nodes. Full sudo dumps are
therefore not committed.

## 1. Display deepening

Timing elements decoded (`supplement/timings-decode.txt`; seven
entries = six elements on the internal pipe plus the preferred
element repeated on the second CLCD node). All are 3024x1964 active,
8-bit depth, colorimetry value 16, EOTF 0, DSC not required
(`SupportsDSC=0`):

| ID | Vertical rate (precise) | H total/active/back/sync/front | V total/active/back/sync/front | Notes |
|---|---|---|---|---|
| 2 | 120.000 Hz (120.000) | 3104/3024/40/32/8 | 2160/1964/86/8/102 | Preferred |
| 3 | 60.000 Hz (60.000) | same | same | Promoted |
| 4 | 48.000 Hz (48.000) | same | same | Promoted |
| 5 | 60.000 Hz (59.940) | same | same | 59.94 variant |
| 6 | 48.000 Hz (47.952) | same | same | 47.952 variant |
| 7 | 50.000 Hz (50.000) | same | 2592/1964/86/8/534 | DCI-style blanking |

Horizontal `SyncRate` fixed-point is 259.00 for every element;
vertical SyncRate/65536 gives the rates above. `ElementData` words
are tabulated in the supplement (layout undocumented in the dump;
raw hex remains in `ioreg-clcd.txt`). `MinimumVariableRefreshRate`
and `MaximumVariableRefreshRate` are both 0 in every element —
VRR range negotiation is not expressed in these fields despite
WindowServer reporting `IsVRR=true`.

Scaled-mode framebuffers (override `610/a04e`, logical = framebuffer
/ 2): 3600x2338 (1800x1169), 3024x1964 (1512x982, default), 2704x1756
(1352x878), 2296x1490 (1148x745), 2048x1330 (1024x665), plus flagged
2560x1600 and 1920x1200 entries. Refresh policy value 1.

CLCD scalars (`supplement/clcd-scalars.txt`, 116 lines; value lists
repeat across three pipe nodes, first = internal): `ALSSSupported=No`
on CLCD nodes (sensor service separate), `ALSSChannelCount=4`,
`ALSSWindowCount=64`, `ALSSRGBCoeffsPrecision=8`, `ALSSSumsPrecision=36`;
`AmbientBrightness` internal raw 6813531 (= 103.98 in 16.16 fixed
point; units as stored, not converted here); `BLNitsCap=29779522`;
`Brightness_Scale=70313`; `IOMFBNumLayers` MaxNumLayers=2 with
full-frame-required 0; `TemperatureStructVersion2D=1`,
`enable2DTemperatureCorrection=Yes`, `VUCEnable=Yes`,
`GCPEnabled=No`, `IOMFBBrightnessCompensationEnable=Yes`,
`IOMFBSupportsGPLite=No`, `IOMFBIsHiloDevice=No`,
`DispPerfState=0`. APT feature flags are triplicated per node;
internal-pipe values are the first of each list.

CoreBrightness (sudo, `supplement/corebrightness-sudo.txt`) — the
numeric curves missing from `HIGHLIGHTS.md`:
- Display `AutoBrightnessCurve` v3: (Lux 0 → Backlight 74.87021),
  (Lux 438.2254 → Backlight 1232.316); `LuxThreshold=78.5`;
  `AutoBrightnessGoodCurve` v3: (0 → 81.84041), (438.2254 → 378.7682).
  `AutoBrightnessEnable=1` for display UUID `37D8832A…` (kept).
  `BrightnessLevelNits=356.4244` at capture; `BatteryReductionFactor=1`.
  Backlight units in the curve are the stored strings verbatim —
  no nits conversion is asserted here (compare `backlight-nits`
  NVRAM raw `0x00543edb` = 5521115 in `HIGHLIGHTS.md` §01).
- Night Shift: `AutoBlueReductionEnabled=1`, schedule 22:00–07:00,
  `BlueReductionAvailable=1`, `BlueReductionEnabled=0` at capture,
  `CBBlueLightReductionCCTTargetRaw=5028.764` (K as stored string),
  `Version=1`. True Tone: `CBColorAdaptationEnabled=1`.
- Keyboard backlight prefs are in §3 (same file).

ICC corpus: `supplement/icc-all-summary.txt` tags all 28 copied
profiles (Library + System). Internal panel profile summary is in
`HIGHLIGHTS.md` §01 (`curv` steps in `icc-curv-steps.txt`: identical
R=G=B tables, output 0.0510 @ x=0.25, 0.5237 @ x=0.75). Generic
`Display P3.icc` is the only other profile sharing the panel's exact
primary XYZ triple with a parametric (type-3) TRC. Remaining copied
profiles are generic standards (sRGB, AdobeRGB1998, ITU-709/2020,
ROMM, DCI-P3, CMYK/gray/lab/XYZ generics) plus external-display
profiles (LG TV ×2, Panasonic TV). `Overrides/Models` contains only
`.tiff` thumbnails (no plist tables).

## 2. Power deepening

Seven-day `pmset` log statistics (`supplement/pmset-stats.txt`;
log span 2026-12-06 01:28 +0100 … 2026-12-13 01:15 +0100, 17,840
timestamped lines — the log persists across boots, unlike the
this-boot counter):

- Entering Sleep causes: Maintenance Sleep 172, Clamshell Sleep 43,
  Notification Wake Back to Sleep 2, Idle Sleep 1. (Total Entering
  Sleep lines 218.)
- Wake sources (`: due to` first token): `smc.sysState.Wake` 124,
  `NUB.SPMISw3IRQ` 95, Notification 6, UserActivity 4, HID 3.
  Wake phrases: MaintenanceWake 438, DarkWake from Deep Idle 182,
  Wake from Deep Idle 37.
- Sleep durations (218 samples): min 2 s, median 572 s, max 13,541 s
  (3.76 h), total 82.7 h asleep in ~7 days; ≥3600 s: 38; ≥600 s: 86.
  Sample pattern: hourly maintenance cycles on battery
  (`DarkWake … rtc/Maintenance … 5–7 secs`, then ~3611 s sleeps).
- This boot only: `Total Sleep/Wakes since boot … :4`.
- Assertion-holder log lines (top): coreaudiod 4437, nsurlsessiond
  3229, cloudd 3190, powerd 1261, caffeinate 693, byper 551,
  mDNSResponder 438, WindowServer 306. Stored policy itself is in
  `HIGHLIGHTS.md` §02 (`hibernatemode 0`, `sleep 1`, etc.).

Battery full decode (`supplement/battery-full.txt`, longest of 2
`BatteryData` occurrences): DesignCapacity 6075 mAh,
NominalChargeCapacity 5255 (86.5% of design), AppleRawMaxCapacity /
FullChargeCapacity 5105 (84.0% of design), while firmware health
(SPPower + NVRAM `battery-health`) reports 91% — three distinct
scales coexist; do not conflate. At capture: CurrentCapacity 28%,
RemainingCapacity/AppleRawCurrentCapacity 1404, Voltage 11108 mV,
Temperature 2609 → 26.09 °C, CycleCount 205 (DesignCycleCount9C
1000), PassedCharge 969, ChemID 20882, `BatteryData` DailyMinSoc 28 /
DailyMaxSoc 69 / `PackReserve=150` (raw fields as stored).
`ManufactureDate=58485478797363` is recorded raw — encoding not
asserted. `battery-health` JSON (sudo NVRAM) fields include
`Maximum Capacity Percent: 91`, `ncc: 87`, `nccAvg: 5264`,
`fccDaySampleCount: 115` (full line in `00-baseline/nvram-sudo.txt`
of the archive).

SMC/PMU inventory (`supplement/smc-inventory.txt`): 347 nodes —
100 `AppleARMPMUPowerSensor`, 62 `AppleARMPMUTempSensor`,
162 HID userclients. 76 distinct PMU product names ×2 endpoints
(156 total): temperature (`tdie0–10`, `tdev1–8`, `TP0s/1g/1s/2g/2s/3g`,
`tcal`), current (`ibuck0–10`), voltage (`vbuck0–10`, `ildo0–11`,
`vldo0–11`, `VP0s/0u/1s/2s`, `IP0s/1s/2s`). Readings are HID events,
not static ioreg properties — the static dump is inventory only.
No fan-RPM key exists in the dump (0 `fan` matches).

Powermetrics idle vs load (`02-power/powermetrics-sudo.txt`,
`supplement/powermetrics-load.txt`): idle clean sample CPU 144 mW /
GPU 19 mW / ANE 0 mW; load probe (6 busy workers, battery power,
8×1 s samples) CPU 22.1–22.5 W sustained, GPU 45–59 mW, both P
clusters pinned at the 3036 MHz bin (100% residency; 3228 MHz bin
present in idle histograms at ≤3.1% but unused under load), E-cluster
~2.0 GHz at ~20% residency (2064 MHz bin 92–97% of active time).
Thermal pressure: Nominal in every idle and load sample; no plimits
recorded in either capture.

## 3. Input deepening

Device: SPI `AppleMultitouchDevice` 05ac:0342 "Apple Internal
Keyboard / Trackpad", LocationID 51 (0x33), `ReportInterval=8000`,
`HIDPointerReportRate=120`, `HIDPointerResolution` =
`HIDScrollResolution` (X/Y/Z) = 26214400 raw (400.0 in 16.16 fixed
point), `parser-type=1000`, `TrackpadEmbedded=Yes`,
`SupportsGestureScrolling=Yes`, `HIDPointerButtonCount=3`,
`ForceSupported=Yes`, `ActuationSupported=Yes` (full scalar list in
`supplement/hid-full.txt`). Keyboard and trackpad share the SPI
device (separate HID services: keyboard usage page 1/6, digitizer
13/12 in `hidutil-list.txt`).

Three preference layers coexist and disagree (this matters — cite
the layer, not just the key):

| Key | A: user defaults | B: driver `MultitouchPreferences` | C: effective `HIDEventServiceProperties` |
|---|---|---|---|
| Clicking (tap-to-click) | 1 | 0 | Yes |
| ActuateDetents | 0 | 1 | 0 |
| First/SecondClickThreshold | 0 / 0 | 1 / 1 | (absent in window) |
| TrackpadThreeFingerTapGesture | 2 | 0 | 2 |
| TrackpadThreeFingerDrag | 0 | (absent) | No |
| TrackpadMomentumScroll | 1 | Yes | (absent in window) |
| TrackpadTwoFingerDoubleTapGesture | 1 | 1 | (absent in window) |

Layer B is the embedded `MultitouchPreferences`/
`ApplePreferencesDefaultPreferences` dict in `ioreg-trackpad.txt`;
layer C is the first `HIDEventServiceProperties` window in the SMC
dump (`supplement/hid-defaults-template.txt`). Layer C matches A
where both speak — consistent with C being the merged effective set
(inference, labelled as such). C also carries:
`HIDPointerAcceleration=45056` (0.6875 — exactly the raw Index of
pointer-curve entry 3 below), `HIDMouseScrollAcceleration=20480` and
`HIDTrackpadScrollAcceleration=20480` (0.3125),
`HIDInitialKeyRepeat=500000000` ns (0.5 s), `HIDKeyRepeat=83333333`
ns (~83.3 ms), `HIDF12EjectDelay=250`, `HIDSlowKeysDelay=0`,
`JitterNoClick=1`, `JitterNoMove=1`, `HIDMouseKeysOn=0`,
`MTGestureConfiguration` Version=1 with an override BehaviorID=5
(in `ioreg-smc-sudo.txt`). NSGlobalDomain (63 keys, supplement
`defaults-keys.txt`) contains **no** KeyRepeat/InitialKeyRepeat or
mouse-scaling keys — repeat timing lives only in layer C.

Acceleration coefficient tables (16.16 fixed point, decoded;
`—` = key absent in that entry; full hex kernels in Phase 1
`ioreg-trackpad.txt`: pointer table 771 bytes, scroll table 980
bytes, headers begin `00008000 5553422a 00070000 …`):

Pointer (`HIDAccelCurves`, type `HIDTrackpadAcceleration`):

| # | Index | GainLinear | TangentSpeedLinear | TangentSpeedParabolicRoot | GainParabolic | GainCubic |
|---|---|---|---|---|---|---|
| 0 | 0 | 1.00 | 7.40 | 21.0 | — | — |
| 1 | 0.125 | 0.99 | 7.30 | 20.0 | 0.50 | 0.08 |
| 2 | 0.5 | 0.98 | 7.20 | 19.0 | 0.66 | 0.10 |
| 3 | 0.6875 | 0.96 | 7.10 | 18.0 | 0.83 | 0.12 |
| 4 | 0.875 | 0.94 | 7.00 | 17.0 | 1.00 | 0.15 |
| 5 | 1.0 | 0.92 | 7.00 | 16.0 | 1.15 | 0.18 |
| 6 | 1.5 | 0.89 | 7.00 | 15.0 | 1.30 | 0.21 |
| 7 | 2.0 | 0.86 | 7.00 | 14.0 | 1.45 | 0.24 |
| 8 | 2.5 | 0.83 | 7.00 | 13.0 | 1.66 | 0.28 |
| 9 | 3.0 | 1.00 | 7.00 | 12.0 | 1.88 | 0.36 |

Scroll (`HIDScrollAccelCurves`, type `HIDTrackpadScrollAcceleration`;
no cubic keys in any entry):

| # | Index | GainLinear | TangentSpeedLinear | TangentSpeedParabolicRoot | GainParabolic |
|---|---|---|---|---|---|
| 0 | 0 | 1.00 | 6.00 | 12.0 | — |
| 1 | 0.125 | 0.95 | 6.20 | 12.0 | 0.60 |
| 2 | 0.5 | 0.90 | 6.40 | 12.0 | 0.90 |
| 3 | 0.6875 | 0.85 | 6.60 | 12.0 | 1.20 |
| 4 | 0.875 | 0.80 | 6.80 | 12.0 | 1.40 |
| 5 | 1.0 | 0.75 | 7.00 | 12.0 | 1.60 |
| 6 | 1.5 | 0.70 | 7.20 | 12.0 | 1.80 |
| 7 | 2.0 | 0.65 | 7.40 | 12.0 | 2.00 |
| 8 | 2.5 | 0.60 | 7.60 | 12.0 | 2.20 |
| 9 | 3.0 | 0.55 | 7.80 | 12.0 | 2.40 |

Tangent-speed units are HID-native (no mm/s conversion asserted).

Keyboard backlight (CoreBrightness sudo prefs + HID device):
`KeyboardBacklightAdjustedBrightnessCurve` points
(0 → −2.695084), (70 → 3.810291), (160 → 3.810291), (300 → 0.1466);
`KeyboardBacklightMaxUser=14.66`; `KeyboardBacklightABEnabled=1`;
`KeyboardBacklightMuted=1` at capture; `KeyboardBacklightManualBrightness=0`;
`KeyboardBacklightIdleDimTime=0` (top-level `"Keyboard Dim Time"=0`
agrees); `KeyboardBacklightUserOffset=0`. A separate HID device
named `Keyboard Backlight` exists in `hidutil-list.txt`; node
excerpt in `supplement/hid-keyboard-backlight-excerpt.txt`.

## 4. CPU / GPU / media deepening

Cluster/sysctl facts (`supplement/sysctl-relevant.txt`): perflevel0
Performance 6 CPUs (L1i 192KB, L1d 128KB, L2 12MB shared by 3),
perflevel1 Efficiency 2 CPUs (L1i 128KB, L1d 64KB, L2 4MB by 2),
`hw.nperflevels=2`, `hw.memsize=17179869184`. Searched-and-absent
in `sysctl -a`: `hw.cpufrequency`, `hw.busfrequency`, `machdep.xcpm`,
`kern.xcpm` — no Intel-style frequency sysctls exist on this OS.
Clock/power behaviour is in §2 (powermetrics idle + load:
P0/P1 bins 600–3228 MHz in 12 steps, E bins 600–2064 MHz in 5 steps;
sustained all-core load pins P at 3036 MHz).

GPU snapshot (`04-cpu-gpu/ioreg-gpu.txt`): AGXAcceleratorG13X,
14 cores, Metal 4, `IOSourceVersion 363.3.1`; idle-capture
`PerformanceStatistics`: Alloc system memory 1,453,244,416,
In use system memory 350,633,984, Device/Tiler/Renderer utilization
0%, recoveryCount 0. `powermetrics` GPU: HW active 480 MHz in the
idle capture (bins 389–1296 MHz; residency tables in both captures);
GPU power 19 mW idle / 45–59 mW under CPU load (display pipeline
only). Media acceleration (VideoToolbox) was **not** probed —
capability enumeration needs a dedicated checker; still open.

## 5. Audio / wireless / camera / sensors deepening

Audio: `IOAudioDevice`, `AppleAudioDevice`, and `IOAudioEngine`
ioreg classes all return zero nodes on this OS (probes in
`supplement/audio-ioreg-summary.txt`); `IOAudio` occurs 33 times in
the full ioreg (family/kext nodes, not device nodes). No HAL plugin
directory exists at either standard root on 27.3 (both `ls` fail).
Audio stack by kext: `IOAudio2Family (1.0)`, `AppleAudioClockLibs
(600.6)`, `AppleEmbeddedAudioLibs (600.6)`,
`AudioDMAController-T600x (620.2)`. Devices remain (Phase 1):
`MacBook Pro Speakers` 2ch @48 kHz default output, microphone 1ch
@48 kHz default input. `coreaudiod` is the top assertion holder in
the 7-day pmset log (4437 lines, §2).

Wireless: BCM4387 combo (versions in §0). Wi-Fi channels: 2.4 GHz
1–11, 5 GHz 36/40/44/48/52/56/60/64/100–140/149–165 (full list in
Phase 1 SPAirPort capture); country code ES in both sysprofile and
associated network. Note both regulatory strings as found: NVRAM
`wlancprops` carries region `maldives` while the live country code
reads ES — recorded verbatim, relationship not asserted. Bluetooth
peripherals seen at capture (Phase 1 SPBluetooth): an Apple device
0x2014 fw 9B47 and a Sony device 0x054C:0x0DDC fw 1.3.1 (addresses
redacted in archive).

Camera: FaceTime HD Camera via `AppleH13CameraInterface (11.4.0)`;
Phase 1 `ioreg-camera.txt` (IOUVCFrame class) is sparse — ISP tuning
is not exposed as readable properties (Unique ID redacted).

Sensors beyond PMU (§2): SPU motion endpoint `devmotion6`
(`AppleSPUHIDDriver`, hidutil Phase 1), Touch ID shim `AppleMesaShim`,
ambient light ALSS (§1: 4 channels, 64 windows, CLCD support flag
No — sensor service separate, curve in §1). No lux-to-nits
conversion table was found in any readable dump.

## Appendix A. Round-3 commands (provenance)

Non-sudo decode passes over the Phase 1 archive (ICC tag parser,
timing-element regex decode, pmset-log statistics, BatteryData
field extraction, SMC/HID inventories — generator outputs are the
supplement files). Sudo batch (SIP disabled, secret-card password):
`csrutil status`, `spctl --status`, `sudo nvram -p` (Phase 1),
`sudo powermetrics -A -n 5 -i 1000 --show-pstates --show-plimits`,
`sudo pmset -g log`, `sudo system_profiler SPiBridgeDataType`,
`sudo ioreg -c AppleSMCKeysEndpoint` (Phase 1); then
`sudo defaults read com.apple.CoreBrightness`,
`sudo system_profiler SPNVMeDataType`, Overrides/Models listing,
full `sudo ioreg -lw0` + `sudo system_profiler` (diff-proven
redundant, not committed), class probes `AppleAudioDevice` /
`IOAudioEngine`, HAL directory checks, and the load probe
(6× python busy workers ≈14 s under
`sudo powermetrics -A -n 8 -i 1000 --show-pstates --show-plimits`).
Re-running the non-sudo capture: `./capture-phase1.sh` (see
`HIGHLIGHTS.md` provenance).

## Appendix B. Still open (evidence limits, stated plainly)

1. Fan RPM and per-sensor temperatures: readings are HID events;
   no tool on this host renders them in text (`powermetrics` has no
   `smc` sampler on 27.3; no istats/smctool installed). Inventory
   only (§2).
2. Sustained thermals beyond 14 s: load probe covers ~8 s of
   sampled all-core load (pressure stayed Nominal). A minutes-long
   soak + fan curve was not run.
3. Lid-close deep-sleep timing: 7-day log aggregates exist (§2:
   43 clamshell sleeps, median 572 s) but no timed lid-close →
   standby-duration measurement was performed this session.
4. VideoToolbox encode/decode capabilities: not enumerated (§4).
5. Units not asserted: auto-brightness curve backlight strings,
   `backlight-nits` raw, `BLNitsCap`, keyboard curve Y values,
   `ManufactureDate` raw, timing `ElementData` word layout,
   HID tangent-speed mm/s conversion. Values are quoted as stored.
6. Curve *GoodCurve* vs *Curve* selection logic (when each applies)
   is not documented in the dumps — both point sets are recorded.



