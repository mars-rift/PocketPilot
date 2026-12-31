# PocketPilot
[![Release Windows x64](https://github.com/mars-rift/PocketPilot/actions/workflows/release.yml/badge.svg)](https://github.com/mars-rift/PocketPilot/actions/workflows/release.yml) [![PocketPilot CI](https://github.com/mars-rift/PocketPilot/actions/workflows/ci.yml/badge.svg)](https://github.com/mars-rift/PocketPilot/actions/workflows/ci.yml)

**PocketPilot** (v2.7.0) is a C++17 / Qt 6 desktop flight computer and high-altitude aerodynamics workbench for Windows (x64). It decouples a standalone, UI-independent physics and navigation library (**AeroCore**) from modular Qt tab controllers (**Tabs**) and custom interactive avionics widgets (**Widgets**) to model ICAO standard and non-standard atmospheres, compressible transonic/supersonic airspeed relationships, realistic transonic buffet flight envelopes, wind triangles, holding pattern entries, and a circular E6-B slide rule.

> **Reference Notice:** PocketPilot is an engineering, training, and flight-planning workbench. It is **not certified** by the FAA, EASA, or any aviation authority for primary flight navigation. Aircraft profiles represent nominal mid-cruise weights; always verify operational limits and performance against approved AFM/POH/FCOM documentation.

---

## Key Features

### 1. High-Altitude & Aero
- **Multi-Layer Atmosphere Model (0 – 32 km / 104,987 ft)**: Troposphere ($0\text{–}11\text{ km}$), lower isothermal stratosphere ($11\text{–}20\text{ km}$), and mid-stratosphere ($20\text{–}32\text{ km}$) with configurable $\Delta\text{ISA}$ temperature deviation and geopotential-to-geometric altitude conversion.
- **Flexible Speed Input Modes**: Solve seamlessly from **CAS**, **Mach**, or **TAS**.
- **Compressible Flow Aerodynamics**: Computes CAS, EAS, TAS, incompressible TAS comparison, Mach number, dynamic pressure ($q$), impact pressure ($q_c$), speed of sound, compressibility factor ($f_c$), SAT, TAT, and ram temperature rise (with probe recovery synchronized with Airspeed Lab).
- **Realistic Transonic Flight Envelope & Coffin Corner**: Models transonic shock-induced $C_{L,\max}(M)$ buffet degradation with a selectable **Load Factor** (defaults to **1.3g** ICAO maneuver/buffet margin; selectable **1.0g**, **1.15g / 30° bank**, **1.41g / 45° bank**) plus an optional toggleable textbook 1.0g constant-$C_{L,\max}$ reference overlay (off by default). Non-Mach-limited piston profiles ($V_{NE}$-only) cleanly enforce $V_{NE}$ without synthetic Mach limits.
- **Interactive Charts**: Click or drag directly on the **Atmosphere Chart** and **Flight Envelope** ($V\text{-}h$) plots with latched drag bounds and cached envelope geometry.

### 2. Wind & Navigation
- **Forward Wind Triangle Solver**: Computes true heading, WCA, ground speed, crosswind, and headwind/tailwind with aviation `001°–360°` heading spinboxes and an interactive draggable vector diagram.
- **Full TVMDC Resolution**: Explicit `E`/`W` Magnetic Variation and Compass Deviation formatting (`CH = MH + Dev`, West `+` / East `-`) with an interactive **Deviation Card** dialog.
- **Inverse Wind Solver & 1-in-60 Rule**: Solves aloft wind from flight track/heading drift, and computes 1-in-60 off-course corrections with geometric feasibility guards, small-angle warnings, linear breakdown detection (`OUT OF RNG`), and exact trigonometric steer headings (`TRIG`).

### 3. Altimetry & DA
- Synchronized **inHg** (`25.00–32.00`) and **hPa (QNH)** (`846.60–1083.64`) altimeter settings with exact range parity.
- Dedicated **QNH Station / Field Elevation** input (with one-click **On Field** sync).
- **Authoritative ICAO Doc 8168 (PANS-OPS)** multi-layer hydrostatic True Altitude calculation alongside the **classic E6-B single-point ratio** secondary reference, Pressure Altitude, Density Altitude, density ratio ($\sigma$), and GNSS geometric altitude reference.

### 4. Airspeed Lab
- Dedicated CAS → EAS → TAS → Mach calculator showing compressibility correction ($\text{EAS} - \text{CAS}$), compressibility factor ($f_c$), dynamic pressure, ISA deviation, and TAT with synchronized probe recovery ($r$) and one-click High-Altitude state sync.

### 5. Flight & Fuel Plan
- Computes ETE, leg burn, preset or custom reserve minutes, total fuel required, remaining fuel, endurance, specific range, max range, and safe range, automatically updating units (**GPH/Gal** vs **PPH/lbs**) and nominal cruise ground speed on profile switch.

### 6. Climb & Descent
- Computes TOC/TOD time and ground distance from average ground speed, vertical gradient ($\text{ft/NM}$ and $\%$), signed flight path angle ($\gamma$), **3:1 descent rule-of-thumb**, and exact $3.0^\circ$ target vertical speed.

### 7. E6-B Wheel
- Interactive circular logarithmic **E6-B flight computer** with continuous multi-decade rate tracking across the `10/100` index and exact wrap-safe distance/fuel cursor readouts.

### 8. Runway & Hold
- **Runway Crosswind & Headwind Analyzer**: Supports runway designator (`01–36`) plus editable exact published magnetic heading ($\pm 5^\circ$), steady and peak-gust components, and interactive wind dragging.
- **Holding Pattern Entry Advisor**: Implements **FAA AIM 5-3-8 / ICAO Doc 8168** Direct, Teardrop, and Parallel sector logic for standard right-hand and non-standard left-hand holds with entry maneuver previews.

### 9. Converter & Log
- Bidirectional, range-harmonized unit converters for Speed, Distance, Pressure, Temperature, and Fuel.
- Live-synced **Flight Briefing & Log** (`HH:mm:ss UTC`) with standalone HTML/TXT export, one-click clipboard copy, and session state persistence (`QSettings`).

---

## Built-In Aircraft Profiles

| Aircraft | Category | $V_{S1}$ (kt) | $V_{MO}/V_{NE}$ (kt) | $M_{MO}$ | Ceiling (ft) | Fuel Units |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| Cessna 172S Skyhawk | General Aviation Single | 48 | 163 ($V_{NE}$) | — | 14,000 | GPH (Gal) |
| Beechcraft King Air 350 | Twin Turboprop | 86 | 259 | 0.580 | 35,000 | PPH (lbs) |
| Cessna Citation CJ4 (Gen2) | Light Business Jet | 102 | 305 | 0.770 | 45,000 | PPH (lbs) |
| Boeing 737-800 | Commercial Transport | 145 | 340 | 0.820 | 41,000 | PPH (lbs) |
| Gulfstream G650ER | Ultra Long-Range Jet | 122 | 340 | 0.925 | 51,000 | PPH (lbs) |
| Learjet 45 | Midsize Jet | 114 | 330 | 0.810 | 51,000 | PPH (lbs) |
| Airbus A350-1000 | Commercial Widebody Transport | 148 | 340 | 0.890 | 41,500 | PPH (lbs) |
| Boeing 777F | Widebody Cargo Freighter | 142 | 330 | 0.870 | 43,100 | PPH (lbs) |

---

## Architecture & Project Structure

```text
PocketPilot/
├── CMakeLists.txt                   # Portable CMake build: headless AeroCore + CTest + Qt 6 GUI
├── CMakePresets.json                # Standard headless & Qt 6 GUI configure/build/test presets
├── CHANGELOG.md                     # Versioned release history
├── LICENSE                          # GNU General Public License v3.0 (GPL-3.0)
├── main.cpp                         # QApplication entry point & metadata
├── PocketPilot.h / .cpp             # MainWindow shell, profile orchestration, QSettings & briefing
├── PocketPilot.qrc / .rc            # Embedded SVG resources, app icon & UTF-8 VS_VERSION_INFO
├── PocketPilot.slnx / .vcxproj*     # Visual Studio solution & Qt MSBuild project
├── AeroCore/                        # Pure C++17 static library target (zero Qt dependencies)
│   ├── AtmosphereModel.h / .cpp     # ICAO 1976 atmosphere, PA, DA, ICAO Doc 8168 & E6-B True Alt
│   ├── CompressibilityModel.h / .cpp# Isentropic & Rayleigh-shock CAS/EAS/TAS/Mach/TAT/thrust
│   ├── FlightEnvelope.h / .cpp      # Transonic C_L,max(M) buffet, load factor n, crossover & presets
│   ├── NavigationCore.h / .cpp      # Wind triangles, TVMDC, 1-in-60, fuel, climb/descent, holds
│   ├── UnitConverter.h              # Header-only aviation physical constants & conversions
│   └── Version.h                    # Single-source semantic version macros (C++, CMake, RC)
├── Tabs/                            # Modular per-tab Qt controllers & shared HeadingSpinBox/helpers
├── Widgets/                         # Custom QPainter avionics visualizations & SVG icon theming
├── resources/                       # App icons (.ico/.png) and vector tab/action SVGs
└── Tests/                           # Release-safe headless C++17 verification suites (CTest)
    ├── TestMacros.h                 # Non-strippable PP_VERIFY / PP_VERIFY_NEAR assertions
    ├── AerodynamicsVerification.cpp # Core physics, PANS-OPS, transonic buffet, hold & TVMDC tests
    └── E6BComprehensiveTests.cpp    # 12 end-to-end cockpit precision test vectors
```

---

## Building from Source

### Option A: CMake (Recommended — Portable across Qt 6.x Kits & Headless CI)

**Headless `AeroCore` Library + Unit Tests Only (No Qt Required):**
```powershell
cmake -S . -B build-headless -DPOCKETPILOT_BUILD_GUI=OFF -DPOCKETPILOT_BUILD_TESTS=ON
cmake --build build-headless --config Release
ctest --test-dir build-headless -C Release --output-on-failure
```

**Full Desktop Application + Headless Tests (with Qt 6):**
```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.11.1\msvc2022_64"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Option B: Visual Studio / MSBuild (Windows x64)
1. Open `PocketPilot.slnx` in Visual Studio 2022 (`v143` toolset, C++17) with Qt Visual Studio Tools installed.
2. Select **Debug | x64** or **Release | x64** and build (`Ctrl+Shift+B`), or run:
```bat
msbuild PocketPilot.slnx /p:Configuration=Release /p:Platform=x64
```

---

## License

PocketPilot is free software licensed under the **GNU General Public License v3.0 (GPL-3.0)**. See [LICENSE](LICENSE) for full terms.
