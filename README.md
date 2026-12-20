# PocketPilot

**PocketPilot** (v2.0.0) is a C++17 / Qt 6 desktop flight computer and high-altitude aerodynamics workbench for Windows (x64). It pairs a standalone physics and navigation library (**AeroCore**) with custom interactive avionics widgets (**Widgets**) to model ICAO standard and non-standard atmospheres, compressible transonic/supersonic airspeed relationships, aircraft flight envelopes, wind triangles, holding pattern entries, and a classic circular E6-B slide rule.

---

## Key Features

### 1. High-Altitude & Aero
- **Multi-Layer Atmosphere Model (0 – 75,000+ ft)**: Troposphere ($0\text{–}11\text{ km}$), lower isothermal stratosphere ($11\text{–}20\text{ km}$), and mid-stratosphere ($20\text{–}32\text{ km}$) with configurable $\Delta\text{ISA}$ temperature deviation.
- **Flexible Speed Input Modes**: Solve from **CAS**, **Mach**, or **TAS**.
- **Compressible Flow Aerodynamics**: Computes CAS, EAS, TAS, incompressible TAS comparison, Mach number, dynamic pressure ($q$), impact pressure ($q_c$), speed of sound, compressibility factor ($f_c$), SAT, TAT, and ram temperature rise (with configurable probe recovery factor).
- **Propulsion & Hazard Telemetry**: Estimates high-bypass turbofan thrust ratio, naturally aspirated piston power ratio (Gagg-Farrar), airframe icing risk band, buffet margin, and analytical crossover altitude.
- **Interactive Charts**: Click or drag directly on the **Atmosphere Chart** and **Flight Envelope** ($V\text{-}h$ / Coffin Corner) plots to explore operating points in real time.

### 2. Wind & Navigation
- **Forward Wind Triangle Solver**: Computes true heading, wind correction angle (WCA), ground speed, crosswind, and headwind/tailwind components with an interactive draggable vector diagram.
- **Full TVMDC Resolution**: Applies Magnetic Variation (East/West) and interpolates a Compass Deviation Card (with a built-in **View Deviation Card** dialog) to produce Magnetic and Compass headings.
- **Inverse Wind Solver**: Determines wind direction, wind speed, and wind components aloft from true course, true heading, TAS, and ground speed.
- **1-in-60 Rule Off-Course Correction**: Computes track error angle, closing angle, total heading correction, and corrected steer heading from distance flown, distance off course, and distance remaining.

### 3. Altimetry & DA
- Synchronized **inHg** and **hPa (QNH)** altimeter settings.
- Calculates **Pressure Altitude**, **Density Altitude** (across all ISA layers), **ICAO Cold-Weather True Altitude** correction, ISA deviation, standard temperature, and density ratio ($\sigma$).

### 4. Airspeed Lab
- Dedicated CAS / IAS → EAS → TAS → Mach calculator showing compressibility correction ($\text{EAS} - \text{CAS}$), compressibility factor ($f_c$), dynamic pressure, ISA deviation, and TAT.

### 5. Flight & Fuel Plan
- Calculates Estimated Time Enroute (ETE), leg fuel burn, configurable reserve fuel, total fuel required, remaining fuel, endurance, specific range, zero-reserve max range, and safe range.
- Automatically adapts units between **GPH / Gal (Avgas)** and **PPH / lbs (Jet-A)** based on the selected aircraft profile.

### 6. Climb & Descent
- Computes time and ground distance for climb or descent profiles (TOC / TOD), vertical gradient ($\text{ft/NM}$ and $\%$), flight path angle, **3:1 descent rule-of-thumb** distance, and target vertical speed for a standard $3.0^\circ$ glidepath.

### 7. E6-B Wheel
- Interactive circular logarithmic **E6-B flight computer** with a rotatable inner rotor, draggable hairline cursor, mouse-wheel fine adjustment, and live speed/rate and time/distance readouts.

### 8. Runway & Hold
- **Runway Crosswind & Headwind Analyzer**: Calculates steady and peak-gust crosswind and headwind/tailwind components for any runway number (01–36) against a configurable crosswind limit, with an interactive wind-direction graphic.
- **Holding Pattern Entry Calculator**: Implements **FAA AIM 5-3-8 / ICAO Doc 8168** sector logic (**Direct**, **Teardrop**, **Parallel**) for both standard right-hand and non-standard left-hand holds, complete with outbound/teardrop headings and a live pattern visualization.

### 9. Converter & Log
- Bidirectional, live-synchronized unit converters for:
  - **Speed**: `kts`, `mph`, `km/h`, `m/s`
  - **Distance**: `NM`, `SM`, `km`, `ft`
  - **Pressure**: `inHg`, `hPa`, `psi`
  - **Temperature**: `°C`, `°F`
  - **Fuel**: `Gal`, `Liters`, `Avgas lbs` ($6.0\text{ lb/gal}$), `Jet-A lbs` ($6.7\text{ lb/gal}$)
- **Flight Briefing Generator**: Compiles active aircraft, atmospheric, airspeed, wind/TVMDC, fuel, and climb/descent telemetry into a formatted briefing log with one-click clipboard copy.

---

## Built-In Aircraft Profiles

PocketPilot includes 8 selectable aircraft performance profiles in `AeroCore::FlightEnvelope`:

| Aircraft | Category | $V_{S1}$ (kt) | $V_{MO}/V_{NE}$ (kt) | $M_{MO}$ | Ceiling (ft) | Fuel Units |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| Cessna 172S Skyhawk | General Aviation Single | 48 | 163 | 0.350 | 14,000 | GPH (Gal) |
| Beechcraft King Air 350 | Twin Turboprop | 86 | 259 | 0.580 | 35,000 | PPH (lbs) |
| Cessna Citation CJ4 (Gen2) | Light Business Jet | 102 | 305 | 0.770 | 45,000 | PPH (lbs) |
| Boeing 737-800 | Commercial Transport | 145 | 340 | 0.820 | 41,000 | PPH (lbs) |
| Gulfstream G650ER | Ultra Long-Range Jet | 122 | 340 | 0.925 | 51,000 | PPH (lbs) |
| Learjet 45 | Midsize Jet | 114 | 330 | 0.810 | 51,000 | PPH (lbs) |
| Airbus A350-1000 | Commercial Widebody Transport | 148 | 340 | 0.890 | 41,500 | PPH (lbs) |
| Boeing 777F | Widebody Cargo Freighter | 158 | 330 | 0.870 | 43,100 | PPH (lbs) |

---

## Architecture & Project Structure

```text
PocketPilot/
├── main.cpp                         # QApplication entry point & metadata
├── PocketPilot.h / .cpp             # Main window, 9-tab UI, styling, and slot wiring
├── PocketPilot.qrc / .rc            # Embedded SVG icons, app icon, and Win32 resource
├── PocketPilot.slnx / .vcxproj*     # Visual Studio solution & Qt MSBuild project
├── AeroCore/                        # Pure C++17 aerodynamics & navigation engine (Qt-free)
│   ├── AtmosphereModel.h / .cpp     # ICAO 1976 multi-layer atmosphere, PA, DA, True Alt
│   ├── CompressibilityModel.h / .cpp# Isentropic & Rayleigh-shock CAS/EAS/TAS/Mach/TAT
│   ├── FlightEnvelope.h / .cpp      # Aircraft presets, crossover alt, coffin corner, V-h envelope
│   ├── NavigationCore.h / .cpp      # Wind triangles, TVMDC, 1-in-60, fuel, climb/descent, holds
│   └── UnitConverter.h              # Header-only aviation physical constants & conversions
├── Widgets/                         # Custom QPainter avionics visualizations
│   ├── AtmosphereChartWidget.h/.cpp # Interactive temperature/density/pressure altitude profile
│   ├── FlightEnvelopeWidget.h/.cpp  # Interactive V-h envelope & coffin-corner chart
│   ├── WindTriangleWidget.h/.cpp    # Interactive compass rose & wind vector plot
│   ├── E6BCircularWidget.h/.cpp     # Interactive logarithmic E6-B circular slide rule
│   ├── RunwayCrosswindWidget.h/.cpp # Runway heading & steady/gust wind vector display
│   ├── HoldingPatternWidget.h/.cpp  # Holding fix, inbound/outbound legs & sector diagram
│   └── AviationIcons.h/.cpp         # Dynamic SVG color-token theming for cockpit states
├── resources/                       # App icons (.ico/.png) and vector tab/action SVGs
└── Tests/                           # Standalone C++17 console verification suites
    ├── AerodynamicsVerification.cpp # Core physics, envelope, hold & TVMDC unit tests
    └── E6BComprehensiveTests.cpp    # 12 end-to-end cockpit precision test vectors
```

`AeroCore` has zero Qt dependencies, allowing the aerodynamic and navigation solvers to be compiled, tested, and reused independently of the GUI.

---

## Building from Source (Windows x64)

### Prerequisites
- **Windows 10 / 11 (x64)**
- **Visual Studio 2022** (or newer) with the **Desktop development with C++** workload (`v143` toolset, Windows 10 SDK, C++17)
- **Qt 6.11.1** (`msvc2022_64`) with modules: `Core`, `Gui`, `Widgets`, `Svg`
- **Qt Visual Studio Tools** extension (for `QtMsBuild` integration in `.vcxproj`)

### Build with Visual Studio
1. Open `PocketPilot.slnx` in Visual Studio.
2. Ensure your Qt installation matches `6.11.1_msvc2022_64` in Project Properties → **Qt Project Settings** (or update **Qt Installation** to your local Qt 6 MSVC x64 kit).
3. Select **Debug | x64** or **Release | x64** and build the solution (`Ctrl+Shift+B`).

### Build with MSBuild (Developer PowerShell / Command Prompt)
```bat
msbuild PocketPilot.slnx /p:Configuration=Release /p:Platform=x64
```

---

## Running Verification Tests

The `Tests/` directory contains two standalone C++17 verification programs that exercise `AeroCore` directly without needing Qt:

1. **`Tests/AerodynamicsVerification.cpp`** — validates ISA sea-level/tropopause/stratosphere layers, density/true altitude, compressible subsonic/supersonic airspeed conversions, wind triangles, fuel/climb/descent math, analytical crossover & flight envelopes, holding entries, and TVMDC heading resolution.
2. **`Tests/E6BComprehensiveTests.cpp`** — validates 12 cockpit-rounded E6-B reference vectors (Leadville hot-and-high DA, 45°/90° crosswind, headwind/tailwind, 1-in-60 off-course, FL370 TOD, FL380 transonic compressibility, runway gusts, inverse wind, and Jet-A PPH fuel planning).

To compile and run both suites from a **Visual Studio x64 Native Tools Command Prompt**:

```bat
cl /EHsc /std:c++17 /utf-8 Tests\AerodynamicsVerification.cpp AeroCore\AtmosphereModel.cpp AeroCore\CompressibilityModel.cpp AeroCore\NavigationCore.cpp AeroCore\FlightEnvelope.cpp /Fe:Tests\AerodynamicsVerification.exe
Tests\AerodynamicsVerification.exe

cl /EHsc /std:c++17 /utf-8 Tests\E6BComprehensiveTests.cpp AeroCore\AtmosphereModel.cpp AeroCore\CompressibilityModel.cpp AeroCore\NavigationCore.cpp AeroCore\FlightEnvelope.cpp /Fe:Tests\E6BComprehensiveTests.exe
Tests\E6BComprehensiveTests.exe
```
