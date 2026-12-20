#include "FlightEnvelope.h"
#include <algorithm>
#include <cmath>

namespace AeroCore {

std::vector<AircraftProfile> FlightEnvelope::getPresets()
{
    return {
        {
            "Cessna 172S Skyhawk",
            "General Aviation Single",
            40.0,   // VS0
            48.0,   // VS1
            163.0,  // VNE
            0.35,   // Aerodynamic MMO guard
            14000.0,// Service Ceiling
            6000.0, // Cruise Alt
            0.18,   // Cruise Mach (~115 kts)
            8.5,    // GPH
            true,   // Piston
            false,  // GPH
            53.0,   // Gal
            730.0,  // Climb FPM
            500.0   // Descent FPM
        },
        {
            "Beechcraft King Air 350",
            "Twin Turboprop",
            75.0,   // VS0
            86.0,   // VS1
            259.0,  // VMO
            0.58,   // MMO
            35000.0,// Service Ceiling
            28000.0,// Cruise Alt
            0.48,   // Cruise Mach (~300 kts TAS)
            600.0,  // PPH
            false,  // Turbine
            true,   // PPH
            3611.0, // lbs
            1500.0, // Climb FPM
            1200.0  // Descent FPM
        },
        {
            "Cessna Citation CJ4 (Gen2)",
            "Light Business Jet",
            89.0,   // VS0
            102.0,  // VS1
            305.0,  // VMO
            0.77,   // MMO
            45000.0,// Service Ceiling
            41000.0,// Cruise Alt
            0.72,   // Cruise Mach
            1100.0, // PPH
            false,  // Turbine
            true,   // PPH
            5828.0, // lbs
            3800.0, // Climb FPM
            2000.0  // Descent FPM
        },
        {
            "Boeing 737-800",
            "Commercial Transport",
            125.0,  // VS0
            145.0,  // VS1
            340.0,  // VMO
            0.82,   // MMO
            41000.0,// Service Ceiling
            37000.0,// Cruise Alt
            0.78,   // Cruise Mach
            5200.0, // PPH
            false,  // Turbine
            true,   // PPH
            46063.0,// lbs
            2500.0, // Climb FPM
            1800.0  // Descent FPM
        },
        {
            "Gulfstream G650ER",
            "Ultra Long-Range Jet",
            108.0,  // VS0
            122.0,  // VS1
            340.0,  // VMO
            0.925,  // MMO
            51000.0,// Service Ceiling
            47000.0,// Cruise Alt
            0.85,   // Cruise Mach
            3600.0, // PPH
            false,  // Turbine
            true,   // PPH
            48200.0,// lbs
            4000.0, // Climb FPM
            2500.0  // Descent FPM
        },
        {
            "Learjet 45",
            "Midsize Jet",
            98.0,   // VS0
            114.0,  // VS1
            330.0,  // VMO
            0.81,   // MMO
            51000.0,// Service Ceiling
            43000.0,// Cruise Alt
            0.77,   // Cruise Mach
            1400.0, // PPH
            false,  // Turbine
            true,   // PPH
            6062.0, // lbs
            3200.0, // Climb FPM
            2000.0  // Descent FPM
        },
        {
            "Airbus A350-1000",
            "Commercial Widebody Transport",
            118.0,  // VS0
            148.0,  // VS1
            340.0,  // VMO
            0.89,   // MMO
            41500.0,// Service Ceiling (FL415)
            39000.0,// Cruise Alt (FL390)
            0.85,   // Cruise Mach
            13500.0,// PPH
            false,  // Turbine
            true,   // PPH
            278000.0,// lbs
            2800.0, // Climb FPM
            2000.0  // Descent FPM
        },
        {
            "Boeing 777F",
            "Widebody Cargo Freighter",
            128.0,  // VS0
            158.0,  // VS1
            330.0,  // VMO
            0.87,   // MMO
            43100.0,// Service Ceiling (FL431)
            37000.0,// Cruise Alt (FL370)
            0.84,   // Cruise Mach
            15800.0,// PPH
            false,  // Turbine
            true,   // PPH
            320800.0,// lbs
            2600.0, // Climb FPM
            1900.0  // Descent FPM
        }
    };
}

double FlightEnvelope::calculateCrossoverAltitude(double cas_kts, double mmo, double /*delta_isa_c*/)
{
    if (!std::isfinite(cas_kts) || !std::isfinite(mmo) || cas_kts <= 0.0 || mmo <= 0.0) {
        return 0.0;
    }

    // Exact analytical pressure inversion: qc(CAS) == P(h) * (qc/P)(MMO)
    const double cas_mach_sl = cas_kts / AtmosphereModel::A0_KTS;
    const double qc_cas = CompressibilityModel::machToImpactPressurePa(cas_mach_sl, AtmosphereModel::P0_PA);
    const double qc_over_p_mmo = CompressibilityModel::machToImpactPressurePa(mmo, 1.0);
    if (qc_over_p_mmo <= 0.0) return 0.0;

    const double target_p_pa = qc_cas / qc_over_p_mmo;
    return std::max(0.0, AtmosphereModel::pressureAltitudeFromPa(target_p_pa));
}

double FlightEnvelope::calculateCoffinCornerAltitude(const AircraftProfile& profile, double delta_isa_c)
{
    // Coffin corner is where aerodynamic stall speed (VS1 TAS) meets high-speed limit (MMO TAS)
    double low = 0.0;
    double high = 100000.0;

    for (int iter = 0; iter < 60; ++iter) {
        const double mid = (low + high) * 0.5;
        const AtmosphereState atmo = AtmosphereModel::calculate(mid, delta_isa_c);
        const double stall_tas = (atmo.density_ratio_sigma > 0.0) ? (profile.vs1_kts / std::sqrt(atmo.density_ratio_sigma)) : 100000.0;
        const double mmo_tas = profile.mmo * atmo.speed_of_sound_kts;

        if (stall_tas < mmo_tas) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return (low + high) * 0.5;
}

std::vector<EnvelopePoint> FlightEnvelope::generateEnvelope(const AircraftProfile& profile, double max_alt_ft, double delta_isa_c, int steps)
{
    std::vector<EnvelopePoint> points;
    if (steps <= 0) steps = 1;
    if (max_alt_ft <= 0.0) max_alt_ft = 1000.0;
    points.reserve(static_cast<size_t>(steps) + 1);

    const double step_size = max_alt_ft / static_cast<double>(steps);

    for (int i = 0; i <= steps; ++i) {
        const double alt = i * step_size;
        const AtmosphereState atmo = AtmosphereModel::calculate(alt, delta_isa_c);

        EnvelopePoint pt{};
        pt.altitude_ft = alt;

        if (atmo.density_ratio_sigma > 0.0) {
            pt.stall_tas_kts = profile.vs1_kts / std::sqrt(atmo.density_ratio_sigma);
        }
        pt.stall_mach = (atmo.speed_of_sound_kts > 0.0) ? (pt.stall_tas_kts / atmo.speed_of_sound_kts) : 0.0;

        const HighAltitudeAirspeedState vmo_state = CompressibilityModel::fromCAS(profile.vmo_kts, alt, delta_isa_c);
        pt.vmo_tas_kts = vmo_state.tas_kts;
        pt.mmo_tas_kts = profile.mmo * atmo.speed_of_sound_kts;

        pt.speed_limit_tas_kts = std::min(pt.vmo_tas_kts, pt.mmo_tas_kts);
        pt.speed_limit_mach = (atmo.speed_of_sound_kts > 0.0) ? (pt.speed_limit_tas_kts / atmo.speed_of_sound_kts) : 0.0;
        pt.buffet_margin_kts = std::max(0.0, pt.speed_limit_tas_kts - pt.stall_tas_kts);

        points.push_back(pt);
    }

    return points;
}

AircraftOperatingState FlightEnvelope::evaluateState(const AircraftProfile& profile, double altitude_ft, const HighAltitudeAirspeedState& aero, double delta_isa_c)
{
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);

    AircraftOperatingState state;
    state.current_alt_ft = altitude_ft;
    state.current_cas_kts = aero.cas_kts;
    state.current_mach = aero.mach;
    state.current_tas_kts = aero.tas_kts;

    state.stall_tas_kts = (atmo.density_ratio_sigma > 0.0) ? (profile.vs1_kts / std::sqrt(atmo.density_ratio_sigma)) : 0.0;

    const HighAltitudeAirspeedState vmo_state = CompressibilityModel::fromCAS(profile.vmo_kts, altitude_ft, delta_isa_c);
    const double mmo_tas = profile.mmo * atmo.speed_of_sound_kts;
    state.limit_tas_kts = std::min(vmo_state.tas_kts, mmo_tas);

    state.low_speed_margin_kts = state.current_tas_kts - state.stall_tas_kts;
    state.high_speed_margin_kts = state.limit_tas_kts - state.current_tas_kts;
    state.total_speed_window_kts = state.limit_tas_kts - state.stall_tas_kts;
    state.crossover_alt_ft = calculateCrossoverAltitude(profile.vmo_kts, profile.mmo, delta_isa_c);
    state.coffin_corner_alt_ft = calculateCoffinCornerAltitude(profile, delta_isa_c);

    state.is_in_stall = (state.current_tas_kts <= state.stall_tas_kts);
    state.is_overspeed = (state.current_tas_kts >= state.limit_tas_kts);
    state.is_above_coffin_corner = (state.total_speed_window_kts <= 0.0);
    state.is_coffin_corner_warning = (state.total_speed_window_kts <= 30.0);

    return state;
}

AircraftOperatingState FlightEnvelope::evaluateState(const AircraftProfile& profile, double altitude_ft, double cas_kts, double delta_isa_c)
{
    const HighAltitudeAirspeedState aero = CompressibilityModel::fromCAS(cas_kts, altitude_ft, delta_isa_c);
    return evaluateState(profile, altitude_ft, aero, delta_isa_c);
}

} // namespace AeroCore
