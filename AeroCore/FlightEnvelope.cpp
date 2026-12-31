#include "FlightEnvelope.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace AeroCore {

namespace {

// Smooth monotonic transonic C_L,max degradation parameters:
// Onset at mu = M / M_ref = 0.45 with physical minimum M_ref = max(MMO, 0.75) (onset >= M 0.3375);
// reaches ~0.581 of low-speed C_L,max at M = M_ref (c_b = 0.72), guaranteeing Phi(M) = M^2 * k_CL(M)
// is strictly increasing for unique buffet Mach inversion across both jets and turboprops.
constexpr double TRANSONIC_ONSET_RATIO = 0.45;
constexpr double TRANSONIC_BUFFET_COEFF = 0.72;
constexpr double MIN_TRANSONIC_REF_MACH = 0.75;

double sanitizeLoadFactor(double load_factor_g)
{
    if (!std::isfinite(load_factor_g)) return FlightEnvelope::DEFAULT_LOAD_FACTOR_G;
    return std::clamp(load_factor_g, 0.5, 4.0);
}

double computeHighSpeedLimitTasKts(const AircraftProfile& profile, const AtmosphereState& atmo, double altitude_ft, double delta_isa_c, double* out_vmo_tas = nullptr, double* out_mmo_tas = nullptr)
{
    const HighAltitudeAirspeedState vmo_state = CompressibilityModel::fromCAS(profile.vmo_kts, altitude_ft, delta_isa_c);
    const double vmo_tas = vmo_state.tas_kts;
    if (out_vmo_tas) *out_vmo_tas = vmo_tas;

    if (profile.has_mach_limit && profile.mmo > 0.0) {
        const double mmo_tas = profile.mmo * atmo.speed_of_sound_kts;
        if (out_mmo_tas) *out_mmo_tas = mmo_tas;
        return std::min(vmo_tas, mmo_tas);
    }

    if (out_mmo_tas) *out_mmo_tas = vmo_tas;
    return vmo_tas;
}

} // namespace

std::vector<AircraftProfile> FlightEnvelope::getPresets()
{
    return {
        {
            "Cessna 172S Skyhawk",
            "General Aviation Single",
            40.0,   // VS0
            48.0,   // VS1
            163.0,  // VNE (IAS/CAS limit only)
            0.0,    // Non-Mach-limited VNE aircraft
            14000.0,// Service Ceiling
            6000.0, // Cruise Alt
            0.18,   // Cruise Mach (~115 kts)
            8.5,    // GPH
            true,   // Piston
            false,  // GPH
            53.0,   // Gal
            730.0,  // Climb FPM
            500.0,  // Descent FPM
            false,  // has_mach_limit
            PropulsionType::Piston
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
            1200.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turboprop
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
            2000.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turbofan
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
            1800.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turbofan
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
            2500.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turbofan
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
            2000.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turbofan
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
            2000.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turbofan
        },
        {
            "Boeing 777F",
            "Widebody Cargo Freighter",
            115.0,  // VS0 (nominal mid-cruise weight)
            142.0,  // VS1 (nominal mid-cruise weight)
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
            1900.0, // Descent FPM
            true,   // has_mach_limit
            PropulsionType::Turbofan
        }
    };
}

double FlightEnvelope::seaLevelStallEasKts(const AircraftProfile& profile)
{
    if (!std::isfinite(profile.vs1_kts) || profile.vs1_kts <= 0.0) return 0.0;
    return CompressibilityModel::fromCAS(profile.vs1_kts, 0.0, 0.0).eas_kts;
}

double FlightEnvelope::transonicClMaxRatio(double mach, double mmo, bool has_mach_limit)
{
    if (!has_mach_limit || !std::isfinite(mach) || !std::isfinite(mmo) || mmo <= 0.0 || mach <= 0.0) {
        return 1.0;
    }

    const double m_ref = std::max(mmo, MIN_TRANSONIC_REF_MACH);
    const double mu = mach / m_ref;
    if (mu <= TRANSONIC_ONSET_RATIO) {
        return 1.0;
    }

    // Clamp shock-separation degradation at M = m_ref so Phi(M) remains strictly monotonic above Coffin Corner
    const double s = std::clamp((mu - TRANSONIC_ONSET_RATIO) / (1.0 - TRANSONIC_ONSET_RATIO), 0.0, 1.0);
    return 1.0 / (1.0 + TRANSONIC_BUFFET_COEFF * s * s);
}

double FlightEnvelope::calculateLowSpeedBuffetMach(
    const AircraftProfile& profile,
    double altitude_ft,
    double delta_isa_c,
    double load_factor_g)
{
    const double n = sanitizeLoadFactor(load_factor_g);
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    if (atmo.pressure_ratio_delta <= 0.0) return 0.0;

    const double vs1_eas = seaLevelStallEasKts(profile);
    if (vs1_eas <= 0.0) return 0.0;

    // Target Phi(M) = M^2 * k_CL(M) = (n / delta) * (V_S1_EAS / a0)^2
    const double base_ratio = vs1_eas / AtmosphereModel::A0_KTS;
    const double target_phi = (n / atmo.pressure_ratio_delta) * base_ratio * base_ratio;
    const double m_incomp = std::sqrt(target_phi);

    const double m_ref = std::max(profile.mmo, MIN_TRANSONIC_REF_MACH);
    if (!profile.has_mach_limit || profile.mmo <= 0.0 || m_incomp <= TRANSONIC_ONSET_RATIO * m_ref) {
        return m_incomp;
    }

    // Above m_ref, k_CL is floored at k_CL(m_ref) so closed-form applies directly
    const double k_floor = transonicClMaxRatio(m_ref, profile.mmo, true);
    const double phi_at_ref = m_ref * m_ref * k_floor;
    if (target_phi >= phi_at_ref) {
        return std::sqrt(target_phi / k_floor);
    }

    // Solve M^2 * transonicClMaxRatio(M, profile.mmo, true) == target_phi via bisection on [m_incomp, m_ref]
    double lo = m_incomp;
    double hi = m_ref;
    for (int iter = 0; iter < 48; ++iter) {
        const double mid = 0.5 * (lo + hi);
        const double phi = mid * mid * transonicClMaxRatio(mid, profile.mmo, true);
        if (phi < target_phi) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return 0.5 * (lo + hi);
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

double FlightEnvelope::calculateCoffinCornerAltitude(const AircraftProfile& profile, double delta_isa_c, double load_factor_g)
{
    if (!profile.has_mach_limit || !std::isfinite(profile.mmo) || profile.mmo <= 0.0) {
        return 0.0;
    }

    const double n = sanitizeLoadFactor(load_factor_g);
    double low = 0.0;
    double high = AtmosphereModel::H_MAX_VALID_FT;

    for (int iter = 0; iter < 60; ++iter) {
        const double mid = 0.5 * (low + high);
        const AtmosphereState atmo = AtmosphereModel::calculate(mid, delta_isa_c);
        const double stall_mach = calculateLowSpeedBuffetMach(profile, mid, delta_isa_c, n);
        const double stall_tas = stall_mach * atmo.speed_of_sound_kts;
        const double limit_tas = computeHighSpeedLimitTasKts(profile, atmo, mid, delta_isa_c);

        if (stall_tas < limit_tas) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return 0.5 * (low + high);
}

std::vector<EnvelopePoint> FlightEnvelope::generateEnvelope(
    const AircraftProfile& profile,
    double max_alt_ft,
    double delta_isa_c,
    int steps,
    double load_factor_g)
{
    std::vector<EnvelopePoint> points;
    if (steps <= 0) steps = 1;
    if (!std::isfinite(max_alt_ft) || max_alt_ft <= 0.0) max_alt_ft = 1000.0;
    const double n = sanitizeLoadFactor(load_factor_g);
    const double vs1_eas = seaLevelStallEasKts(profile);

    points.reserve(static_cast<size_t>(steps) + 1);
    const double step_size = max_alt_ft / static_cast<double>(steps);

    for (int i = 0; i <= steps; ++i) {
        const double alt = i * step_size;
        const AtmosphereState atmo = AtmosphereModel::calculate(alt, delta_isa_c);

        EnvelopePoint pt{};
        pt.altitude_ft = alt;

        pt.stall_mach = calculateLowSpeedBuffetMach(profile, alt, delta_isa_c, n);
        pt.stall_tas_kts = pt.stall_mach * atmo.speed_of_sound_kts;
        pt.cl_max_ratio = transonicClMaxRatio(pt.stall_mach, profile.mmo, profile.has_mach_limit);
        pt.textbook_stall_tas_kts = (atmo.density_ratio_sigma > 0.0) ? (vs1_eas / std::sqrt(atmo.density_ratio_sigma)) : 0.0;

        pt.speed_limit_tas_kts = computeHighSpeedLimitTasKts(profile, atmo, alt, delta_isa_c, &pt.vmo_tas_kts, &pt.mmo_tas_kts);
        pt.speed_limit_mach = (atmo.speed_of_sound_kts > 0.0) ? (pt.speed_limit_tas_kts / atmo.speed_of_sound_kts) : 0.0;
        pt.buffet_margin_kts = std::max(0.0, pt.speed_limit_tas_kts - pt.stall_tas_kts);

        points.push_back(pt);
    }

    return points;
}

AircraftOperatingState FlightEnvelope::evaluateState(
    const AircraftProfile& profile,
    double altitude_ft,
    const HighAltitudeAirspeedState& aero,
    double delta_isa_c,
    double load_factor_g)
{
    const double n = sanitizeLoadFactor(load_factor_g);
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    const double vs1_eas = seaLevelStallEasKts(profile);

    AircraftOperatingState state;
    state.current_alt_ft = altitude_ft;
    state.current_cas_kts = aero.cas_kts;
    state.current_mach = aero.mach;
    state.current_tas_kts = aero.tas_kts;
    state.load_factor_g = n;

    const double stall_mach = calculateLowSpeedBuffetMach(profile, altitude_ft, delta_isa_c, n);
    state.cl_max_ratio = transonicClMaxRatio(stall_mach, profile.mmo, profile.has_mach_limit);
    state.stall_tas_kts = stall_mach * atmo.speed_of_sound_kts;
    state.textbook_stall_tas_kts = (atmo.density_ratio_sigma > 0.0) ? (vs1_eas / std::sqrt(atmo.density_ratio_sigma)) : 0.0;

    state.limit_tas_kts = computeHighSpeedLimitTasKts(profile, atmo, altitude_ft, delta_isa_c);

    state.low_speed_margin_kts = state.current_tas_kts - state.stall_tas_kts;
    state.high_speed_margin_kts = state.limit_tas_kts - state.current_tas_kts;
    state.total_speed_window_kts = state.limit_tas_kts - state.stall_tas_kts;

    state.has_crossover = (profile.has_mach_limit && profile.mmo > 0.0);
    state.has_coffin_corner = (profile.has_mach_limit && profile.mmo > 0.0);
    state.crossover_alt_ft = state.has_crossover ? calculateCrossoverAltitude(profile.vmo_kts, profile.mmo, delta_isa_c) : 0.0;
    state.coffin_corner_alt_ft = state.has_coffin_corner ? calculateCoffinCornerAltitude(profile, delta_isa_c, n) : 0.0;
    state.service_ceiling_ft = profile.service_ceiling_ft;

    state.is_in_stall = (state.current_tas_kts <= state.stall_tas_kts);
    state.is_overspeed = (state.current_tas_kts >= state.limit_tas_kts);
    state.is_above_service_ceiling = (profile.service_ceiling_ft > 0.0 && altitude_ft > profile.service_ceiling_ft + 0.5);
    state.is_above_coffin_corner = (state.has_coffin_corner && state.total_speed_window_kts <= 0.0);
    state.is_coffin_corner_warning = (state.has_coffin_corner && state.total_speed_window_kts <= 30.0);

    return state;
}

AircraftOperatingState FlightEnvelope::evaluateState(
    const AircraftProfile& profile,
    double altitude_ft,
    double cas_kts,
    double delta_isa_c,
    double load_factor_g)
{
    const HighAltitudeAirspeedState aero = CompressibilityModel::fromCAS(cas_kts, altitude_ft, delta_isa_c);
    return evaluateState(profile, altitude_ft, aero, delta_isa_c, load_factor_g);
}

} // namespace AeroCore
