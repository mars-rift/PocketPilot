# Changelog

All notable changes to **PocketPilot** are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [2.7.1] - 2026-12-30

### Fixed
- **Spinbox Up-Arrow Hit-Test Bug on Windows 11**: Switched `ThemeManager::createApplicationStyle()` to wrap `Fusion` instead of the default `QWindows11Style` (which uses side-by-side spinbox buttons that allowed `QStyleSheetStyle`'s `QLineEdit` to overlap `SC_SpinBoxUp`), and added an explicit `AviationProxyStyle::subControlRect(CC_SpinBox, ...)` override providing clean, non-overlapping vertically stacked up/down buttons across all tabs.
- **E6-B Wheel Outer Ring & Hairline Cursor Theming**: Aligned `hairlineCursor` to `pal.primary` on **Dark Red Tech Neon** (`#FF1E42`) and **Blue Sky & Dusk** (`#56C8FF`), blended the outer stator disk gradient and minor ticks with `pal.primary`, stroked the outer bezel in `pal.primary`, and updated the outer unit index marks (`NAUT` / `STAT` / `KM`) and bottom readout bar so all five themes are cohesive.

## [2.7.0] - 2026-12-30

### Added
- **Five-Theme Avionics Chooser (`ThemeManager`)**: Live header theme switcher persisted via `QSettings` (`ui/theme`) supporting **Default (Avionics Dark)**, **Black & White** (high-contrast OLED dark monochrome), **Dark Red Tech Neon**, **Blue Sky & Dusk**, and **Gold & Black** across global QSS, semantic telemetry cards, HTML guides, live/exported Flight Briefings, SVG icons, and all six custom `QPainter` instruments.
- **Turboprop Propulsion Lapse Model**: Added `AeroCore::PropulsionType` (`Piston`, `Turboprop`, `Turbofan`) and `CompressibilityModel::estimateTurbopropPowerRatio()` so twin turboprops (Beechcraft King Air 350) compute thermodynamic shaft-power lapse instead of high-bypass turbofan thrust lapse.
- **Service Ceiling Exceedance Detection**: Added `service_ceiling_ft` and `is_above_service_ceiling` to `AircraftOperatingState`, surfacing `ABOVE CEILING` / `ABOVE SERVICE CEILING` cautions across `HighAltitudeTab`, `FlightEnvelopeWidget`, and the live Flight Briefing.
- **Climb/Descent TOC & TOD Presets**: Added `↗ Preset Climb (TOC)`, `↘ Preset Descent (TOD)`, and `⇅ Swap Altitudes` actions on `ClimbDescentTab` utilizing `AircraftProfile::climb_rate_fpm` and `descent_rate_fpm`.
- **Precision E6-B Digital Controls & Sync**: Added bidirectional `Rate [60]`, `Time (Minutes)`, and `Distance / Fuel Quantity` spinboxes with multi-decade continuous cursor tracking (`100,000` max rate for widebody fuel flows) and Flight Plan GS/Fuel Flow sync buttons on `E6BWheelTab`.
- **Interactive Holding Pattern Dragging & Fuel Mass (`kg`)**: Added pointer dragging for Aircraft Inbound Heading (`Shift` + drag for Holding Inbound Course) with refined parallel-entry preview geometry on `HoldingPatternWidget`, plus bidirectional `Avgas (kg)` and `Jet-A (kg)` fuel converters on `ConverterLogTab`.
- **Themed Vector Notice Icon**: Added `resources/icons/notice_info.svg` rendered at HiDPI resolution in the Operational Reference Notice dialog to match the active theme.

### Fixed
- **Unabridged Header Dropdowns**: Removed overly tight `255 px` combo caps, disabled popup middle-elision (`Qt::ElideNone`), sized popup views cleanly from font metrics, added crisp themed dropdown chevrons, and formatted aircraft labels with an em-dash separator (`Name — Category`).
- **Cross-Tab Aircraft Profile Cruise Sync**: Added `resetCruiseState` handling to `HighAltitudeTab::setAircraftProfile()` so interactive profile switches synchronize cruise altitude and speed across all tabs and the Flight Briefing.
- **FL650 & Cold Stratospheric OAT Parity**: Harmonized upper altitude limits to `65,000 ft` (`FL650`) across tabs and charts and expanded OAT inputs to `-95.0 °C` with a quick `Set ISA OAT` action on `AltimetryTab`.
- **Runway Gust Ergonomics**: Added `None (0 kt)` special-value text, a one-click `Clear` gust button, and inactive-gust tooltips on `RunwayHoldTab`.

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
