#pragma once

#include "UnitConverter.h"
#include <cmath>

namespace AeroCore {

struct AtmosphereState {
    double altitude_ft;          // Geopotential pressure altitude in feet
    double altitude_m;           // Geopotential pressure altitude in meters
    double isa_temp_c;           // Standard ISA temperature in °C
    double isa_temp_k;           // Standard ISA temperature in K
    double actual_temp_c;        // Actual temperature in °C (with delta ISA)
    double actual_temp_k;        // Actual temperature in K
    double delta_isa_c;          // Delta ISA in °C
    double pressure_pa;          // Ambient static pressure in Pa
    double pressure_hpa;         // Ambient static pressure in hPa / mb
    double pressure_inhg;        // Ambient static pressure in inHg
    double density_kgm3;         // Density in kg/m^3
    double density_slugft3;      // Density in slugs/ft^3
    double pressure_ratio_delta; // P / P0
    double temp_ratio_theta;     // T / T0
    double density_ratio_sigma;  // rho / rho0
    double speed_of_sound_ms;    // Speed of sound in m/s
    double speed_of_sound_kts;   // Speed of sound in knots
    double dynamic_viscosity;    // Dynamic viscosity mu (Pa*s)
};

class AtmosphereModel {
public:
    // Physical Constants (ICAO Doc 7488 / US Standard Atmosphere 1976, 0-32 km geopotential domain)
    static constexpr double G0 = 9.80665;                           // Standard gravity (m/s^2)
    static constexpr double R_AIR = 287.05287;                      // Specific gas constant for dry air (J/(kg*K))
    static constexpr double GAMMA = 1.4;                            // Ratio of specific heats
    static constexpr double EARTH_RADIUS_M = 6356766.0;             // Nominal Earth radius for geopotential altitude (m)
    static constexpr double T0_K = 288.15;                          // Sea level standard temp (K) = 15°C
    static constexpr double P0_PA = 101325.0;                       // Sea level standard pressure (Pa)
    static constexpr double P0_HPA = 1013.25;                       // Sea level standard pressure (hPa)
    static constexpr double P0_INHG = P0_PA / PA_PER_INHG;          // Sea level standard pressure (inHg)
    static constexpr double RHO0 = P0_PA / (R_AIR * T0_K);          // Sea level standard density (~1.225 kg/m^3)
    static constexpr double A0_MS = 340.293990543471;               // Sea level standard speed of sound (m/s)
    static constexpr double A0_KTS = A0_MS * MS_TO_KTS;             // Sea level standard speed of sound (~661.4786 kts)
    static constexpr double LAPSE_RATE_K_M = -0.0065;               // Troposphere lapse rate (K/m)
    static constexpr double LAPSE_RATE_K_FT = LAPSE_RATE_K_M * FT_TO_M; // Troposphere lapse rate (K/ft)
    static constexpr double T_TROPO_K = 216.65;                     // Tropopause temperature (K) = -56.5°C
    static constexpr double H_TROPO_M = 11000.0;                    // Tropopause base altitude (m)
    static constexpr double H_TROPO_FT = H_TROPO_M * M_TO_FT;       // Tropopause base altitude (ft)
    static constexpr double P_TROPO_PA = 22632.04009500781;         // Exact ICAO pressure at 11 km (Pa)
    static constexpr double H_STRATO2_M = 20000.0;                  // Mid-stratosphere base altitude (m)
    static constexpr double H_STRATO2_FT = H_STRATO2_M * M_TO_FT;   // Mid-stratosphere base altitude (ft)
    static constexpr double LAPSE_STRATO2_K_M = 0.001;              // Mid-stratosphere lapse rate (K/m, 20-32 km)
    static constexpr double P_STRATO2_PA = 5474.8774242810505;      // Exact ICAO pressure at 20 km (Pa)
    static constexpr double H_MIN_VALID_M = -5000.0;                // Lower validated geopotential altitude (-5 km)
    static constexpr double H_MIN_VALID_FT = H_MIN_VALID_M * M_TO_FT; // ~-16,404 ft
    static constexpr double H_MAX_VALID_M = 32000.0;                // Upper validated geopotential altitude (32 km)
    static constexpr double H_MAX_VALID_FT = H_MAX_VALID_M * M_TO_FT; // ~104,987 ft

    // Calculate complete atmospheric state given geopotential altitude in feet and delta ISA in °C
    static AtmosphereState calculate(double altitude_ft, double delta_isa_c = 0.0);

    // Calculate standard ISA temperature in °C at geopotential altitude in feet
    static double isaTemperatureC(double altitude_ft);

    // Calculate standard ambient pressure in Pa at geopotential altitude in feet
    static double standardPressurePa(double altitude_ft);

    // Exact inverse: calculate standard pressure altitude in feet from static pressure in Pa
    static double pressureAltitudeFromPa(double pressure_pa);

    // Geopotential <-> Geometric altitude conversion (ICAO Doc 7488 nominal sphere)
    static double geopotentialToGeometricFt(double geopotential_ft);
    static double geometricToGeopotentialFt(double geometric_ft);

    // Calculate speed of sound in knots from temperature in Kelvin
    static double speedOfSoundKts(double temp_k);

    // Calculate density altitude given pressure altitude in feet and actual OAT in °C (all ISA layers)
    static double calculateDensityAltitude(double pressure_alt_ft, double oat_c);

    // Calculate pressure altitude from indicated altitude and altimeter setting (inHg)
    static double calculatePressureAltitude(double indicated_alt_ft, double altimeter_inhg);

    // Calculate pressure altitude from indicated altitude and QNH (hPa)
    static double calculatePressureAltitudeQNH(double indicated_alt_ft, double qnh_hpa);

    // Authoritative ICAO Doc 8168 (PANS-OPS) multi-layer hydrostatic cold-weather True Altitude MSL.
    // Integrates dH_true = (1 + deltaISA / T_ISA(z)) dz from QNH station pressure altitude to aircraft PA.
    static double calculateTrueAltitude(double indicated_alt_ft, double pressure_alt_ft, double oat_c, double station_elev_ft = 0.0);

    // Classic mechanical E6-B single-point temperature ratio True Altitude approximation (secondary reference).
    static double calculateTrueAltitudeE6B(double indicated_alt_ft, double pressure_alt_ft, double oat_c, double station_elev_ft = 0.0);
};

} // namespace AeroCore
