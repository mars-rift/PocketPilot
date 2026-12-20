#include <iostream>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <limits>

#include "../AeroCore/AtmosphereModel.h"
#include "../AeroCore/CompressibilityModel.h"
#include "../AeroCore/NavigationCore.h"
#include "../AeroCore/FlightEnvelope.h"
#include "../AeroCore/UnitConverter.h"

using namespace AeroCore;

void testAtmosphereModel()
{
    std::cout << "Running AtmosphereModel tests..." << std::endl;

    // Test 1: Sea Level ISA Standard
    auto sl = AtmosphereModel::calculate(0.0, 0.0);
    std::cout << "  SL Temp: " << sl.isa_temp_c << " C, Pres: " << sl.pressure_hpa
              << " hPa, Density: " << sl.density_kgm3 << " kg/m3, Sound: " << sl.speed_of_sound_kts << " kts" << std::endl;
    assert(std::abs(sl.isa_temp_c - 15.0) < 0.01);
    assert(std::abs(sl.pressure_hpa - 1013.25) < 0.01);
    assert(std::abs(sl.pressure_inhg - 29.92126) < 0.001);
    assert(std::abs(sl.density_kgm3 - 1.225) < 0.001);
    assert(std::abs(sl.speed_of_sound_kts - 661.48) < 0.1);

    // Test 2: Tropopause (36,089.24 ft)
    auto tropo = AtmosphereModel::calculate(AtmosphereModel::H_TROPO_FT, 0.0);
    assert(std::abs(tropo.isa_temp_c - (-56.5)) < 0.01);
    assert(std::abs(tropo.pressure_hpa - 226.32) < 0.05);
    assert(std::abs(tropo.speed_of_sound_kts - 573.57) < 0.1);

    // Test 3: Stratosphere Layers (FL450 isothermal + FL750 upper lapse +0.001 K/m)
    auto fl450 = AtmosphereModel::calculate(45000.0, 0.0);
    assert(std::abs(fl450.isa_temp_c - (-56.5)) < 0.01);
    assert(fl450.pressure_hpa < tropo.pressure_hpa);

    auto fl750 = AtmosphereModel::calculate(75000.0, 0.0);
    assert(fl750.isa_temp_c > -56.5); // Positive lapse rate above 20 km (65,617 ft)
    assert(std::abs(AtmosphereModel::pressureAltitudeFromPa(fl750.pressure_pa) - 75000.0) < 0.1);

    // Test 4: Density Altitude (Troposphere + Lower Stratosphere + Mid Stratosphere)
    double da_tropos = AtmosphereModel::calculateDensityAltitude(5000.0, 25.0);
    assert(da_tropos > 7000.0 && da_tropos < 7800.0);

    // Standard ISA at ANY altitude must satisfy Density Altitude == Pressure Altitude
    for (double pa : {0.0, 18000.0, 36089.24, 45000.0, 60000.0, 75000.0}) {
        double isa_oat = AtmosphereModel::isaTemperatureC(pa);
        double da_isa = AtmosphereModel::calculateDensityAltitude(pa, isa_oat);
        assert(std::abs(da_isa - pa) < 0.5);
    }

    // Hot stratospheric day at FL450 (+10°C above -56.5°C -> -46.5°C) must yield DA > 45,000 ft
    double da_fl450_hot = AtmosphereModel::calculateDensityAltitude(45000.0, -46.5);
    assert(da_fl450_hot > 45800.0 && da_fl450_hot < 46200.0);

    // Test 5: Cold-weather True Altitude ("High to Low, Look Out Below")
    double true_cold = AtmosphereModel::calculateTrueAltitude(10000.0, 10000.0, -30.0, 0.0);
    assert(true_cold < 9200.0);
    double true_std = AtmosphereModel::calculateTrueAltitude(10000.0, 10000.0, AtmosphereModel::isaTemperatureC(10000.0), 0.0);
    assert(std::abs(true_std - 10000.0) < 0.01);

    std::cout << " -> AtmosphereModel tests PASSED!\n" << std::endl;
}

void testCompressibilityModel()
{
    std::cout << "Running CompressibilityModel tests..." << std::endl;

    // Test 1: Sea Level low speed (M = 0.2)
    auto sl_state = CompressibilityModel::fromCAS(132.0, 0.0, 0.0);
    assert(std::abs(sl_state.mach - 0.19955) < 0.001);
    assert(std::abs(sl_state.tas_kts - 132.0) < 0.5);
    assert(std::abs(sl_state.compressibility_factor_fc - 1.0) < 0.001);

    // Test 2: High Altitude Transonic Cruise (CAS 280 kt at FL350)
    auto fl350_state = CompressibilityModel::fromCAS(280.0, 35000.0, 0.0);
    assert(fl350_state.mach > 0.80 && fl350_state.mach < 0.84);
    assert(fl350_state.tas_kts > 465.0 && fl350_state.tas_kts < 480.0);
    assert(fl350_state.compressibility_factor_fc > 0.85 && fl350_state.compressibility_factor_fc < 1.0);
    assert(fl350_state.eas_minus_cas_kts < 0.0);

    // Test 3: Total Air Temperature & Ram Rise
    double tat = CompressibilityModel::calculateTAT(-54.0, 0.80, 0.98);
    double ramRise = CompressibilityModel::calculateRamRise(-54.0, 0.80, 0.98);
    assert(std::abs(ramRise - 27.49) < 0.2);
    assert(std::abs(tat - (-26.51)) < 0.2);

    // Test 4: Subsonic & Supersonic Rayleigh Pitot Round-Trip Consistency
    for (double m : {0.20, 0.78, 1.00, 1.45, 2.20}) {
        auto stM = CompressibilityModel::fromMach(m, 40000.0, 0.0);
        auto stCAS = CompressibilityModel::fromCAS(stM.cas_kts, 40000.0, 0.0);
        auto stTAS = CompressibilityModel::fromTAS(stM.tas_kts, 40000.0, 0.0);

        assert(std::abs(stCAS.mach - m) < 1e-4);
        assert(std::abs(stCAS.tas_kts - stM.tas_kts) < 0.05);
        assert(std::abs(stTAS.cas_kts - stM.cas_kts) < 0.05);
        assert(stM.impact_pressure_pa > stM.dynamic_pressure_pa);
        assert(stM.supersonic == (m >= 1.0));
    }

    // Test 5: Propulsion Lapse & Icing Risk Band
    assert(std::abs(CompressibilityModel::estimateTurbineThrustRatio(0.0, 0.0, 0.0) - 1.0) < 0.001);
    double cruise_thrust = CompressibilityModel::estimateTurbineThrustRatio(35000.0, 0.78, 0.0);
    assert(cruise_thrust > 0.20 && cruise_thrust < 0.30);

    assert(std::abs(CompressibilityModel::estimatePistonPowerRatio(0.0, 0.0) - 1.0) < 0.001);
    assert(CompressibilityModel::estimatePistonPowerRatio(10000.0, 0.0) < 0.75);

    auto ice_yes = CompressibilityModel::fromTAS(160.0, 10000.0, -5.0);
    assert(ice_yes.icing_risk);
    auto ice_too_cold = CompressibilityModel::fromTAS(460.0, 35000.0, 0.0);
    assert(!ice_too_cold.icing_risk);

    std::cout << " -> CompressibilityModel tests PASSED!\n" << std::endl;
}

void testWindTriangle()
{
    std::cout << "Running WindTriangle tests..." << std::endl;

    auto res = NavigationCore::solveWindTriangle(90.0, 150.0, 45.0, 30.0);
    assert(res.valid);
    assert(std::abs(res.true_heading_deg - 81.87) < 0.1);
    assert(std::abs(res.ground_speed_kts - 127.28) < 0.1);
    assert(std::abs(res.wind_correction_angle_deg - (-8.13)) < 0.1);

    auto inv = NavigationCore::solveInverseWind(90.0, res.true_heading_deg, 150.0, res.ground_speed_kts);
    assert(inv.valid);
    assert(std::abs(inv.wind_dir_deg - 45.0) < 0.1);
    assert(std::abs(inv.wind_speed_kts - 30.0) < 0.1);

    // Invalid inputs & excessive winds
    auto neg_wind = NavigationCore::solveWindTriangle(90.0, 150.0, 45.0, -10.0);
    assert(!neg_wind.valid);
    auto nan_wind = NavigationCore::solveWindTriangle(90.0, std::numeric_limits<double>::quiet_NaN(), 45.0, 20.0);
    assert(!nan_wind.valid);
    auto xw_exceeded = NavigationCore::solveWindTriangle(90.0, 100.0, 180.0, 120.0);
    assert(!xw_exceeded.valid);
    assert(std::abs(xw_exceeded.crosswind_kts - 120.0) < 0.01);

    std::cout << " -> WindTriangle tests PASSED!\n" << std::endl;
}

void testNavigationAndFuel()
{
    std::cout << "Running Navigation, Climb/Descent & Fuel tests..." << std::endl;

    auto ete = NavigationCore::calculateETE(450.0, 450.0);
    assert(std::abs(ete.time_minutes - 60.0) < 0.01);

    auto fuel = NavigationCore::calculateFuelPlan(60.0, 12.0, 30.0, 50.0, 450.0, 6.0, false);
    assert(std::abs(fuel.leg_fuel_used - 12.0) < 0.01);
    assert(std::abs(fuel.reserve_fuel - 6.0) < 0.01);
    assert(std::abs(fuel.total_fuel_required - 18.0) < 0.01);
    assert(std::abs(fuel.remaining_fuel - 38.0) < 0.01);
    assert(fuel.is_fuel_sufficient);
    assert(!fuel.is_reserve_violated);
    assert(std::abs(fuel.endurance_minutes - 250.0) < 0.1);

    auto fuel_short = NavigationCore::calculateFuelPlan(60.0, 12.0, 30.0, 15.0, 450.0, 6.0, false);
    assert(fuel_short.is_fuel_sufficient);
    assert(fuel_short.is_reserve_violated);

    auto fuel_empty = NavigationCore::calculateFuelPlan(120.0, 12.0, 30.0, 20.0, 450.0, 6.0, false);
    assert(!fuel_empty.is_fuel_sufficient);
    assert(fuel_empty.is_reserve_violated);

    // Descent profile
    auto desc = NavigationCore::calculateClimbDescent(35000.0, 5000.0, 2000.0, 400.0);
    assert(!desc.is_climb && !desc.is_level);
    assert(std::abs(desc.time_minutes - 15.0) < 0.01);
    assert(std::abs(desc.distance_nm - 100.0) < 0.01);
    assert(std::abs(desc.descent_rule_of_thumb_nm - 90.0) < 0.01);
    assert(desc.target_3deg_fpm > 2100.0 && desc.target_3deg_fpm < 2140.0);

    // Climb profile
    auto climb = NavigationCore::calculateClimbDescent(5000.0, 35000.0, 2000.0, 400.0);
    assert(climb.is_climb && !climb.is_level);
    assert(std::abs(climb.descent_rule_of_thumb_nm - 0.0) < 0.001);

    // Level profile
    auto lvl = NavigationCore::calculateClimbDescent(10000.0, 10000.0, 1000.0, 250.0);
    assert(lvl.is_level && !lvl.is_climb);

    // Runway wind & normalization
    auto rwy_wrap = NavigationCore::calculateRunwayWind(37, 10.0, 20.0, 30.0);
    assert(rwy_wrap.runway_number == 1);
    assert(std::abs(rwy_wrap.headwind_kts - 20.0) < 0.01);
    assert(std::abs(rwy_wrap.headwind_gust_kts - 30.0) < 0.01);

    // formatTime rounding (> 1 hr)
    assert(NavigationCore::formatTime(90.9) == "1h 31m");

    std::cout << " -> Navigation, Climb/Descent & Fuel tests PASSED!\n" << std::endl;
}

void testFlightEnvelope()
{
    std::cout << "Running FlightEnvelope tests..." << std::endl;

    auto presets = FlightEnvelope::getPresets();
    assert(presets.size() >= 8);
    assert(presets[0].is_piston);
    assert(!presets[3].is_piston);

    auto b737 = presets[3];
    double crossover = FlightEnvelope::calculateCrossoverAltitude(280.0, 0.82);
    std::cout << "  280kt / M0.82 Analytical Crossover: " << crossover << " ft" << std::endl;
    assert(crossover > 34800.0 && crossover < 35050.0);

    double coffin = FlightEnvelope::calculateCoffinCornerAltitude(b737);
    assert(coffin > b737.service_ceiling_ft);

    // Evaluate overspeed & above-coffin-corner states
    auto over = FlightEnvelope::evaluateState(b737, 35000.0, 360.0, 0.0);
    assert(over.is_overspeed);
    assert(!over.is_in_stall);

    auto aboveCoffin = FlightEnvelope::evaluateState(b737, coffin + 2000.0, 200.0, 0.0);
    assert(aboveCoffin.is_above_coffin_corner);
    assert(aboveCoffin.is_coffin_corner_warning);

    std::cout << " -> FlightEnvelope tests PASSED!\n" << std::endl;
}

void testHoldingPattern()
{
    std::cout << "Running HoldingPattern (FAA AIM 5-3-8 / ICAO Doc 8168) tests..." << std::endl;

    // Standard Right Turns (Inbound 180°, Outbound 360°, Holding side West):
    // Direct Sector 3: [-70°, +110°] -> Heading [110°, 290°]
    auto r_direct_on_inb = NavigationCore::calculateHoldingEntry(180.0, 180.0, true);
    assert(r_direct_on_inb.entry_type == HoldingEntryType::Direct);
    auto r_direct_from_nonhold = NavigationCore::calculateHoldingEntry(180.0, 270.0, true);
    assert(r_direct_from_nonhold.entry_type == HoldingEntryType::Direct);
    auto r_direct_b1 = NavigationCore::calculateHoldingEntry(180.0, 110.0, true);
    assert(r_direct_b1.entry_type == HoldingEntryType::Direct);
    auto r_direct_b2 = NavigationCore::calculateHoldingEntry(180.0, 290.0, true);
    assert(r_direct_b2.entry_type == HoldingEntryType::Direct);

    // Teardrop Sector 2: (+110°, +180°] -> Heading (290°, 360°]
    auto r_teardrop = NavigationCore::calculateHoldingEntry(180.0, 330.0, true);
    assert(r_teardrop.entry_type == HoldingEntryType::Teardrop);
    assert(std::abs(r_teardrop.teardrop_heading_deg - 330.0) < 0.01);
    auto r_teardrop_recip = NavigationCore::calculateHoldingEntry(180.0, 360.0, true);
    assert(r_teardrop_recip.entry_type == HoldingEntryType::Teardrop);

    // Parallel Sector 1: (-180°, -70°) -> Heading (000°, 110°)
    auto r_parallel = NavigationCore::calculateHoldingEntry(180.0, 90.0, true);
    assert(r_parallel.entry_type == HoldingEntryType::Parallel);
    assert(std::abs(r_parallel.outbound_heading_deg - 0.0) < 0.01);

    // Non-Standard Left Turns (Inbound 180°, Outbound 360°, Holding side East):
    // Direct Sector 3: [-110°, +70°] -> Heading [070°, 250°]
    auto l_direct_on_inb = NavigationCore::calculateHoldingEntry(180.0, 180.0, false);
    assert(l_direct_on_inb.entry_type == HoldingEntryType::Direct);
    auto l_direct_from_nonhold = NavigationCore::calculateHoldingEntry(180.0, 90.0, false);
    assert(l_direct_from_nonhold.entry_type == HoldingEntryType::Direct);

    // Teardrop Sector 2: (-180°, -110°) or 180° -> Heading (000°, 070°) & 360°
    auto l_teardrop = NavigationCore::calculateHoldingEntry(180.0, 30.0, false);
    assert(l_teardrop.entry_type == HoldingEntryType::Teardrop);
    assert(std::abs(l_teardrop.teardrop_heading_deg - 30.0) < 0.01);
    auto l_teardrop_recip = NavigationCore::calculateHoldingEntry(180.0, 360.0, false);
    assert(l_teardrop_recip.entry_type == HoldingEntryType::Teardrop);

    // Parallel Sector 1: (+70°, +180°) -> Heading (250°, 360°)
    auto l_parallel = NavigationCore::calculateHoldingEntry(180.0, 270.0, false);
    assert(l_parallel.entry_type == HoldingEntryType::Parallel);

    std::cout << " -> HoldingPattern tests PASSED!\n" << std::endl;
}

void testHeadingAndTVMDC()
{
    std::cout << "Running Heading, Variation & TVMDC tests..." << std::endl;

    assert(NavigationCore::normalizeHeading(0.0) == 0.0);
    assert(NavigationCore::normalizeHeading(360.0) == 0.0);
    assert(NavigationCore::normalizeHeading(-90.0) == 270.0);
    assert(NavigationCore::normalizeHeading(-1e-17) < 360.0);
    assert(NavigationCore::normalizeHeading(720.0) == 0.0);
    assert(std::abs(NavigationCore::normalizeHeading(1000000.0 * 360.0 + 45.0) - 45.0) < 0.0001);

    assert(NavigationCore::toAviationHeading(0.0) == 360);
    assert(NavigationCore::toAviationHeading(360.0) == 360);
    assert(NavigationCore::toAviationHeading(89.7) == 90);
    assert(NavigationCore::formatHeading(90.0) == "090°");
    assert(NavigationCore::formatHeading(0.0) == "360°");

    double mag_e = NavigationCore::trueToMagnetic(90.0, 12.0);
    assert(std::abs(mag_e - 78.0) < 0.001);
    assert(std::abs(NavigationCore::magneticToTrue(mag_e, 12.0) - 90.0) < 0.001);

    double mag_w = NavigationCore::trueToMagnetic(90.0, -7.0);
    assert(std::abs(mag_w - 97.0) < 0.001);
    assert(std::abs(NavigationCore::magneticToTrue(mag_w, -7.0) - 90.0) < 0.001);

    auto card = NavigationCore::getDefaultDeviationCard();
    assert(std::abs(NavigationCore::interpolateCompassDeviation(0.0, card) - (+1.0)) < 0.001);
    assert(std::abs(NavigationCore::interpolateCompassDeviation(30.0, card) - (-2.0)) < 0.001);
    assert(std::abs(NavigationCore::interpolateCompassDeviation(15.0, card) - (-0.5)) < 0.001);
    assert(std::abs(NavigationCore::interpolateCompassDeviation(345.0, card) - (-0.5)) < 0.001);

    // Offset custom deviation card wrap-around (15° -> 345° across 000°)
    std::vector<CompassDeviationEntry> offsetCard = {
        { 345.0, 341.0, -4.0 }, // Unsorted intentionally
        {  15.0,  19.0, +4.0 }
    };
    assert(std::abs(NavigationCore::interpolateCompassDeviation(0.0, offsetCard) - 0.0) < 0.001);

    // Zero deviation card option
    auto zeroRes = NavigationCore::solveWindTriangle(90.0, 150.0, 45.0, 30.0, 10.0, NavigationCore::getZeroDeviationCard());
    assert(std::abs(zeroRes.compass_deviation_deg - 0.0) < 0.001);
    assert(std::abs(zeroRes.compass_heading_deg - zeroRes.magnetic_heading_deg) < 0.001);

    auto tvmdc = NavigationCore::calculateTVMDC(90.0, 10.0);
    assert(std::abs(tvmdc.magnetic_heading_deg - 80.0) < 0.001);
    assert(std::abs(tvmdc.deviation_deg - (+1.0)) < 0.01);
    assert(std::abs(tvmdc.compass_heading_deg - 81.0) < 0.01);
    assert(tvmdc.steer_compass_str == "081°");

    std::cout << " -> Heading, Variation & TVMDC tests PASSED!\n" << std::endl;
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
    std::cout << "=== ALL VERIFICATION TESTS PASSED SUCCESSFULLY! ===" << std::endl;
    return 0;
}
