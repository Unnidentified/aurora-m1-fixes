# Per-issue macOS supplements for open issues #2–#8

Captured 2026-12-13 on macOS 27.3 (`MacBookPro18,3`) before rebooting
to Linux, where these issues will be tackled. Each section gives only
macOS-side evidence (values, source files, commands) — Linux fixes
are decided on Linux. Raw captures: `supplement/issues/`.
Archive base: `HIGHLIGHTS.md` + `AUDIT.md` + tarball in this directory.

## #2 Remove CI checks (nightly placeholder)

No macOS evidence applies — this is a repo-workflow edit. For the
record, the workflows present in this repo are
`.github/workflows/ci.yml`, `nightly.yml`, and `release.yml` (plus
`.github/release.yml` config). The issue states no nightlies have
been released and the nightly checks are placeholders. Nothing in
the Phase 1 archive bears on it.

## #3 Slow scroll on some system apps

MacOS scroll chain evidence (exact values in AUDIT §3):

- Scroll acceleration: `HIDScrollAccelerationType =
  HIDTrackpadScrollAcceleration`, 10-entry coefficient table
  (linear gain 1.00→0.55, parabolic gain 0→2.40 across indices
  0–3.0) — full table in AUDIT §3.
- Effective scroll-acceleration preference (layer C):
  `HIDMouseScrollAcceleration=20480`, `HIDTrackpadScrollAcceleration=20480`
  raw (= 0.3125 in 16.16 fixed point).
  Raw file: `supplement/hid-defaults-template.txt`.
- Scroll kernel: `HIDScrollAccelerationTable` 980 bytes (245 u32
  words; header `00008000 5553422a 00070000 …`), word dump in
  `supplement/issues/issue3-7-hid-kernels.txt`.
- Resolution 26214400 raw (= 400.0 fixed) on X/Y/Z;
  `TrackpadMomentumScroll=1`, `TrackpadHorizScroll=1`,
  `TrackpadScroll=1` (user defaults); `AppleScrollerPagingBehavior=1`
  (NSGlobalDomain); mouse domain `ScrollS=4`, `ScrollSSize=30`,
  `ScrollV=1`, `ScrollH=1` (`03-input/defaults-pointer.txt`).
- Report path: `HIDPointerReportRate=120`, `ReportInterval=8000`.

## #4 Two-finger back/forward gesture latency (browsers)

Gesture configuration as captured (`supplement/issues/issue4-gestures.txt`,
four sources compared): three/four/five-finger swipe+pinch = 2 in
all layers; `TrackpadThreeFingerTapGesture` = 2 (user/effective) vs
0 (driver dict layer) — same layer split as AUDIT §3;
`TrackpadTwoFingerDoubleTapGesture=1`;
`TrackpadTwoFingerFromRightEdgeSwipeGesture=3`;
`TrackpadHorizScroll=1` (two-finger horizontal motion rides the
scroll channel, momentum on). `MTGestureConfiguration` Version=1
with override BehaviorID=5 (in `02-power/ioreg-smc-sudo.txt`);
`FlipLeftAndRightEdgeGestures=No`; `SupportsGestureScrolling=Yes`;
`parser-type=1000`. Device report rate 120 Hz (AUDIT §3). Browser
back/forward itself is an application-level interpretation of the
horizontal scroll/swipe stream — no browser-specific setting exists
in the OS captures.

## #5 Volume not working; volume keys unresponsive

Capture-time macOS state (user state, not defaults):
`osascript -e "get volume settings"` →
`output volume:0, input volume:75, alert volume:100, output muted:true`
(`supplement/issues/issue5-volume.txt`; preceded by an unrelated
OSAX incompatibility warning for `instantspaces.osax`).

Hardware path evidence:

- Devices: `MacBook Pro Speakers` 2ch @48 kHz (default output),
  `MacBook Pro Microphone` 1ch @48 kHz (default input) —
  `supplement/issues/issue5-audio-json.txt` and Phase 1 SPAudio.
- Keyboard is SPI device 05ac:0342 / ProductID 834, ReportInterval
  8000, keyboard service `AppleHIDKeyboardEventDriverV2`
  (usage page 1, usage 6). Its `SupportedKeyboardUsagePairs` list
  encodes usage page in the high dword: first values decode as
  page 7 (Consumer) usages 224, 4, 5, … — the standard HID consumer
  control set (volume/mute/play keys) is advertised by the keyboard
  itself. Excerpt: `supplement/issues/issue5-keyboard-hid.txt`.
- Template `HIDF12EjectDelay=250`, `HIDMouseKeysOn=0`
  (`supplement/hid-defaults-template.txt`).
- `com.apple.symbolichotkeys` captured (head):
  `supplement/issues/issue5-hotkeys.txt` — symbolic hotkeys only;
  media keys are HID consumer usages above, not symbolic hotkeys.
- Audio kext stack: `IOAudio2Family (1.0)`, `AudioDMAController-T600x
  (620.2)`, `AppleEmbeddedAudioLibs (600.6)` (AUDIT §5).
  No HAL plugin directory exists on this OS build.

## #6 Power-mode popup: misaligned filled circles (Budgie UI)

UI rendering bug is Budgie/Linux-side; no macOS UI evidence exists.
Power-mode semantics as captured (`supplement/issues/issue6-power-modes.txt`):
`lowpowermode=0` on both Battery and AC sources (Low Power Mode off);
`pmset -g cap` lists 12 battery capabilities (displaysleep, disksleep,
sleep, womp, lessbright, standby, powernap, ttyskeepawake,
hibernatemode, hibernatefile, tcpkeepalive, lowpowermode);
`pmset -g schd` is unsupported on this build (usage error recorded).
Frequency behaviour per mode is not toggled here (no settings were
changed); idle/load clock+power evidence is in AUDIT §2/§4
(powermetrics idle and load captures).

## #7 maccurves vs omarchy-trackpad-plus decision

Decision inputs already in AUDIT §3 (complete tables): pointer
`HIDAccelCurves` (10 entries; parabolic-root speed 21→12, cubic gain
0→0.36) and scroll `HIDScrollAccelCurves` (10 entries; root speed
constant 12.0), plus raw kernels (`supplement/issues/issue3-7-hid-kernels.txt`:
pointer kernel 771 bytes/192 words, scroll kernel 980 bytes/245
words, shared header `00008000 5553422a 00070000`). Effective
preference indices (layer C): pointer acceleration raw 45056
(= 0.6875, the table Index of entry 3); scroll acceleration raw
20480 (= 0.3125; table Index axis is a speed index — do not conflate
the two axes). User-layer gesture/scroll settings: AUDIT §3 layer
table. Nothing here presets the maccurves/omarchy choice — the
tables are the measurement target either implementation must hit.

## #8 Sleep / screen-off / lock on lid close (Budgie)

MacOS lid/sleep evidence (AUDIT §2 for log statistics):

- `IOPMrootDomain` at capture (`supplement/issues/issue8-iopmroot.txt`):
  `AppleClamshellState=No`, `AppleClamshellCausesSleep=No` (lid open
  at capture moment), `Hibernate Mode=0`, `Standby Enabled=Yes`,
  `IOPMSystemSleepType=7`, `System Capabilities=15`,
  `Last Sleep Reason="Maintenance Sleep"`, `SleepDisabled=No`,
  `DestroyFVKeyOnStandby=No`, `Wake Type="UserActivity Assertion"`,
  Supported Features keys: WakeByCalendarDate,
  MaintenanceWakeCalendarDate, SleepServiceWakeCalendarKey,
  PowerByCalendarDate, WakeOnMagicPacket, WakeRelativeToSleep,
  AdaptiveDimming, Hibernation.
- `AppleClamshell` class dump is empty on this OS; the two
  `Clamshell` strings in full ioreg are the IOPMrootDomain fields
  above (`supplement/issues/issue8-clamshell-search.txt`).
- Seven-day log: Clamshell Sleep 43 entries (lid close does enter
  sleep here), Maintenance Sleep 172, median duration 572 s
  (AUDIT §2 / `supplement/pmset-stats.txt`).
- Lock behaviour: `com.apple.screensaver` user domain contains only
  `tokenRemovalAction=0`; currentHost read appended in
  `supplement/issues/issue8-screensaver-lock.txt`. No
  ask-for-password/delay keys are set in visible domains — lock-on-
  wake follows system defaults on this install. Session-lock and
  screensaver inhibitors under Budgie remain Linux-side evidence
  to gather (active inhibitors, logind/sys-session behaviour).

## #10 macOS key mapping audit (Phase 1 of the issue)

Active layout (`supplement/issues/issue10-keyboard-prefs.txt`):
`com.apple.keylayout.British` (KeyboardLayout ID 2) plus
PressAndHold input method. No `com.apple.keyboard.fnState`, no
`com.apple.keyboard.modifiermapping` keys in NSGlobalDomain (both
absent — system defaults apply); `com.apple.keyboard` domain itself
absent (Phase 1). `hidutil property --get TargetPointerSpeed`
returns (null) for every service (all ~160 lines in the raw file).

Symbolic hotkeys: full dump in
`supplement/issues/issue10-symbolichotkeys.txt` (163 lines;
7 entries `enabled=1`, 19 `enabled=0`). Extract enabled IDs on
Linux side from that file directly.

Karabiner-Elements: installed (`~/.config/karabiner/karabiner.json`
410 bytes, `/Library/Application Support/org.pqrs/` present) but
stock: one selected "Default profile", 0 complex-modification
rules, only `virtual_hid_keyboard.keyboard_type_v2` present, and no
Karabiner process running at capture
(`supplement/issues/issue10-karabiner-summary.txt`). No custom
remapping is in effect.

Keyboard HID usages (`supplement/issues/issue10-14-usage-pairs.txt`,
decoded page<<32|usage): page 7 (Consumer) 236 usages incl.
brightness 111/112 and mute 226 (volume up/down 233/234 absent from
the advertised list), page 12 usage 184, page 255 usage 3. Repeat
timing (effective layer): initial 500 ms, repeat ~83.3 ms
(`supplement/hid-defaults-template.txt`). Trackpad/keyboard
preference layers: AUDIT §3. `apply-gsettings.sh` macOS-style
Super shortcuts on the Linux side are the comparison baseline —
full diffing is Phase 2 work on Linux.

## #13 Missing Displays panel in Budgie settings

MacOS reference for what a Displays pane controls here (values in
AUDIT §1): resolution/scaling (1512x982 @2x default; 7 scaled
framebuffers), refresh/ProMotion (120 Hz VRR preferred; 60/48/50 Hz
elements), auto-brightness (enabled, curve + 78.5 lux threshold),
Night Shift (schedule 22:00–07:00, CCT target 5028.764, off at
capture), True Tone (enabled), per-panel ICC profile. System
Settings pane enumeration via AppleScript returned no output on
this build (automation permission/OSAX warning —
`supplement/issues/issue13-settings-panes.txt`), so no pane
inventory is claimed from macOS. Why Budgie Control Center lacks
the panel is Linux-side evidence (packages/backend) — not
observable from macOS.

## #14 Brightness keys reaching 0 (backlight off)

Evidence available without mutating the live display session:

- Keyboard advertises HID Consumer brightness usages 111
  (brightness-down) and 112 (brightness-up) in
  `SupportedKeyboardUsagePairs`
  (`supplement/issues/issue10-14-usage-pairs.txt`).
- Display path exposes digital dimming state:
  `IOMFBDigitalDimmingLevel=65536` at capture (full) plus
  `Brightness_Scale=70313`, `BLNitsCap=29779522`
  (`supplement/issues/issue14-clcd-brightness.txt`, AUDIT §1).
- Current level `BrightnessLevelNits=356.4244`; auto-brightness
  curve minimum point is Backlight 74.87021 at Lux 0 (ALS curve,
  not the manual key floor) — AUDIT §1.
- Bezel prefs: `kDim=1`, `kDimTime=10`
  (`supplement/issues/issue14-bezel.txt`).
Not performed: repeatedly pressing brightness-down to observe the
0 floor live (would mutate the active session). The issue's
macOS-baseline claim (keys reach 0) is user-reported; the HID +
dimming evidence above is consistent with a 0-capable path, and
the enforcing floor on Linux must be isolated there.
