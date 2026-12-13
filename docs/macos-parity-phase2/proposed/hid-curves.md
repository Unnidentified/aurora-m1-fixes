# HID acceleration curves extracted from macOS (Phase 1 archive)

Source: `03-input/ioreg-trackpad.txt` (`HIDAccelCurves`, `HIDScrollAccelCurves`).
All values below are raw 16.16 fixed-point divided by 65536, shown
alongside the raw integers. Units of the tangent speeds are HID
device-native velocity units (conversion to mm/s needs the device
speed calibration — fit comparatively, see EVALUATION.md §3).
Scroll resolution (X/Y/Z) = 26214400 raw = 400.0 fixed-point.

## Pointer (HIDTrackpadAcceleration) — 10 entries

| # | Index | GainLinear | TangentSpeedLinear | TangentSpeedParabolicRoot | GainParabolic | GainCubic |
|---|---|---|---|---|---|---|
| 0 | 0.00000 | 1.00000 | 7.39999 | 21.00000 | — | — |
| 1 | 0.12500 | 0.99001 | 7.30000 | 20.00000 | 0.50000 | 0.08000 |
| 2 | 0.50000 | 0.98000 | 7.20000 | 19.00000 | 0.66000 | 0.10001 |
| 3 | 0.68750 | 0.96001 | 7.10001 | 18.00000 | 0.83000 | 0.12000 |
| 4 | 0.87500 | 0.94000 | 7.00000 | 17.00000 | 1.00000 | 0.14999 |
| 5 | 1.00000 | 0.92000 | 7.00000 | 16.00000 | 1.14999 | 0.17999 |
| 6 | 1.50000 | 0.89000 | 7.00000 | 15.00000 | 1.30000 | 0.21001 |
| 7 | 2.00000 | 0.86000 | 7.00000 | 14.00000 | 1.45000 | 0.24001 |
| 8 | 2.50000 | 0.83000 | 7.00000 | 13.00000 | 1.66000 | 0.28000 |
| 9 | 3.00000 | 1.00000 | 7.00000 | 12.00000 | 1.88000 | 0.36000 |

## Scroll (HIDTrackpadScrollAcceleration) — 10 entries

| # | Index | GainLinear | TangentSpeedLinear | TangentSpeedParabolicRoot | GainParabolic | GainCubic |
|---|---|---|---|---|---|---|
| 0 | 0.00000 | 1.00000 | 6.00000 | 12.00000 | — | — |
| 1 | 0.12500 | 0.95000 | 6.20000 | 12.00000 | 0.60001 | — |
| 2 | 0.50000 | 0.89999 | 6.39999 | 12.00000 | 0.89999 | — |
| 3 | 0.68750 | 0.85001 | 6.60001 | 12.00000 | 1.20000 | — |
| 4 | 0.87500 | 0.80000 | 6.80000 | 12.00000 | 1.39999 | — |
| 5 | 1.00000 | 0.75000 | 7.00000 | 12.00000 | 1.60001 | — |
| 6 | 1.50000 | 0.70000 | 7.20000 | 12.00000 | 1.80000 | — |
| 7 | 2.00000 | 0.64999 | 7.39999 | 12.00000 | 2.00000 | — |
| 8 | 2.50000 | 0.60001 | 7.60001 | 12.00000 | 2.20000 | — |
| 9 | 3.00000 | 0.55000 | 7.80000 | 12.00000 | 2.39999 | — |

Raw integer tables (`HIDPointerAccelerationTable` 771 bytes,
`HIDScrollAccelerationTable` 980 bytes) are in the Phase 1 archive
`ioreg-trackpad.txt` if a bit-exact kernel is ever needed.
