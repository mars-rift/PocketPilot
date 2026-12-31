#pragma once

#include "AtmosphereModel.h"

namespace AeroCore {

struct HighAltitudeAirspeedState {
    double cas_kts = 0.0;                 // Calibrated Airspeed (kts)
    double eas_kts = 0.0;                 // Equivalent Airspeed (kts)
    double tas_kts = 0.0;                 // True Airspeed (kts)
    double tas_incomp_kts = 0.0;          // Incompressible approximation (CAS / sqrt(sigma))
    double mach = 0.0;                    // Mach number (M)
    double dynamic_pressure_psf = 0.0;    // Dynamic pressure q (lbs/ft^2)
    double dynamic_pressure_pa = 0.0;     // Dynamic pressure q (Pa)
    double impact_pressure_inhg = 0.0;    // Impact pressure qc (inHg)
    double impact_pressure_pa = 0.0;      // Impact pressure qc (Pa)
    double sat_c = 0.0;                   // Static Air Temperature / OAT (°C)
    double tat_c = 0.0;                   // Total Air Temperature / Ram Temp (°C)
    double ram_rise_c = 0.0;              // Ram Temperature Rise (°C)
    double speed_of_sound_kts = 0.0;      // Speed of sound at flight level (kts)
    double compressibility_factor_fc = 1.0; // EAS / CAS compressibility factor (<= 1.0 subsonic)
    double eas_minus_cas_kts = 0.0;       // EAS - CAS compressibility correction (kts)
    double compressibility_error_kts = 0.0; // TAS - TAS_incompressible (kts)
    double thrust_ratio = 0.0;            // Estimated high-bypass turbofan thrust ratio (Thrust / Thrust_SL)
    double turboprop_power_ratio = 0.0;   // Estimated turboprop shaft power ratio (SHP / SHP_SL)
    double piston_power_ratio = 0.0;      // Estimated naturally aspirated piston power ratio (BHP / BHP_SL)
    bool icing_risk = false;              // Airframe icing band: SAT < 0°C, SAT >= -40°C, and TAT <= +2°C
    bool transonic = false;               // Transonic regime flag (0.75 <= M < 1.0)
    bool supersonic = false;              // Supersonic regime flag (M >= 1.0)
};

class CompressibilityModel {
public:
    // Compute airspeed and thermodynamic state from CAS, altitude (ft), and Delta ISA (°C)
    static HighAltitudeAirspeedState fromCAS(double cas_kts, double altitude_ft, double delta_isa_c = 0.0, double probe_recovery = 0.98);

    // Compute airspeed and thermodynamic state from Mach, altitude (ft), and Delta ISA (°C)
    static HighAltitudeAirspeedState fromMach(double mach, double altitude_ft, double delta_isa_c = 0.0, double probe_recovery = 0.98);

    // Compute airspeed and thermodynamic state from TAS, altitude (ft), and Delta ISA (°C)
    static HighAltitudeAirspeedState fromTAS(double tas_kts, double altitude_ft, double delta_isa_c = 0.0, double probe_recovery = 0.98);

    // Convert CAS (kts) and Pressure (Pa) to Mach number (subsonic isentropic + supersonic Rayleigh normal shock)
    static double casToMach(double cas_kts, double static_pressure_pa);

    // Convert Mach number and Pressure (Pa) to CAS (kts) (subsonic isentropic + supersonic Rayleigh normal shock)
    static double machToCAS(double mach, double static_pressure_pa);

    // Convert Mach to Impact Pressure qc (Pa) (subsonic isentropic + supersonic Rayleigh normal shock)
    static double machToImpactPressurePa(double mach, double static_pressure_pa);

    // Calculate Total Air Temperature (°C) given SAT (°C), Mach, and recovery factor
    static double calculateTAT(double sat_c, double mach, double probe_recovery = 0.98);

    // Calculate Ram Rise (°C)
    static double calculateRamRise(double sat_c, double mach, double probe_recovery = 0.98);

    // Estimate high-bypass turbofan relative thrust ratio at altitude and Mach
    static double estimateTurbineThrustRatio(double altitude_ft, double mach, double delta_isa_c = 0.0);

    // Estimate turboprop relative shaft power ratio at altitude and Mach
    static double estimateTurbopropPowerRatio(double altitude_ft, double mach, double delta_isa_c = 0.0);

    // Estimate naturally aspirated piston engine power ratio (Gagg-Farrar)
    static double estimatePistonPowerRatio(double altitude_ft, double delta_isa_c = 0.0);

private:
    static HighAltitudeAirspeedState buildState(const AtmosphereState& atmo, double cas_kts, double mach, double altitude_ft, double delta_isa_c, double probe_recovery);
};

} // namespace AeroCore
