#pragma once

#include "AtmosphereModel.h"
#include "CompressibilityModel.h"
#include <string>
#include <vector>

namespace AeroCore {

enum class PropulsionType {
    Piston = 0,
    Turboprop = 1,
    Turbofan = 2
};

struct AircraftProfile {
    std::string name;
    std::string category;
    double vs0_kts = 0.0;               // Stall speed landing config at sea level (CAS kts)
    double vs1_kts = 0.0;               // Stall speed clean config at sea level (CAS kts)
    double vmo_kts = 0.0;               // Max operating speed / VNE (CAS kts)
    double mmo = 0.0;                   // Max operating Mach number (0.0 if VNE-only / non-Mach-limited)
    double service_ceiling_ft = 0.0;    // Certified service ceiling (ft)
    double typical_cruise_alt_ft = 0.0; // Typical cruise altitude (ft)
    double typical_cruise_mach = 0.0;   // Typical cruise Mach
    double fuel_flow_cruise = 0.0;      // Fuel flow in GPH or PPH
    bool is_piston = false;             // True if naturally aspirated piston aircraft
    bool is_pph = false;                // True if fuel flow is in PPH (lbs/hr), False if GPH
    double fuel_capacity = 0.0;         // Total usable fuel (Gal or lbs)
    double climb_rate_fpm = 0.0;        // Initial climb rate (FPM)
    double descent_rate_fpm = 0.0;      // Typical descent rate (FPM)
    bool has_mach_limit = true;         // False for subsonic GA VNE-only aircraft without MMO
    PropulsionType propulsion = PropulsionType::Turbofan;
};

struct EnvelopePoint {
    double altitude_ft = 0.0;
    double stall_tas_kts = 0.0;          // Primary low-speed buffet/stall TAS (transonic C_L,max(M) + load factor n)
    double textbook_stall_tas_kts = 0.0; // Optional textbook 1.0g constant-C_L,max stall TAS reference
    double vmo_tas_kts = 0.0;
    double mmo_tas_kts = 0.0;
    double speed_limit_tas_kts = 0.0;
    double stall_mach = 0.0;
    double speed_limit_mach = 0.0;
    double buffet_margin_kts = 0.0;
    double cl_max_ratio = 1.0;           // C_L,max(M_stall) / C_L,max,0 transonic degradation factor
};

struct AircraftOperatingState {
    double current_alt_ft = 0.0;
    double current_cas_kts = 0.0;
    double current_mach = 0.0;
    double current_tas_kts = 0.0;
    double load_factor_g = 1.3;
    double cl_max_ratio = 1.0;           // C_L,max(M) / C_L,max,0 at low-speed buffet boundary
    double stall_tas_kts = 0.0;          // Primary low-speed buffet/stall TAS (at load_factor_g)
    double textbook_stall_tas_kts = 0.0; // Textbook 1.0g constant-C_L,max reference stall TAS
    double limit_tas_kts = 0.0;
    double low_speed_margin_kts = 0.0;
    double high_speed_margin_kts = 0.0;
    double total_speed_window_kts = 0.0;
    double crossover_alt_ft = 0.0;
    double coffin_corner_alt_ft = 0.0;
    double service_ceiling_ft = 0.0;
    bool has_crossover = true;
    bool has_coffin_corner = true;
    bool is_in_stall = false;
    bool is_overspeed = false;
    bool is_above_service_ceiling = false; // current_alt_ft > profile.service_ceiling_ft
    bool is_coffin_corner_warning = false; // Window <= 30 kts (including at/above coffin corner)
    bool is_above_coffin_corner = false;   // Window <= 0 kts (stall >= limit)
};

class FlightEnvelope {
public:
    static constexpr double DEFAULT_LOAD_FACTOR_G = 1.3; // Standard ICAO/FAA high-altitude maneuver buffet margin

    // Get standard aircraft profile presets (representative mid-cruise nominal weight)
    static std::vector<AircraftProfile> getPresets();

    // Sea-level clean stall Equivalent Airspeed corresponding to profile.vs1_kts CAS
    static double seaLevelStallEasKts(const AircraftProfile& profile);

    // Transonic compressibility C_L,max(M) / C_L,max,0 degradation factor (<= 1.0)
    static double transonicClMaxRatio(double mach, double mmo, bool has_mach_limit = true);

    // Solve primary low-speed stall/buffet Mach at altitude_ft for given load factor n
    static double calculateLowSpeedBuffetMach(const AircraftProfile& profile, double altitude_ft, double delta_isa_c = 0.0, double load_factor_g = DEFAULT_LOAD_FACTOR_G);

    // Calculate exact analytical crossover altitude (ft) where constant CAS matches MMO
    static double calculateCrossoverAltitude(double cas_kts, double mmo, double delta_isa_c = 0.0);

    // Calculate realistic aerodynamic Coffin Corner altitude (ft) where low-speed buffet meets VMO/MMO
    // Returns 0.0 for VNE-only aircraft without a Mach limit.
    static double calculateCoffinCornerAltitude(const AircraftProfile& profile, double delta_isa_c = 0.0, double load_factor_g = DEFAULT_LOAD_FACTOR_G);

    // Generate discrete points for 2D flight envelope chart
    static std::vector<EnvelopePoint> generateEnvelope(
        const AircraftProfile& profile,
        double max_alt_ft = 50000.0,
        double delta_isa_c = 0.0,
        int steps = 100,
        double load_factor_g = DEFAULT_LOAD_FACTOR_G);

    // Evaluate current operating state within envelope from CAS
    static AircraftOperatingState evaluateState(
        const AircraftProfile& profile,
        double altitude_ft,
        double cas_kts,
        double delta_isa_c = 0.0,
        double load_factor_g = DEFAULT_LOAD_FACTOR_G);

    // Evaluate current operating state within envelope from a pre-solved airspeed state
    static AircraftOperatingState evaluateState(
        const AircraftProfile& profile,
        double altitude_ft,
        const HighAltitudeAirspeedState& aero,
        double delta_isa_c = 0.0,
        double load_factor_g = DEFAULT_LOAD_FACTOR_G);
};

} // namespace AeroCore
