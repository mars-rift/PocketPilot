#include "CompressibilityModel.h"
#include "UnitConverter.h"
#include <algorithm>
#include <cmath>

namespace AeroCore {

namespace {

constexpr double QC_OVER_P_SONIC = 0.8929291587378541; // (1.2)^3.5 - 1.0

double impactPressureRatioFromMach(double mach)
{
    if (!std::isfinite(mach) || mach <= 0.0) return 0.0;
    const double m2 = mach * mach;
    if (mach <= 1.0) {
        return std::pow(1.0 + 0.2 * m2, 3.5) - 1.0;
    }
    // Rayleigh Pitot normal-shock total pressure relation (gamma = 1.4)
    return std::pow(1.2 * m2, 3.5) * std::pow(2.4 / (2.8 * m2 - 0.4), 2.5) - 1.0;
}

double machFromImpactPressureRatio(double qc_over_p)
{
    if (!std::isfinite(qc_over_p) || qc_over_p <= 0.0) return 0.0;
    if (qc_over_p <= QC_OVER_P_SONIC) {
        const double pr = qc_over_p + 1.0;
        return std::sqrt(5.0 * (std::pow(pr, 2.0 / 7.0) - 1.0));
    }

    // Invert supersonic Rayleigh Pitot relation via Newton-Raphson
    const double target = std::log(1.0 + qc_over_p);
    const double log24 = std::log(2.4);
    double m = std::max(1.05, std::sqrt((1.0 + qc_over_p) / 1.2679));

    for (int iter = 0; iter < 30; ++iter) {
        const double m2 = m * m;
        const double denom = 2.8 * m2 - 0.4;
        const double f = 3.5 * std::log(1.2 * m2) + 2.5 * log24 - 2.5 * std::log(denom) - target;
        const double df = (2.8 * (2.0 * m2 - 1.0)) / (m * denom);
        const double step = f / df;
        m -= step;
        if (m < 1.0) m = 1.00001;
        if (std::abs(step) < 1e-12) break;
    }
    return m;
}

} // namespace

double CompressibilityModel::casToMach(double cas_kts, double static_pressure_pa)
{
    if (!std::isfinite(cas_kts) || !std::isfinite(static_pressure_pa) ||
        cas_kts <= 0.0 || static_pressure_pa <= 0.0) {
        return 0.0;
    }

    const double cas_mach_sl = cas_kts / AtmosphereModel::A0_KTS;
    const double qc = AtmosphereModel::P0_PA * impactPressureRatioFromMach(cas_mach_sl);
    return machFromImpactPressureRatio(qc / static_pressure_pa);
}

double CompressibilityModel::machToCAS(double mach, double static_pressure_pa)
{
    if (!std::isfinite(mach) || !std::isfinite(static_pressure_pa) ||
        mach <= 0.0 || static_pressure_pa <= 0.0) {
        return 0.0;
    }

    const double qc = machToImpactPressurePa(mach, static_pressure_pa);
    return AtmosphereModel::A0_KTS * machFromImpactPressureRatio(qc / AtmosphereModel::P0_PA);
}

double CompressibilityModel::machToImpactPressurePa(double mach, double static_pressure_pa)
{
    if (!std::isfinite(mach) || !std::isfinite(static_pressure_pa) ||
        mach <= 0.0 || static_pressure_pa <= 0.0) {
        return 0.0;
    }
    return static_pressure_pa * impactPressureRatioFromMach(mach);
}

double CompressibilityModel::calculateTAT(double sat_c, double mach, double probe_recovery)
{
    if (!std::isfinite(sat_c)) sat_c = 15.0;
    if (!std::isfinite(mach) || mach < 0.0) mach = 0.0;
    if (!std::isfinite(probe_recovery)) probe_recovery = 0.98;
    probe_recovery = std::clamp(probe_recovery, 0.0, 1.0);

    double sat_k = sat_c + 273.15;
    if (sat_k < 1.0) sat_k = 1.0;
    const double tat_k = sat_k * (1.0 + probe_recovery * 0.2 * mach * mach);
    return tat_k - 273.15;
}

double CompressibilityModel::calculateRamRise(double sat_c, double mach, double probe_recovery)
{
    return calculateTAT(sat_c, mach, probe_recovery) - sat_c;
}

HighAltitudeAirspeedState CompressibilityModel::buildState(
    const AtmosphereState& atmo,
    double cas_kts,
    double mach,
    double altitude_ft,
    double delta_isa_c,
    double probe_recovery)
{
    HighAltitudeAirspeedState state;
    state.cas_kts = std::max(0.0, cas_kts);
    state.mach = std::max(0.0, mach);
    state.sat_c = atmo.actual_temp_c;
    state.speed_of_sound_kts = atmo.speed_of_sound_kts;
    state.tas_kts = state.mach * atmo.speed_of_sound_kts;

    if (atmo.density_ratio_sigma > 0.0) {
        const double sqrt_sigma = std::sqrt(atmo.density_ratio_sigma);
        state.tas_incomp_kts = state.cas_kts / sqrt_sigma;
        state.eas_kts = state.tas_kts * sqrt_sigma;
    } else {
        state.tas_incomp_kts = state.cas_kts;
        state.eas_kts = state.cas_kts;
    }

    state.compressibility_factor_fc = (state.cas_kts > 1e-6) ? (state.eas_kts / state.cas_kts) : 1.0;
    state.eas_minus_cas_kts = state.eas_kts - state.cas_kts;
    state.compressibility_error_kts = state.tas_kts - state.tas_incomp_kts;

    // Dynamic Pressure q = 0.5 * rho * V^2 = 0.5 * gamma * P * M^2
    state.dynamic_pressure_pa = 0.5 * AtmosphereModel::GAMMA * atmo.pressure_pa * state.mach * state.mach;
    state.dynamic_pressure_psf = state.dynamic_pressure_pa * PA_TO_PSF;

    // Impact Pressure qc (subsonic isentropic or supersonic Rayleigh normal shock)
    state.impact_pressure_pa = machToImpactPressurePa(state.mach, atmo.pressure_pa);
    state.impact_pressure_inhg = state.impact_pressure_pa / PA_PER_INHG;

    // TAT & Ram Rise
    state.tat_c = calculateTAT(state.sat_c, state.mach, probe_recovery);
    state.ram_rise_c = state.tat_c - state.sat_c;

    // Propulsion Lapse Models
    state.thrust_ratio = estimateTurbineThrustRatio(altitude_ft, state.mach, delta_isa_c);
    state.turboprop_power_ratio = estimateTurbopropPowerRatio(altitude_ft, state.mach, delta_isa_c);
    state.piston_power_ratio = estimatePistonPowerRatio(altitude_ft, delta_isa_c);

    // Flags: active airframe icing requires supercooled liquid droplets (SAT in [-40°C, 0°C)) and TAT <= +2°C
    state.icing_risk = (state.sat_c < 0.0 && state.sat_c >= -40.0 && state.tat_c <= 2.0);
    state.transonic = (state.mach >= 0.75 && state.mach < 1.0);
    state.supersonic = (state.mach >= 1.0);

    return state;
}

HighAltitudeAirspeedState CompressibilityModel::fromCAS(double cas_kts, double altitude_ft, double delta_isa_c, double probe_recovery)
{
    if (!std::isfinite(cas_kts) || cas_kts < 0.0) cas_kts = 0.0;
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    const double mach = casToMach(cas_kts, atmo.pressure_pa);
    return buildState(atmo, cas_kts, mach, altitude_ft, delta_isa_c, probe_recovery);
}

HighAltitudeAirspeedState CompressibilityModel::fromMach(double mach, double altitude_ft, double delta_isa_c, double probe_recovery)
{
    if (!std::isfinite(mach) || mach < 0.0) mach = 0.0;
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    const double cas_kts = machToCAS(mach, atmo.pressure_pa);
    return buildState(atmo, cas_kts, mach, altitude_ft, delta_isa_c, probe_recovery);
}

HighAltitudeAirspeedState CompressibilityModel::fromTAS(double tas_kts, double altitude_ft, double delta_isa_c, double probe_recovery)
{
    if (!std::isfinite(tas_kts) || tas_kts < 0.0) tas_kts = 0.0;
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    const double mach = (atmo.speed_of_sound_kts > 0.0) ? (tas_kts / atmo.speed_of_sound_kts) : 0.0;
    const double cas_kts = machToCAS(mach, atmo.pressure_pa);
    return buildState(atmo, cas_kts, mach, altitude_ft, delta_isa_c, probe_recovery);
}

double CompressibilityModel::estimateTurbineThrustRatio(double altitude_ft, double mach, double delta_isa_c)
{
    if (!std::isfinite(mach) || mach < 0.0) mach = 0.0;
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    // Howe/Mattingly high-bypass turbofan thrust lapse model (normalized to 1.0 at SL static).
    // Troposphere scales with sigma^0.7; isothermal stratosphere transitions to direct sigma^1.0 scaling.
    double density_lapse = 0.0;
    const double sigma = std::max(atmo.density_ratio_sigma, 0.0);
    if (atmo.altitude_m <= AtmosphereModel::H_TROPO_M) {
        density_lapse = std::pow(sigma, 0.7);
    } else {
        const AtmosphereState tropo = AtmosphereModel::calculate(AtmosphereModel::H_TROPO_FT, delta_isa_c);
        const double sigma_tropo = std::max(tropo.density_ratio_sigma, 1e-6);
        density_lapse = std::pow(sigma_tropo, 0.7) * (sigma / sigma_tropo);
    }

    double mach_factor = 1.0;
    if (mach <= 1.0) {
        const double dm = 1.2 - mach;
        mach_factor = 0.568 + 0.25 * dm * dm * dm;
    } else {
        // High-bypass turbofan net thrust drops rapidly above M=1.0 due to fan ram drag
        mach_factor = std::max(0.05, 0.570 * std::exp(-1.5 * (mach - 1.0)));
    }
    const double ratio = density_lapse * mach_factor;
    return std::clamp(ratio, 0.01, 2.5);
}

double CompressibilityModel::estimateTurbopropPowerRatio(double altitude_ft, double mach, double delta_isa_c)
{
    if (!std::isfinite(mach) || mach < 0.0) mach = 0.0;
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);

    // Thermodynamic gas-generator density lapse (sigma^0.75 in troposphere, continuous sigma^1.0 in stratosphere)
    double density_lapse = 0.0;
    const double sigma = std::max(atmo.density_ratio_sigma, 0.0);
    if (atmo.altitude_m <= AtmosphereModel::H_TROPO_M) {
        density_lapse = std::pow(sigma, 0.75);
    } else {
        const AtmosphereState tropo = AtmosphereModel::calculate(AtmosphereModel::H_TROPO_FT, delta_isa_c);
        const double sigma_tropo = std::max(tropo.density_ratio_sigma, 1e-6);
        density_lapse = std::pow(sigma_tropo, 0.75) * (sigma / sigma_tropo);
    }

    // Inlet ram recovery boost balanced against propeller tip compressibility efficiency loss above M 0.55
    const double clamped_m = std::min(mach, 1.2);
    const double ram_factor = std::pow(1.0 + 0.2 * clamped_m * clamped_m, 0.8);
    const double prop_eff_drop = (mach <= 0.55)
        ? 1.0
        : (1.0 / (1.0 + 2.2 * (mach - 0.55) * (mach - 0.55)));

    return std::clamp(density_lapse * ram_factor * prop_eff_drop, 0.01, 2.5);
}

double CompressibilityModel::estimatePistonPowerRatio(double altitude_ft, double delta_isa_c)
{
    const AtmosphereState atmo = AtmosphereModel::calculate(altitude_ft, delta_isa_c);
    // Gagg-Farrar naturally aspirated piston power lapse model
    const double ratio = (atmo.density_ratio_sigma - 0.117) / (1.0 - 0.117);
    return std::clamp(ratio, 0.0, 1.5);
}

} // namespace AeroCore
