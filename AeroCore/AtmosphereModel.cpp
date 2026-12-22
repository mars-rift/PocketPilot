#include "AtmosphereModel.h"
#include <algorithm>

namespace AeroCore {

namespace {

double clampValidGeopotentialMeters(double alt_m)
{
    if (!std::isfinite(alt_m)) return 0.0;
    return std::clamp(alt_m, AtmosphereModel::H_MIN_VALID_M, AtmosphereModel::H_MAX_VALID_M);
}

double isaTemperatureKelvinFromMeters(double alt_m)
{
    alt_m = clampValidGeopotentialMeters(alt_m);
    if (alt_m <= AtmosphereModel::H_TROPO_M) {
        return std::max(1.0, AtmosphereModel::T0_K + AtmosphereModel::LAPSE_RATE_K_M * alt_m);
    }
    if (alt_m <= AtmosphereModel::H_STRATO2_M) {
        return AtmosphereModel::T_TROPO_K;
    }
    return std::max(1.0, AtmosphereModel::T_TROPO_K + AtmosphereModel::LAPSE_STRATO2_K_M * (alt_m - AtmosphereModel::H_STRATO2_M));
}

double standardPressurePaFromMeters(double alt_m)
{
    alt_m = clampValidGeopotentialMeters(alt_m);
    if (alt_m <= AtmosphereModel::H_TROPO_M) {
        const double t_k = isaTemperatureKelvinFromMeters(alt_m);
        const double exponent = -AtmosphereModel::G0 / (AtmosphereModel::LAPSE_RATE_K_M * AtmosphereModel::R_AIR);
        return AtmosphereModel::P0_PA * std::pow(t_k / AtmosphereModel::T0_K, exponent);
    }
    if (alt_m <= AtmosphereModel::H_STRATO2_M) {
        const double delta_h = alt_m - AtmosphereModel::H_TROPO_M;
        return AtmosphereModel::P_TROPO_PA * std::exp(-AtmosphereModel::G0 * delta_h / (AtmosphereModel::R_AIR * AtmosphereModel::T_TROPO_K));
    }
    const double t_k = isaTemperatureKelvinFromMeters(alt_m);
    const double exponent = -AtmosphereModel::G0 / (AtmosphereModel::LAPSE_STRATO2_K_M * AtmosphereModel::R_AIR);
    return AtmosphereModel::P_STRATO2_PA * std::pow(t_k / AtmosphereModel::T_TROPO_K, exponent);
}

// Integrates delta_isa / T_ISA(z) dz over a single ICAO layer [z0_m, z1_m] (meters, z0_m <= z1_m).
double integrateTemperatureErrorLayerM(double z0_m, double z1_m, double delta_isa_k)
{
    z0_m = clampValidGeopotentialMeters(z0_m);
    z1_m = clampValidGeopotentialMeters(z1_m);
    if (z1_m <= z0_m || std::abs(delta_isa_k) < 1e-12) {
        return 0.0;
    }

    double sum_m = 0.0;

    // Layer 1: Troposphere (z <= 11 km, lapse = -0.0065 K/m)
    if (z0_m < AtmosphereModel::H_TROPO_M) {
        const double a = z0_m;
        const double b = std::min(z1_m, AtmosphereModel::H_TROPO_M);
        const double t_a = isaTemperatureKelvinFromMeters(a);
        const double t_b = isaTemperatureKelvinFromMeters(b);
        sum_m += (delta_isa_k / AtmosphereModel::LAPSE_RATE_K_M) * std::log(t_b / t_a);
    }

    // Layer 2: Isothermal Lower Stratosphere (11 km .. 20 km, T = 216.65 K)
    if (z1_m > AtmosphereModel::H_TROPO_M && z0_m < AtmosphereModel::H_STRATO2_M) {
        const double a = std::max(z0_m, AtmosphereModel::H_TROPO_M);
        const double b = std::min(z1_m, AtmosphereModel::H_STRATO2_M);
        sum_m += (delta_isa_k / AtmosphereModel::T_TROPO_K) * (b - a);
    }

    // Layer 3: Mid-Stratosphere (z > 20 km, lapse = +0.001 K/m)
    if (z1_m > AtmosphereModel::H_STRATO2_M) {
        const double a = std::max(z0_m, AtmosphereModel::H_STRATO2_M);
        const double b = z1_m;
        const double t_a = isaTemperatureKelvinFromMeters(a);
        const double t_b = isaTemperatureKelvinFromMeters(b);
        sum_m += (delta_isa_k / AtmosphereModel::LAPSE_STRATO2_K_M) * std::log(t_b / t_a);
    }

    return sum_m;
}

} // namespace

AtmosphereState AtmosphereModel::calculate(double altitude_ft, double delta_isa_c)
{
    if (!std::isfinite(altitude_ft)) altitude_ft = 0.0;
    if (!std::isfinite(delta_isa_c)) delta_isa_c = 0.0;

    AtmosphereState state;
    state.altitude_m = clampValidGeopotentialMeters(altitude_ft * FT_TO_M);
    state.altitude_ft = state.altitude_m * M_TO_FT;
    state.delta_isa_c = delta_isa_c;

    state.isa_temp_k = isaTemperatureKelvinFromMeters(state.altitude_m);
    state.isa_temp_c = state.isa_temp_k - 273.15;

    // Actual temperature with delta ISA
    state.actual_temp_c = state.isa_temp_c + delta_isa_c;
    state.actual_temp_k = std::max(1.0, state.actual_temp_c + 273.15);

    // Ambient static pressure (3-layer ICAO / USSA-1976 barometric model)
    state.pressure_pa = standardPressurePaFromMeters(state.altitude_m);
    state.pressure_hpa = state.pressure_pa / 100.0;
    state.pressure_inhg = state.pressure_pa / PA_PER_INHG;

    // Actual air density (ideal gas law: P = rho * R * T)
    state.density_kgm3 = state.pressure_pa / (R_AIR * state.actual_temp_k);
    state.density_slugft3 = state.density_kgm3 * KGM3_TO_SLUGFT3;

    // Non-dimensional ratios
    state.pressure_ratio_delta = state.pressure_pa / P0_PA;
    state.temp_ratio_theta = state.actual_temp_k / T0_K;
    state.density_ratio_sigma = state.density_kgm3 / RHO0;

    // Speed of sound: a = sqrt(gamma * R * T)
    state.speed_of_sound_ms = std::sqrt(GAMMA * R_AIR * state.actual_temp_k);
    state.speed_of_sound_kts = state.speed_of_sound_ms * MS_TO_KTS;

    // Dynamic viscosity (Sutherland's Law)
    constexpr double S_MU = 110.4;
    constexpr double MU0 = 1.7894e-5;
    state.dynamic_viscosity = MU0 * std::pow(state.actual_temp_k / T0_K, 1.5) * ((T0_K + S_MU) / (state.actual_temp_k + S_MU));

    return state;
}

double AtmosphereModel::isaTemperatureC(double altitude_ft)
{
    if (!std::isfinite(altitude_ft)) altitude_ft = 0.0;
    return isaTemperatureKelvinFromMeters(altitude_ft * FT_TO_M) - 273.15;
}

double AtmosphereModel::standardPressurePa(double altitude_ft)
{
    if (!std::isfinite(altitude_ft)) altitude_ft = 0.0;
    return standardPressurePaFromMeters(altitude_ft * FT_TO_M);
}

double AtmosphereModel::pressureAltitudeFromPa(double pressure_pa)
{
    if (!std::isfinite(pressure_pa) || pressure_pa <= 0.0) return 0.0;

    const double p_min_valid = standardPressurePaFromMeters(H_MAX_VALID_M);
    const double p_max_valid = standardPressurePaFromMeters(H_MIN_VALID_M);
    if (pressure_pa <= p_min_valid) return H_MAX_VALID_FT;
    if (pressure_pa >= p_max_valid) return H_MIN_VALID_FT;

    double alt_m = 0.0;
    if (pressure_pa >= P_TROPO_PA) {
        const double inv_exp = -(LAPSE_RATE_K_M * R_AIR) / G0;
        alt_m = (T0_K / LAPSE_RATE_K_M) * (std::pow(pressure_pa / P0_PA, inv_exp) - 1.0);
    } else if (pressure_pa >= P_STRATO2_PA) {
        alt_m = H_TROPO_M - ((R_AIR * T_TROPO_K) / G0) * std::log(pressure_pa / P_TROPO_PA);
    } else {
        const double inv_exp = -(LAPSE_STRATO2_K_M * R_AIR) / G0;
        alt_m = H_STRATO2_M + (T_TROPO_K / LAPSE_STRATO2_K_M) * (std::pow(pressure_pa / P_STRATO2_PA, inv_exp) - 1.0);
    }
    return clampValidGeopotentialMeters(alt_m) * M_TO_FT;
}

double AtmosphereModel::geopotentialToGeometricFt(double geopotential_ft)
{
    if (!std::isfinite(geopotential_ft)) return 0.0;
    const double h_m = geopotential_ft * FT_TO_M;
    const double denom = EARTH_RADIUS_M - h_m;
    if (denom <= 1.0) return geopotential_ft;
    return ((EARTH_RADIUS_M * h_m) / denom) * M_TO_FT;
}

double AtmosphereModel::geometricToGeopotentialFt(double geometric_ft)
{
    if (!std::isfinite(geometric_ft)) return 0.0;
    const double z_m = geometric_ft * FT_TO_M;
    const double denom = EARTH_RADIUS_M + z_m;
    if (denom <= 1.0) return geometric_ft;
    return ((EARTH_RADIUS_M * z_m) / denom) * M_TO_FT;
}

double AtmosphereModel::speedOfSoundKts(double temp_k)
{
    if (!std::isfinite(temp_k) || temp_k < 1.0) temp_k = 1.0;
    return std::sqrt(GAMMA * R_AIR * temp_k) * MS_TO_KTS;
}

double AtmosphereModel::calculateDensityAltitude(double pressure_alt_ft, double oat_c)
{
    if (!std::isfinite(pressure_alt_ft)) pressure_alt_ft = 0.0;
    if (!std::isfinite(oat_c)) oat_c = isaTemperatureC(pressure_alt_ft);

    const double p_pa = standardPressurePa(pressure_alt_ft);
    const double t_act_k = std::max(1.0, oat_c + 273.15);
    const double rho_act = p_pa / (R_AIR * t_act_k);
    if (rho_act <= 0.0) return 0.0;

    const double rho_tropo = P_TROPO_PA / (R_AIR * T_TROPO_K);
    const double rho_strato2 = P_STRATO2_PA / (R_AIR * T_TROPO_K);
    const double rho_min_valid = standardPressurePaFromMeters(H_MAX_VALID_M) / (R_AIR * isaTemperatureKelvinFromMeters(H_MAX_VALID_M));
    const double rho_max_valid = standardPressurePaFromMeters(H_MIN_VALID_M) / (R_AIR * isaTemperatureKelvinFromMeters(H_MIN_VALID_M));
    if (rho_act <= rho_min_valid) return H_MAX_VALID_FT;
    if (rho_act >= rho_max_valid) return H_MIN_VALID_FT;

    double h_da_m = 0.0;
    if (rho_act >= rho_tropo) {
        // Troposphere: rho(h) = rho0 * (T(h)/T0)^((-G0/(L*R)) - 1)
        const double exp_rho = (-G0 / (LAPSE_RATE_K_M * R_AIR)) - 1.0;
        const double t_ratio = std::pow(rho_act / RHO0, 1.0 / exp_rho);
        h_da_m = (t_ratio * T0_K - T0_K) / LAPSE_RATE_K_M;
    } else if (rho_act >= rho_strato2) {
        // Lower Stratosphere (isothermal): rho(h) = rho_tropo * exp(-G0*(h - H_TROPO)/(R*T_TROPO))
        h_da_m = H_TROPO_M - ((R_AIR * T_TROPO_K) / G0) * std::log(rho_act / rho_tropo);
    } else {
        // Mid Stratosphere (20-32 km): rho(h) = rho_strato2 * (T(h)/T_TROPO)^((-G0/(L2*R)) - 1)
        const double exp_rho2 = (-G0 / (LAPSE_STRATO2_K_M * R_AIR)) - 1.0;
        const double t_ratio = std::pow(rho_act / rho_strato2, 1.0 / exp_rho2);
        h_da_m = H_STRATO2_M + (t_ratio * T_TROPO_K - T_TROPO_K) / LAPSE_STRATO2_K_M;
    }

    return clampValidGeopotentialMeters(h_da_m) * M_TO_FT;
}

double AtmosphereModel::calculatePressureAltitude(double indicated_alt_ft, double altimeter_inhg)
{
    if (!std::isfinite(indicated_alt_ft)) indicated_alt_ft = 0.0;
    if (!std::isfinite(altimeter_inhg) || altimeter_inhg <= 0.0) return indicated_alt_ft;
    return indicated_alt_ft + pressureAltitudeFromPa(altimeter_inhg * PA_PER_INHG);
}

double AtmosphereModel::calculatePressureAltitudeQNH(double indicated_alt_ft, double qnh_hpa)
{
    if (!std::isfinite(indicated_alt_ft)) indicated_alt_ft = 0.0;
    if (!std::isfinite(qnh_hpa) || qnh_hpa <= 0.0) return indicated_alt_ft;
    return indicated_alt_ft + pressureAltitudeFromPa(qnh_hpa * 100.0);
}

double AtmosphereModel::calculateTrueAltitude(double indicated_alt_ft, double pressure_alt_ft, double oat_c, double station_elev_ft)
{
    if (!std::isfinite(indicated_alt_ft)) indicated_alt_ft = 0.0;
    if (!std::isfinite(pressure_alt_ft)) pressure_alt_ft = indicated_alt_ft;
    if (!std::isfinite(oat_c)) oat_c = isaTemperatureC(pressure_alt_ft);
    if (!std::isfinite(station_elev_ft)) station_elev_ft = 0.0;

    // Exact ICAO Doc 8168 (PANS-OPS) multi-layer hydrostatic column integration:
    // dH_true = (T_actual(z) / T_ISA(z)) dz_p = (1 + deltaISA / T_ISA(z)) dz_p
    // Integrated from QNH station pressure altitude (z_st) to aircraft pressure altitude (z_ac).
    const double t_isa_ac_c = isaTemperatureC(pressure_alt_ft);
    const double delta_isa_k = std::max(1.0, oat_c + 273.15) - std::max(1.0, t_isa_ac_c + 273.15);

    const double pa_offset_ft = pressure_alt_ft - indicated_alt_ft;
    const double z_station_m = (station_elev_ft + pa_offset_ft) * FT_TO_M;
    const double z_aircraft_m = pressure_alt_ft * FT_TO_M;

    double delta_h_m = 0.0;
    if (z_aircraft_m >= z_station_m) {
        delta_h_m = integrateTemperatureErrorLayerM(z_station_m, z_aircraft_m, delta_isa_k);
    } else {
        delta_h_m = -integrateTemperatureErrorLayerM(z_aircraft_m, z_station_m, delta_isa_k);
    }

    return indicated_alt_ft + (delta_h_m * M_TO_FT);
}

double AtmosphereModel::calculateTrueAltitudeE6B(double indicated_alt_ft, double pressure_alt_ft, double oat_c, double station_elev_ft)
{
    if (!std::isfinite(indicated_alt_ft)) indicated_alt_ft = 0.0;
    if (!std::isfinite(pressure_alt_ft)) pressure_alt_ft = indicated_alt_ft;
    if (!std::isfinite(oat_c)) oat_c = isaTemperatureC(pressure_alt_ft);
    if (!std::isfinite(station_elev_ft)) station_elev_ft = 0.0;

    const double t_isa_k = std::max(1.0, isaTemperatureC(pressure_alt_ft) + 273.15);
    const double t_act_k = std::max(1.0, oat_c + 273.15);
    return station_elev_ft + (indicated_alt_ft - station_elev_ft) * (t_act_k / t_isa_k);
}

} // namespace AeroCore
