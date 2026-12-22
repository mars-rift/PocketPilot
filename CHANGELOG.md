# Changelog

All notable changes to **PocketPilot** are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.6.0] - 2026-12-22

### Added
- **Live Flight Briefing & Standalone Export**: Automatic live-synced Flight Briefing (`HH:mm:ss UTC`) across all tabs, header status button (`View Briefing` / `Briefing Active`), print-friendly standalone `.html` and `.txt` export via `QSaveFile`, inline status feedback, and `action_export.svg` icon.
- **Exact Trigonometric 1-in-60 Breakdown Support**: Added `exact_corrected_heading_deg` and `rule_1in60_valid` to `AeroCore::OffCourseCorrectionResult`, with a 3-state UI in `WindNavTab` (`Normal/Caution`, `N/A` / `OUT OF RNG` + `HHH° (TRIG)` on small-angle breakdown, and `ERR` / `INVALID` on impossible geometry).
- **Complete Session Persistence**: Extended `QSettings` save/restore to cover `ClimbDescentTab`, `RunwayHoldTab`, `AirspeedLabTab`, `E6BWheelTab`, secondary `WindNavTab` solvers, and main window geometry (`saveGeometry` / `restoreGeometry`).
- **Airspeed Lab Sync**: Added one-click `⇄ Sync High-Alt State` button on `AirspeedLabTab` to pull `CAS`, `Altitude`, and `OAT` from `HighAltitudeTab`.
- **Single-Source Versioning & Build Presets**: Added `AeroCore/Version.h` shared across C++, `CMakeLists.txt`, and `PocketPilot.rc`, `POCKETPILOT_WARNINGS_AS_ERRORS` option, `CMakePresets.json`, and `.gitattributes`.
- **Expanded CI Matrix**: Upgraded `.github/workflows/ci.yml` with concurrency cancellation, `/WX` / `-Werror`, a Linux GCC headless `AeroCore` job, and a full Windows Qt 6.8.3 GUI build + offscreen launch smoke test.
- **Licensing**: Added the GNU General Public License v3.0 (`LICENSE`), wired into the Inno Setup installer, portable release bundle, and Reference Notice dialog.

### Fixed
- **Boeing 777F Preset Calibration**: Calibrated B777F stall speeds to nominal mid-cruise weight (`VS1 = 142 kt`, `VS0 = 115 kt`) so its 1.3g Coffin Corner (`FL464`) sits cleanly above its certified `FL431` service ceiling.
- **Turboprop Transonic Buffet Floor**: Floored the transonic reference Mach scale at `M_ref = max(MMO, 0.75)` (`onset >= M 0.3375`) so straight-wing turboprops (e.g., King Air 350, `MMO = 0.58`) do not suffer premature shock-induced $C_{L,\max}$ degradation at incompressible Mach numbers.
- **1-in-60 Compass Wrap-Around**: Prevented linear 1-in-60 corrections from wrapping past 180° into wrong-way headings at large `off-course / remaining` ratios.
- **Atmosphere Domain Guards**: Clamped internal geopotential calculations and pressure/density inversions to the validated ICAO `[-5 km, 32 km]` domain so out-of-range headless calls remain finite and monotonic.
- **Profile-Switch Speed Clamping**: Unified `HighAltitudeTab` profile-switch clamping across `CAS`, `Mach`, and `TAS` modes using the active flight envelope (`[stall_tas, limit_tas]`) so switching profiles below crossover altitude never triggers $V_{MO}$ overspeed.
- **Windows Resource Metadata Encoding**: Added `#pragma code_page(65001)` to `PocketPilot.rc` so UTF-8 typography in `FileDescription` renders cleanly in Windows Explorer and Task Manager.
- **Widget Polish & Asset Hygiene**: Routed `RunwayCrosswindWidget` drag updates through `onRunwayWindInputsChanged()`, preserved the `WindTriangleWidget` bottom interaction legend during invalid-wind states, and removed the unused `action_refresh.svg` asset.

## [2.5.0] - 2026-12-22

### Added
- Standalone headless `AeroCore` C++17 CMake library and release-safe `CTest` verification suites (`AerodynamicsVerification` and `E6BComprehensiveTests`).
- Automated Windows x64 portable ZIP and Inno Setup installer release pipeline (`.github/workflows/release.yml`).
- Transonic $C_{L,\max}(M)$ buffet degradation with selectable load factor (`1.0g`–`1.41g`), optional textbook constant-$C_{L,\max}$ overlay, and non-Mach-limited $V_{NE}$ profile support.
- Authoritative ICAO Doc 8168 (PANS-OPS) multi-layer hydrostatic cold-weather True Altitude calculation alongside classic E6-B reference.
- Modular refactoring of `PocketPilot` into dedicated `Tabs/` controllers and custom themed SVG icons (`Widgets/AviationIcons`).

## [2.0.0] - 2026-12-21

### Added
- Initial Qt 6 E6-B flight computer and `AeroCore` aerodynamics workbench across nine interactive aviation tabs and custom `QPainter` instruments.
