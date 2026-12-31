#include <iostream>
#include <cmath>
#include <iomanip>
#include <limits>

#include "TestMacros.h"
#include "../AeroCore/AtmosphereModel.h"
#include "../AeroCore/CompressibilityModel.h"
#include "../AeroCore/NavigationCore.h"
#include "../AeroCore/FlightEnvelope.h"
#include "../AeroCore/UnitConverter.h"
#include "../AeroCore/Version.h"

using namespace AeroCore;

void testAtmosphereModel()
{
    std::cout << "Running AtmosphereModel tests..." << std::endl;

    // Test 1: Sea Level ISA Standard
    auto sl = AtmosphereModel::calculate(0.0, 0.0);
    std::cout << "  SL Temp: " << sl.isa_temp_c << " C, Pres: " << sl.pressure_hpa
              << " hPa, Density: " << sl.density_kgm3 << " kg/m3, Sound: " << sl.speed_of_sound_kts << " kts" << std::endl;
    PP_VERIFY_NEAR(sl.isa_temp_c, 15.0, 0.01);
    PP_VERIFY_NEAR(sl.pressure_hpa, 1013.25, 0.01);
    PP_VERIFY_NEAR(sl.pressure_inhg, 29.92126, 0.001);
    PP_VERIFY_NEAR(sl.density_kgm3, 1.225, 0.001);
    PP_VERIFY_NEAR(sl.speed_of_sound_kts, 661.48, 0.1);

    // Test 2: Tropopause (36,089.24 ft)
    auto tropo = AtmosphereModel::calculate(AtmosphereModel::H_TROPO_FT, 0.0);
    PP_VERIFY_NEAR(tropo.isa_temp_c, -56.5, 0.01);
    PP_VERIFY_NEAR(tropo.pressure_hpa, 226.32, 0.05);
    PP_VERIFY_NEAR(tropo.speed_of_sound_kts, 573.57, 0.1);

    // Test 3: Stratosphere Layers (FL450 isothermal + FL750 upper lapse +0.001 K/m)
    auto fl450 = AtmosphereModel::calculate(45000.0, 0.0);
    PP_VERIFY_NEAR(fl450.isa_temp_c, -56.5, 0.01);
    PP_VERIFY(fl450.pressure_hpa < tropo.pressure_hpa);

    auto fl750 = AtmosphereModel::calculate(75000.0, 0.0);
    PP_VERIFY(fl750.isa_temp_c > -56.5);
    PP_VERIFY_NEAR(AtmosphereModel::pressureAltitudeFromPa(fl750.pressure_pa), 75000.0, 0.1);

    // Geopotential <-> Geometric conversion (FL600 differs by ~+173 ft)
    const double geomFl600 = AtmosphereModel::geopotentialToGeometricFt(60000.0);
    PP_VERIFY(geomFl600 > 60150.0 && geomFl600 < 60200.0);
    PP_VERIFY_NEAR(AtmosphereModel::geometricToGeopotentialFt(geomFl600), 60000.0, 0.01);

    // Test 4: Density Altitude (Troposphere + Lower Stratosphere + Mid Stratosphere)
    double da_tropos = AtmosphereModel::calculateDensityAltitude(5000.0, 25.0);
    PP_VERIFY(da_tropos > 7000.0 && da_tropos < 7800.0);

    // Standard ISA at ANY altitude must satisfy Density Altitude == Pressure Altitude
    for (double pa : {0.0, 18000.0, 36089.24, 45000.0, 60000.0, 75000.0}) {
        double isa_oat = AtmosphereModel::isaTemperatureC(pa);
        double da_isa = AtmosphereModel::calculateDensityAltitude(pa, isa_oat);
        PP_VERIFY_NEAR(da_isa, pa, 0.5);
    }

    // Hot stratospheric day at FL450 (+10°C above -56.5°C -> -46.5°C) must yield DA > 45,000 ft
    double da_fl450_hot = AtmosphereModel::calculateDensityAltitude(45000.0, -46.5);
    PP_VERIFY(da_fl450_hot > 45800.0 && da_fl450_hot < 46200.0);

    // Test 5: Authoritative ICAO Doc 8168 (PANS-OPS) Cold-Weather True Altitude & Classic E6-B Ref
    double true_cold_icao = AtmosphereModel::calculateTrueAltitude(10000.0, 10000.0, -30.0, 0.0);
    double true_cold_e6b = AtmosphereModel::calculateTrueAltitudeE6B(10000.0, 10000.0, -30.0, 0.0);
    PP_VERIFY(true_cold_icao < 9200.0 && true_cold_icao > 9000.0);
    PP_VERIFY(true_cold_e6b < true_cold_icao); // Single-point E6-B overestimates cold loss vs column integral

    // At QNH Station Elevation (parked on runway at Leadville 9,934 ft), temperature error MUST be zero!
    double klxv_pa = AtmosphereModel::calculatePressureAltitude(9934.0, 30.12);
    double klxv_true = AtmosphereModel::calculateTrueAltitude(9934.0, klxv_pa, -20.0, 9934.0);
    PP_VERIFY_NEAR(klxv_true, 9934.0, 0.01);

    // FAA AIM Table 7-2-3 cross-check: SL airport at -20°C (deltaISA = -35°C); flying 5,710 ft ind yields ~5,000 ft true
    const double oat_at_5710 = AtmosphereModel::isaTemperatureC(5710.0) - 35.0;
    const double true_aim = AtmosphereModel::calculateTrueAltitude(5710.0, 5710.0, oat_at_5710, 0.0);
    PP_VERIFY_NEAR(true_aim, 5000.0, 5.0);

    // Standard ISA temperature must yield zero temperature error across all layers
    double true_std = AtmosphereModel::calculateTrueAltitude(45000.0, 45000.0, AtmosphereModel::isaTemperatureC(45000.0), 0.0);
    PP_VERIFY_NEAR(true_std, 45000.0, 0.01);

    // Validated domain clamping guards ([-5 km, 32 km] geopotential domain)
    auto belowMin = AtmosphereModel::calculate(-25000.0, 0.0);
    PP_VERIFY_NEAR(belowMin.altitude_ft, AtmosphereModel::H_MIN_VALID_FT, 0.1);
    PP_VERIFY(std::isfinite(belowMin.pressure_pa) && belowMin.pressure_pa > AtmosphereModel::P0_PA);

    auto aboveMax = AtmosphereModel::calculate(150000.0, 0.0);
    PP_VERIFY_NEAR(aboveMax.altitude_ft, AtmosphereModel::H_MAX_VALID_FT, 0.1);
    PP_VERIFY(std::isfinite(aboveMax.pressure_pa) && aboveMax.pressure_pa > 0.0);

    PP_VERIFY_NEAR(AtmosphereModel::pressureAltitudeFromPa(0.001), AtmosphereModel::H_MAX_VALID_FT, 0.1);
    PP_VERIFY_NEAR(AtmosphereModel::pressureAltitudeFromPa(1e9), AtmosphereModel::H_MIN_VALID_FT, 0.1);
    const double da_extreme = AtmosphereModel::calculateDensityAltitude(AtmosphereModel::H_MAX_VALID_FT, 50.0);
    PP_VERIFY(std::isfinite(da_extreme) && da_extreme <= AtmosphereModel::H_MAX_VALID_FT + 0.1);

    std::cout << " -> AtmosphereModel tests complete.\n" << std::endl;
}

void testCompressibilityModel()
{
    std::cout << "Running CompressibilityModel tests..." << std::endl;

    // Test 1: Sea Level low speed (M = 0.2)
    auto sl_state = CompressibilityModel::fromCAS(132.0, 0.0, 0.0);
    PP_VERIFY_NEAR(sl_state.mach, 0.19955, 0.001);
    PP_VERIFY_NEAR(sl_state.tas_kts, 132.0, 0.5);
    PP_VERIFY_NEAR(sl_state.compressibility_factor_fc, 1.0, 0.001);

    // Test 2: High Altitude Transonic Cruise (CAS 280 kt at FL350)
    auto fl350_state = CompressibilityModel::fromCAS(280.0, 35000.0, 0.0);
    PP_VERIFY(fl350_state.mach > 0.80 && fl350_state.mach < 0.84);
    PP_VERIFY(fl350_state.tas_kts > 465.0 && fl350_state.tas_kts < 480.0);
    PP_VERIFY(fl350_state.compressibility_factor_fc > 0.85 && fl350_state.compressibility_factor_fc < 1.0);
    PP_VERIFY(fl350_state.eas_minus_cas_kts < 0.0);

    // Test 3: Total Air Temperature & Ram Rise
    double tat = CompressibilityModel::calculateTAT(-54.0, 0.80, 0.98);
    double ramRise = CompressibilityModel::calculateRamRise(-54.0, 0.80, 0.98);
    PP_VERIFY_NEAR(ramRise, 27.49, 0.2);
    PP_VERIFY_NEAR(tat, -26.51, 0.2);

    // Test 4: Subsonic & Supersonic Rayleigh Pitot Round-Trip Consistency
    for (double m : {0.20, 0.78, 1.00, 1.45, 2.20}) {
        auto stM = CompressibilityModel::fromMach(m, 40000.0, 0.0);
        auto stCAS = CompressibilityModel::fromCAS(stM.cas_kts, 40000.0, 0.0);
        auto stTAS = CompressibilityModel::fromTAS(stM.tas_kts, 40000.0, 0.0);

        PP_VERIFY_NEAR(stCAS.mach, m, 1e-4);
        PP_VERIFY_NEAR(stCAS.tas_kts, stM.tas_kts, 0.05);
        PP_VERIFY_NEAR(stTAS.cas_kts, stM.cas_kts, 0.05);
        PP_VERIFY(stM.impact_pressure_pa > stM.dynamic_pressure_pa);
        PP_VERIFY(stM.supersonic == (m >= 1.0));
    }

    // Test 5: Propulsion Lapse (Troposphere, Stratosphere continuity, Supersonic ram drag) & Icing Band
    PP_VERIFY_NEAR(CompressibilityModel::estimateTurbineThrustRatio(0.0, 0.0, 0.0), 1.0, 0.001);
    double cruise_thrust = CompressibilityModel::estimateTurbineThrustRatio(35000.0, 0.78, 0.0);
    PP_VERIFY(cruise_thrust > 0.20 && cruise_thrust < 0.30);

    // Continuous across tropopause (36,089 ft) and decaying above M=1.0 for high-bypass turbofan
    double t_below_tropo = CompressibilityModel::estimateTurbineThrustRatio(AtmosphereModel::H_TROPO_FT - 10.0, 0.80, 0.0);
    double t_above_tropo = CompressibilityModel::estimateTurbineThrustRatio(AtmosphereModel::H_TROPO_FT + 10.0, 0.80, 0.0);
    PP_VERIFY_NEAR(t_below_tropo, t_above_tropo, 0.002);
    double t_m10 = CompressibilityModel::estimateTurbineThrustRatio(35000.0, 1.0, 0.0);
    double t_m15 = CompressibilityModel::estimateTurbineThrustRatio(35000.0, 1.5, 0.0);
    PP_VERIFY(t_m15 < t_m10);

    PP_VERIFY_NEAR(CompressibilityModel::estimatePistonPowerRatio(0.0, 0.0), 1.0, 0.001);
    PP_VERIFY(CompressibilityModel::estimatePistonPowerRatio(10000.0, 0.0) < 0.75);

    // Turboprop shaft-power lapse (sea-level normalization, FL280 cruise, tropopause continuity & prop Mach drop)
    PP_VERIFY_NEAR(CompressibilityModel::estimateTurbopropPowerRatio(0.0, 0.0, 0.0), 1.0, 0.001);
    double tp_cruise = CompressibilityModel::estimateTurbopropPowerRatio(28000.0, 0.48, 0.0);
    PP_VERIFY(tp_cruise > 0.45 && tp_cruise < 0.60);
    double tp_below_tropo = CompressibilityModel::estimateTurbopropPowerRatio(AtmosphereModel::H_TROPO_FT - 10.0, 0.48, 0.0);
    double tp_above_tropo = CompressibilityModel::estimateTurbopropPowerRatio(AtmosphereModel::H_TROPO_FT + 10.0, 0.48, 0.0);
    PP_VERIFY_NEAR(tp_below_tropo, tp_above_tropo, 0.002);
    double tp_m055 = CompressibilityModel::estimateTurbopropPowerRatio(25000.0, 0.55, 0.0);
    double tp_m085 = CompressibilityModel::estimateTurbopropPowerRatio(25000.0, 0.85, 0.0);
    PP_VERIFY(tp_m085 < tp_m055);

    auto ice_yes = CompressibilityModel::fromTAS(160.0, 10000.0, -5.0);
    PP_VERIFY(ice_yes.icing_risk);
    auto ice_too_cold = CompressibilityModel::fromTAS(460.0, 35000.0, 0.0);
    PP_VERIFY(!ice_too_cold.icing_risk);

    std::cout << " -> CompressibilityModel tests complete.\n" << std::endl;
}

void testWindTriangle()
{
    std::cout << "Running WindTriangle tests..." << std::endl;

    auto res = NavigationCore::solveWindTriangle(90.0, 150.0, 45.0, 30.0);
    PP_VERIFY(res.valid);
    PP_VERIFY_NEAR(res.true_heading_deg, 81.87, 0.1);
    PP_VERIFY_NEAR(res.ground_speed_kts, 127.28, 0.1);
    PP_VERIFY_NEAR(res.wind_correction_angle_deg, -8.13, 0.1);

    auto inv = NavigationCore::solveInverseWind(90.0, res.true_heading_deg, 150.0, res.ground_speed_kts);
    PP_VERIFY(inv.valid);
    PP_VERIFY_NEAR(inv.wind_dir_deg, 45.0, 0.1);
    PP_VERIFY_NEAR(inv.wind_speed_kts, 30.0, 0.1);

    // Invalid inputs & excessive winds
    auto neg_wind = NavigationCore::solveWindTriangle(90.0, 150.0, 45.0, -10.0);
    PP_VERIFY(!neg_wind.valid);
    auto nan_wind = NavigationCore::solveWindTriangle(90.0, std::numeric_limits<double>::quiet_NaN(), 45.0, 20.0);
    PP_VERIFY(!nan_wind.valid);
    auto xw_exceeded = NavigationCore::solveWindTriangle(90.0, 100.0, 180.0, 120.0);
    PP_VERIFY(!xw_exceeded.valid);
    PP_VERIFY_NEAR(xw_exceeded.crosswind_kts, 120.0, 0.01);

    std::cout << " -> WindTriangle tests complete.\n" << std::endl;
}

void testNavigationAndFuel()
{
    std::cout << "Running Navigation, Climb/Descent, 1-in-60 & Fuel tests..." << std::endl;

    auto ete = NavigationCore::calculateETE(450.0, 450.0);
    PP_VERIFY_NEAR(ete.time_minutes, 60.0, 0.01);

    auto fuel = NavigationCore::calculateFuelPlan(60.0, 12.0, 30.0, 50.0, 450.0, 6.0, false);
    PP_VERIFY_NEAR(fuel.leg_fuel_used, 12.0, 0.01);
    PP_VERIFY_NEAR(fuel.reserve_fuel, 6.0, 0.01);
    PP_VERIFY_NEAR(fuel.total_fuel_required, 18.0, 0.01);
    PP_VERIFY_NEAR(fuel.remaining_fuel, 38.0, 0.01);
    PP_VERIFY(fuel.is_fuel_sufficient);
    PP_VERIFY(!fuel.is_reserve_violated);
    PP_VERIFY_NEAR(fuel.endurance_minutes, 250.0, 0.1);

    auto fuel_short = NavigationCore::calculateFuelPlan(60.0, 12.0, 30.0, 15.0, 450.0, 6.0, false);
    PP_VERIFY(fuel_short.is_fuel_sufficient);
    PP_VERIFY(fuel_short.is_reserve_violated);

    auto fuel_empty = NavigationCore::calculateFuelPlan(120.0, 12.0, 30.0, 20.0, 450.0, 6.0, false);
    PP_VERIFY(!fuel_empty.is_fuel_sufficient);
    PP_VERIFY(fuel_empty.is_reserve_violated);

    // Descent profile
    auto desc = NavigationCore::calculateClimbDescent(35000.0, 5000.0, 2000.0, 400.0);
    PP_VERIFY(!desc.is_climb && !desc.is_level);
    PP_VERIFY_NEAR(desc.time_minutes, 15.0, 0.01);
    PP_VERIFY_NEAR(desc.distance_nm, 100.0, 0.01);
    PP_VERIFY_NEAR(desc.descent_rule_of_thumb_nm, 90.0, 0.01);
    PP_VERIFY(desc.target_3deg_fpm > 2100.0 && desc.target_3deg_fpm < 2140.0);

    // Climb & level profiles
    auto climb = NavigationCore::calculateClimbDescent(5000.0, 35000.0, 2000.0, 400.0);
    PP_VERIFY(climb.is_climb && !climb.is_level);
    PP_VERIFY_NEAR(climb.descent_rule_of_thumb_nm, 0.0, 0.001);

    auto lvl = NavigationCore::calculateClimbDescent(10000.0, 10000.0, 1000.0, 250.0);
    PP_VERIFY(lvl.is_level && !lvl.is_climb);

    // Runway wind, exact heading override, and has_gust flag
    auto rwy_wrap = NavigationCore::calculateRunwayWind(37, 10.0, 20.0, 30.0);
    PP_VERIFY_EQ(rwy_wrap.runway_number, 1);
    PP_VERIFY(rwy_wrap.has_gust);
    PP_VERIFY_NEAR(rwy_wrap.headwind_kts, 20.0, 0.01);
    PP_VERIFY_NEAR(rwy_wrap.headwind_gust_kts, 30.0, 0.01);

    auto rwy_exact = NavigationCore::calculateRunwayWindExact(27, 274.0, 304.0, 20.0, 0.0);
    PP_VERIFY(!rwy_exact.has_gust);
    PP_VERIFY_NEAR(rwy_exact.crosswind_kts, 10.0, 0.01);
    PP_VERIFY_NEAR(rwy_exact.headwind_kts, 17.32, 0.05);

    // 1-in-60 geometric bounds, small-angle warning, and linear breakdown guard
    auto oc_impossible = NavigationCore::calculate1in60Rule(10.0, 15.0, 50.0, 90.0, true);
    PP_VERIFY(!oc_impossible.valid);
    PP_VERIFY(!oc_impossible.rule_1in60_valid);

    auto oc_large_ca = NavigationCore::calculate1in60Rule(100.0, 10.0, 20.0, 90.0, true);
    PP_VERIFY(oc_large_ca.valid);
    PP_VERIFY(oc_large_ca.rule_1in60_valid);
    PP_VERIFY(oc_large_ca.small_angle_warning); // off/rem = 0.50 > 0.25
    PP_VERIFY_NEAR(oc_large_ca.exact_closing_angle_deg, std::atan2(10.0, 20.0) * RAD2DEG, 0.01);

    // Steep closing angle where linear 1-in-60 breaks down (CA = 200° >= 90°), yet exact trig is valid
    auto oc_breakdown = NavigationCore::calculate1in60Rule(60.0, 10.0, 3.0, 90.0, true);
    PP_VERIFY(oc_breakdown.valid);
    PP_VERIFY(!oc_breakdown.rule_1in60_valid);
    PP_VERIFY(oc_breakdown.small_angle_warning);
    const double exp_te = std::asin(10.0 / 60.0) * RAD2DEG;
    const double exp_ca = std::atan2(10.0, 3.0) * RAD2DEG;
    PP_VERIFY_NEAR(oc_breakdown.exact_track_error_deg, exp_te, 0.01);
    PP_VERIFY_NEAR(oc_breakdown.exact_closing_angle_deg, exp_ca, 0.01);
    PP_VERIFY_NEAR(oc_breakdown.exact_corrected_heading_deg, 90.0 - (exp_te + exp_ca), 0.05);
    PP_VERIFY_EQ(NavigationCore::toAviationHeading(oc_breakdown.exact_corrected_heading_deg), 7);
    PP_VERIFY_NEAR(oc_breakdown.corrected_heading_deg, oc_breakdown.exact_corrected_heading_deg, 0.01);

    // formatTime rounding (> 1 hr)
    PP_VERIFY_EQ(NavigationCore::formatTime(90.9), std::string("1h 31m"));

    std::cout << " -> Navigation, Climb/Descent, 1-in-60 & Fuel tests complete.\n" << std::endl;
}

void testFlightEnvelope()
{
    std::cout << "Running FlightEnvelope (Transonic C_L,max(M) & Load Factor) tests..." << std::endl;

    auto presets = FlightEnvelope::getPresets();
    PP_VERIFY(presets.size() >= 8);

    // Cessna 172S: VNE-only piston aircraft (no synthetic Mach limit or Coffin Corner)
    const auto& c172 = presets[0];
    PP_VERIFY(c172.is_piston);
    PP_VERIFY(c172.propulsion == PropulsionType::Piston);
    PP_VERIFY(!c172.has_mach_limit);
    PP_VERIFY_NEAR(FlightEnvelope::calculateCoffinCornerAltitude(c172), 0.0, 0.01);
    auto c172State = FlightEnvelope::evaluateState(c172, 6000.0, 110.0, 0.0, 1.3);
    PP_VERIFY(!c172State.has_coffin_corner);
    PP_VERIFY(!c172State.has_crossover);
    PP_VERIFY(!c172State.is_in_stall && !c172State.is_overspeed && !c172State.is_above_service_ceiling);

    auto c172AtCeil = FlightEnvelope::evaluateState(c172, c172.service_ceiling_ft, 95.0, 0.0, 1.3);
    PP_VERIFY(!c172AtCeil.is_above_service_ceiling);
    auto c172AboveCeil = FlightEnvelope::evaluateState(c172, 15000.0, 95.0, 0.0, 1.3);
    PP_VERIFY(c172AboveCeil.is_above_service_ceiling);

    // Transonic C_L,max(M) degradation factor properties (jets + turboprop low-MMO floor)
    PP_VERIFY_NEAR(FlightEnvelope::transonicClMaxRatio(0.30, 0.82, true), 1.0, 1e-6);
    const double kAtMmo = FlightEnvelope::transonicClMaxRatio(0.82, 0.82, true);
    PP_VERIFY(kAtMmo > 0.50 && kAtMmo < 0.65);

    // Low-MMO turboprop (King Air 350, MMO 0.58) must not incur shock degradation at incompressible Mach <= 0.3375
    const auto& ka350 = presets[1];
    PP_VERIFY(ka350.propulsion == PropulsionType::Turboprop);
    PP_VERIFY_NEAR(FlightEnvelope::transonicClMaxRatio(0.30, ka350.mmo, true), 1.0, 1e-6);
    const double kaClAtMmo = FlightEnvelope::transonicClMaxRatio(ka350.mmo, ka350.mmo, true);
    PP_VERIFY(kaClAtMmo > 0.75 && kaClAtMmo < 0.85);
    auto kaCeilingState = FlightEnvelope::evaluateState(ka350, ka350.service_ceiling_ft, 180.0, 0.0, 1.3);
    PP_VERIFY_NEAR(kaCeilingState.cl_max_ratio, 1.0, 1e-6);
    PP_VERIFY(!kaCeilingState.is_above_service_ceiling);
    auto kaAboveCeil = FlightEnvelope::evaluateState(ka350, ka350.service_ceiling_ft + 1000.0, 180.0, 0.0, 1.3);
    PP_VERIFY(kaAboveCeil.is_above_service_ceiling);

    // Every Mach-limited nominal mid-cruise preset must have its 1.3g Coffin Corner above its certified service ceiling
    for (const auto& preset : presets) {
        if (!preset.has_mach_limit) continue;
        const double presetCoffin = FlightEnvelope::calculateCoffinCornerAltitude(preset, 0.0, 1.3);
        PP_VERIFY(presetCoffin > preset.service_ceiling_ft + 500.0);
    }

    // Boeing 777F mid-cruise preset check (Coffin Corner cleanly above FL431 ceiling)
    const auto& b777f = presets[7];
    const double b777fCoffin = FlightEnvelope::calculateCoffinCornerAltitude(b777f, 0.0, 1.3);
    PP_VERIFY(b777fCoffin > 45000.0 && b777fCoffin < 48000.0);

    // Single-source semantic version header sanity
    static_assert(POCKETPILOT_VERSION_MAJOR == 2, "Expected major version 2");
    static_assert(POCKETPILOT_VERSION_MINOR == 7, "Expected minor version 7");
    static_assert(POCKETPILOT_VERSION_PATCH == 1, "Expected patch version 1");
    PP_VERIFY_EQ(std::string(POCKETPILOT_VERSION_STR), std::string("2.7.1"));

    // Boeing 737-800: realistic 1.3g Coffin Corner (~FL433) vs 1.0g (~FL488)
    const auto& b737 = presets[3];
    PP_VERIFY(b737.propulsion == PropulsionType::Turbofan);
    PP_VERIFY(b737.has_mach_limit);
    auto b737AboveCeil = FlightEnvelope::evaluateState(b737, 42000.0, 230.0, 0.0, 1.3);
    PP_VERIFY(b737AboveCeil.is_above_service_ceiling);
    PP_VERIFY(!b737AboveCeil.is_above_coffin_corner);
    double crossover = FlightEnvelope::calculateCrossoverAltitude(280.0, 0.82);
    std::cout << "  280kt / M0.82 Analytical Crossover: " << crossover << " ft" << std::endl;
    PP_VERIFY(crossover > 34800.0 && crossover < 35050.0);

    double coffin13g = FlightEnvelope::calculateCoffinCornerAltitude(b737, 0.0, 1.3);
    double coffin10g = FlightEnvelope::calculateCoffinCornerAltitude(b737, 0.0, 1.0);
    std::cout << "  B737-800 Coffin Corner: 1.3g = FL" << static_cast<int>(std::round(coffin13g / 100.0))
              << " | 1.0g = FL" << static_cast<int>(std::round(coffin10g / 100.0)) << std::endl;
    PP_VERIFY(coffin13g > b737.service_ceiling_ft && coffin13g < 46000.0);
    PP_VERIFY(coffin10g > coffin13g + 3000.0 && coffin10g < 52000.0);

    // Envelope points: primary 1.3g buffet TAS must strictly exceed textbook 1.0g constant-C_L,max TAS
    auto env = FlightEnvelope::generateEnvelope(b737, 45000.0, 0.0, 45, 1.3);
    PP_VERIFY(env.size() == 46);
    PP_VERIFY(env.back().stall_tas_kts > env.back().textbook_stall_tas_kts);

    // Evaluate overspeed & above-coffin-corner states
    auto over = FlightEnvelope::evaluateState(b737, 35000.0, 360.0, 0.0, 1.3);
    PP_VERIFY(over.is_overspeed);
    PP_VERIFY(!over.is_in_stall);

    auto aboveCoffin = FlightEnvelope::evaluateState(b737, coffin13g + 2000.0, 200.0, 0.0, 1.3);
    PP_VERIFY(aboveCoffin.is_above_coffin_corner);
    PP_VERIFY(aboveCoffin.is_coffin_corner_warning);

    std::cout << " -> FlightEnvelope tests complete.\n" << std::endl;
}

void testHoldingPattern()
{
    std::cout << "Running HoldingPattern (FAA AIM 5-3-8 / ICAO Doc 8168) tests..." << std::endl;

    auto r_direct_on_inb = NavigationCore::calculateHoldingEntry(180.0, 180.0, true);
    PP_VERIFY(r_direct_on_inb.entry_type == HoldingEntryType::Direct);
    auto r_direct_from_nonhold = NavigationCore::calculateHoldingEntry(180.0, 270.0, true);
    PP_VERIFY(r_direct_from_nonhold.entry_type == HoldingEntryType::Direct);
    auto r_direct_b1 = NavigationCore::calculateHoldingEntry(180.0, 110.0, true);
    PP_VERIFY(r_direct_b1.entry_type == HoldingEntryType::Direct);
    auto r_direct_b2 = NavigationCore::calculateHoldingEntry(180.0, 290.0, true);
    PP_VERIFY(r_direct_b2.entry_type == HoldingEntryType::Direct);

    auto r_teardrop = NavigationCore::calculateHoldingEntry(180.0, 330.0, true);
    PP_VERIFY(r_teardrop.entry_type == HoldingEntryType::Teardrop);
    PP_VERIFY_NEAR(r_teardrop.teardrop_heading_deg, 330.0, 0.01);
    auto r_teardrop_recip = NavigationCore::calculateHoldingEntry(180.0, 360.0, true);
    PP_VERIFY(r_teardrop_recip.entry_type == HoldingEntryType::Teardrop);

    auto r_parallel = NavigationCore::calculateHoldingEntry(180.0, 90.0, true);
    PP_VERIFY(r_parallel.entry_type == HoldingEntryType::Parallel);
    PP_VERIFY_NEAR(r_parallel.outbound_heading_deg, 0.0, 0.01);

    auto l_direct_on_inb = NavigationCore::calculateHoldingEntry(180.0, 180.0, false);
    PP_VERIFY(l_direct_on_inb.entry_type == HoldingEntryType::Direct);
    auto l_direct_from_nonhold = NavigationCore::calculateHoldingEntry(180.0, 90.0, false);
    PP_VERIFY(l_direct_from_nonhold.entry_type == HoldingEntryType::Direct);

    auto l_teardrop = NavigationCore::calculateHoldingEntry(180.0, 30.0, false);
    PP_VERIFY(l_teardrop.entry_type == HoldingEntryType::Teardrop);
    PP_VERIFY_NEAR(l_teardrop.teardrop_heading_deg, 30.0, 0.01);
    auto l_teardrop_recip = NavigationCore::calculateHoldingEntry(180.0, 360.0, false);
    PP_VERIFY(l_teardrop_recip.entry_type == HoldingEntryType::Teardrop);

    auto l_parallel = NavigationCore::calculateHoldingEntry(180.0, 270.0, false);
    PP_VERIFY(l_parallel.entry_type == HoldingEntryType::Parallel);

    std::cout << " -> HoldingPattern tests complete.\n" << std::endl;
}

void testHeadingAndTVMDC()
{
    std::cout << "Running Heading, Variation & TVMDC tests..." << std::endl;

    PP_VERIFY_EQ(NavigationCore::normalizeHeading(0.0), 0.0);
    PP_VERIFY_EQ(NavigationCore::normalizeHeading(360.0), 0.0);
    PP_VERIFY_EQ(NavigationCore::normalizeHeading(-90.0), 270.0);
    PP_VERIFY(NavigationCore::normalizeHeading(-1e-17) < 360.0);
    PP_VERIFY_EQ(NavigationCore::normalizeHeading(720.0), 0.0);
    PP_VERIFY_NEAR(NavigationCore::normalizeHeading(1000000.0 * 360.0 + 45.0), 45.0, 0.0001);

    PP_VERIFY_EQ(NavigationCore::toAviationHeading(0.0), 360);
    PP_VERIFY_EQ(NavigationCore::toAviationHeading(360.0), 360);
    PP_VERIFY_EQ(NavigationCore::toAviationHeading(89.7), 90);
    PP_VERIFY_EQ(NavigationCore::formatHeading(90.0), std::string("090°"));
    PP_VERIFY_EQ(NavigationCore::formatHeading(0.0), std::string("360°"));

    PP_VERIFY_EQ(NavigationCore::formatVariation(12.0), std::string("12.0° E"));
    PP_VERIFY_EQ(NavigationCore::formatVariation(-7.5), std::string("7.5° W"));
    PP_VERIFY_EQ(NavigationCore::formatDeviation(1.0), std::string("+1.0° (1.0° W)"));
    PP_VERIFY_EQ(NavigationCore::formatDeviation(-2.0), std::string("-2.0° (2.0° E)"));

    double mag_e = NavigationCore::trueToMagnetic(90.0, 12.0);
    PP_VERIFY_NEAR(mag_e, 78.0, 0.001);
    PP_VERIFY_NEAR(NavigationCore::magneticToTrue(mag_e, 12.0), 90.0, 0.001);

    double mag_w = NavigationCore::trueToMagnetic(90.0, -7.0);
    PP_VERIFY_NEAR(mag_w, 97.0, 0.001);
    PP_VERIFY_NEAR(NavigationCore::magneticToTrue(mag_w, -7.0), 90.0, 0.001);

    auto card = NavigationCore::getDefaultDeviationCard();
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(0.0, card), +1.0, 0.001);
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(30.0, card), -2.0, 0.001);
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(15.0, card), -0.5, 0.001);
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(345.0, card), -0.5, 0.001);

    // Custom card omitting redundant deviation_deg field (auto-derived from steer - for)
    std::vector<CompassDeviationEntry> inferredCard = {
        {  30.0,  28.0, 0.0 },
        {  60.0,  62.0, 0.0 }
    };
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(30.0, inferredCard), -2.0, 0.001);
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(45.0, inferredCard), 0.0, 0.001);

    // Offset custom deviation card wrap-around (15° -> 345° across 000°)
    std::vector<CompassDeviationEntry> offsetCard = {
        { 345.0, 341.0, -4.0 },
        {  15.0,  19.0, +4.0 }
    };
    PP_VERIFY_NEAR(NavigationCore::interpolateCompassDeviation(0.0, offsetCard), 0.0, 0.001);

    // Zero deviation card option
    auto zeroRes = NavigationCore::solveWindTriangle(90.0, 150.0, 45.0, 30.0, 10.0, NavigationCore::getZeroDeviationCard());
    PP_VERIFY_NEAR(zeroRes.compass_deviation_deg, 0.0, 0.001);
    PP_VERIFY_NEAR(zeroRes.compass_heading_deg, zeroRes.magnetic_heading_deg, 0.001);
    PP_VERIFY_EQ(zeroRes.variation_str, std::string("10.0° E"));

    auto tvmdc = NavigationCore::calculateTVMDC(90.0, 10.0);
    PP_VERIFY_NEAR(tvmdc.magnetic_heading_deg, 80.0, 0.001);
    PP_VERIFY_NEAR(tvmdc.deviation_deg, +1.0, 0.01);
    PP_VERIFY_NEAR(tvmdc.compass_heading_deg, 81.0, 0.01);
    PP_VERIFY_EQ(tvmdc.steer_compass_str, std::string("081°"));

    std::cout << " -> Heading, Variation & TVMDC tests complete.\n" << std::endl;
}

int main()
{
    std::cout << "=== POCKETPILOT AERODYNAMICS & NAVIGATION VERIFICATION ===" << std::endl;
    testAtmosphereModel();
    testCompressibilityModel();
    testWindTriangle();
    testNavigationAndFuel();
    testFlightEnvelope();
    testHoldingPattern();
    testHeadingAndTVMDC();

    if (PocketPilotTest::failureCount() > 0) {
        std::cerr << "=== VERIFICATION FAILED WITH " << PocketPilotTest::failureCount() << " ERROR(S)! ===" << std::endl;
        return 1;
    }

    std::cout << "=== ALL VERIFICATION TESTS PASSED SUCCESSFULLY! ===" << std::endl;
    return 0;
}
