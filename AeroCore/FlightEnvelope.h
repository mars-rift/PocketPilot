#pragma once

#include "AtmosphereModel.h"
#include "CompressibilityModel.h"
#include <string>
#include <vector>

namespace AeroCore {

struct AircraftProfile {
    std::string name;
    std::string category;
    double vs0_kts;               // Stall speed landing config (CAS kts)
    double vs1_kts;               // Stall speed clean config (CAS kts)
    double vmo_kts;               // Max operating speed / VNE (CAS kts)
    double mmo;                   // Max operating Mach number
    double service_ceiling_ft;    // Certified service ceiling (ft)
    double typical_cruise_alt_ft; // Typical cruise altitude (ft)
    double typical_cruise_mach;   // Typical cruise Mach
    double fuel_flow_cruise;      // Fuel flow in GPH or PPH
    bool is_piston;               // True if naturally aspirated piston aircraft
    bool is_pph;                  // True if fuel flow is in PPH (lbs/hr), False if GPH
    double fuel_capacity;         // Total usable fuel (Gal or lbs)
    double climb_rate_fpm;        // Initial climb rate (FPM)
    double descent_rate_fpm;      // Typical descent rate (FPM)
};

struct EnvelopePoint {
    double altitude_ft;
    double stall_tas_kts;
    double vmo_tas_kts;
    double mmo_tas_kts;
    double speed_limit_tas_kts;
    double stall_mach;
    double speed_limit_mach;
    double buffet_margin_kts;
};

struct AircraftOperatingState {
    double current_alt_ft = 0.0;
    double current_cas_kts = 0.0;
    double current_mach = 0.0;
    double current_tas_kts = 0.0;
    double stall_tas_kts = 0.0;
    double limit_tas_kts = 0.0;
    double low_speed_margin_kts = 0.0;
    double high_speed_margin_kts = 0.0;
    double total_speed_window_kts = 0.0;
    double crossover_alt_ft = 0.0;
    double coffin_corner_alt_ft = 0.0;
    bool is_in_stall = false;
    bool is_overspeed = false;
    bool is_coffin_corner_warning = false; // Window <= 30 kts (including at/above coffin corner)
    bool is_above_coffin_corner = false;   // Window <= 0 kts (stall >= limit)
};

class FlightEnvelope {
public:
    // Get standard aircraft profile presets
    static std::vector<AircraftProfile> getPresets();

    // Calculate exact analytical crossover altitude (ft) where constant CAS matches MMO
    static double calculateCrossoverAltitude(double cas_kts, double mmo, double delta_isa_c = 0.0);

    // Calculate aerodynamic ceiling / Coffin Corner altitude (ft)
    static double calculateCoffinCornerAltitude(const AircraftProfile& profile, double delta_isa_c = 0.0);

    // Generate discrete points for 2D flight envelope chart
    static std::vector<EnvelopePoint> generateEnvelope(const AircraftProfile& profile, double max_alt_ft = 50000.0, double delta_isa_c = 0.0, int steps = 100);

    // Evaluate current operating state within envelope from CAS
    static AircraftOperatingState evaluateState(const AircraftProfile& profile, double altitude_ft, double cas_kts, double delta_isa_c = 0.0);

    // Evaluate current operating state within envelope from a pre-solved airspeed state
    static AircraftOperatingState evaluateState(const AircraftProfile& profile, double altitude_ft, const HighAltitudeAirspeedState& aero, double delta_isa_c = 0.0);
};

} // namespace AeroCore
