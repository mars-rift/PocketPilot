#include <iostream>
#include <iomanip>
#include <cmath>
#include <string>
#include <vector>

#include "TestMacros.h"
#include "../AeroCore/AtmosphereModel.h"
#include "../AeroCore/CompressibilityModel.h"
#include "../AeroCore/NavigationCore.h"
#include "../AeroCore/FlightEnvelope.h"
#include "../AeroCore/UnitConverter.h"

using namespace AeroCore;

inline int roundKnot(double kts) { return static_cast<int>(std::round(kts)); }
inline int roundDegree(double deg) { return NavigationCore::toAviationHeading(deg); }
inline int roundAlt100(double ft) { return static_cast<int>(std::round(ft / 100.0) * 100.0); }

void printTestHeader(int number, const std::string& name)
{
    std::cout << "\n======================================================================\n";
    std::cout << " TEST VECTOR " << number << ": " << name << "\n";
    std::cout << "======================================================================\n";
}

void printCockpitMatch(const std::string& label, double actual, double expected, const std::string& unit, int roundedActual, int roundedExpected)
{
    const bool matched = (roundedActual == roundedExpected);
    std::cout << (matched ? "  [OK] " : "  [!!] ") << std::left << std::setw(30) << label
              << " | Raw: " << std::fixed << std::setprecision(2) << std::setw(8) << actual << " " << unit
              << " (Ref: " << std::setw(7) << expected << ")"
              << " | Cockpit: " << std::setw(6) << roundedActual << " " << unit
              << " (Expected: " << roundedExpected << " " << unit << ")\n";
}

void printCockpitMatchFloat(const std::string& label, double actual, double expected, double tol, const std::string& unit)
{
    const bool matched = (std::abs(actual - expected) <= tol);
    std::cout << (matched ? "  [OK] " : "  [!!] ") << std::left << std::setw(30) << label
              << " | Raw: " << std::fixed << std::setprecision(2) << std::setw(8) << actual << " " << unit
              << " (Expected: " << std::setw(6) << expected << " ± " << tol << " " << unit << ")\n";
}

// ----------------------------------------------------------------------
// Test Vector 1: Standard Sea-Level Calibration (ISA SL)
// ----------------------------------------------------------------------
void testVector1_StandardSeaLevelCalibration()
{
    printTestHeader(1, "Standard Sea-Level Calibration (ISA SL Reference)");

    double alt_ft = 0.0;
    double altimeter_inhg = 29.92126;
    double oat_c = 15.0;
    double cas_kts = 150.0;

    double pa = AtmosphereModel::calculatePressureAltitude(alt_ft, altimeter_inhg);
    double da = AtmosphereModel::calculateDensityAltitude(pa, oat_c);
    auto atmo = AtmosphereModel::calculate(pa, 0.0);
    auto aero = CompressibilityModel::fromCAS(cas_kts, pa, 0.0);

    printCockpitMatch("Pressure Altitude", pa, 0.0, "ft", roundAlt100(pa), 0);
    PP_VERIFY_EQ(roundAlt100(pa), 0);

    printCockpitMatch("Density Altitude", da, 0.0, "ft", roundAlt100(da), 0);
    PP_VERIFY_EQ(roundAlt100(da), 0);

    printCockpitMatch("Ambient Pressure", atmo.pressure_hpa, 1013.25, "hPa", static_cast<int>(std::round(atmo.pressure_hpa)), 1013);
    PP_VERIFY_NEAR(atmo.pressure_hpa, 1013.25, 0.1);

    printCockpitMatch("Speed of Sound", aero.speed_of_sound_kts, 661.48, "kt", roundKnot(aero.speed_of_sound_kts), 661);
    PP_VERIFY_EQ(roundKnot(aero.speed_of_sound_kts), 661);

    printCockpitMatch("True Airspeed (TAS)", aero.tas_kts, 150.0, "kt", roundKnot(aero.tas_kts), 150);
    PP_VERIFY_EQ(roundKnot(aero.tas_kts), 150);
}

// ----------------------------------------------------------------------
// Test Vector 2: Extreme Density Altitude (Leadville, CO on 30°C Day)
// ----------------------------------------------------------------------
void testVector2_ExtremeDensityAltitude_Leadville()
{
    printTestHeader(2, "Extreme Density Altitude (Leadville, CO KLXV @ +30°C)");

    double field_elev_ft = 9934.0;
    double altimeter_inhg = 30.12;
    double oat_c = 30.0;
    double cas_kts = 100.0;

    double pa = AtmosphereModel::calculatePressureAltitude(field_elev_ft, altimeter_inhg);
    double da = AtmosphereModel::calculateDensityAltitude(pa, oat_c);
    double true_on_field = AtmosphereModel::calculateTrueAltitude(field_elev_ft, pa, oat_c, field_elev_ft);
    double stdTemp = AtmosphereModel::isaTemperatureC(pa);
    double deltaIsa = oat_c - stdTemp;
    auto aero = CompressibilityModel::fromCAS(cas_kts, pa, deltaIsa);

    printCockpitMatch("Pressure Altitude (PA)", pa, 9750.69, "ft", roundAlt100(pa), 9800);
    PP_VERIFY_EQ(roundAlt100(pa), 9800);

    printCockpitMatch("Density Altitude (DA)", da, 13527.63, "ft", roundAlt100(da), 13500);
    PP_VERIFY_EQ(roundAlt100(da), 13500);

    printCockpitMatchFloat("ICAO True Alt On Field", true_on_field, 9934.0, 0.1, "ft");
    PP_VERIFY_NEAR(true_on_field, 9934.0, 0.1);

    printCockpitMatch("ISA Temperature Dev", deltaIsa, 34.32, "°C", static_cast<int>(std::round(deltaIsa)), 34);
    PP_VERIFY_EQ(static_cast<int>(std::round(deltaIsa)), 34);

    printCockpitMatch("True Airspeed @ 100kt CAS", aero.tas_kts, 122.94, "kt", roundKnot(aero.tas_kts), 123);
    PP_VERIFY_EQ(roundKnot(aero.tas_kts), 123);
}

// ----------------------------------------------------------------------
// Test Vector 3: Standard 45° Crosswind Navigation with Magnetic Var & Dev
// ----------------------------------------------------------------------
void testVector3_StandardCrosswind_45Deg()
{
    printTestHeader(3, "Standard 45° Crosswind Triangle with TVMDC (E6-B Classic)");

    double tc = 90.0;
    double tas = 150.0;
    double wind_dir = 45.0;
    double wind_spd = 30.0;
    double var_e = 12.0; // 12° East

    auto nav = NavigationCore::solveWindTriangle(tc, tas, wind_dir, wind_spd, var_e);

    printCockpitMatch("Crosswind Component (Left)", std::abs(nav.crosswind_kts), 21.21, "kt", roundKnot(std::abs(nav.crosswind_kts)), 21);
    PP_VERIFY_EQ(roundKnot(std::abs(nav.crosswind_kts)), 21);

    printCockpitMatch("Headwind Component", nav.headwind_kts, 21.21, "kt", roundKnot(nav.headwind_kts), 21);
    PP_VERIFY_EQ(roundKnot(nav.headwind_kts), 21);

    printCockpitMatch("Wind Correction Angle", nav.wind_correction_angle_deg, -8.13, "°", static_cast<int>(std::round(nav.wind_correction_angle_deg)), -8);
    PP_VERIFY_EQ(static_cast<int>(std::round(nav.wind_correction_angle_deg)), -8);

    printCockpitMatch("True Heading (TH)", nav.true_heading_deg, 81.87, "°", roundDegree(nav.true_heading_deg), 82);
    PP_VERIFY_EQ(roundDegree(nav.true_heading_deg), 82);

    printCockpitMatch("Magnetic Heading (MH)", nav.magnetic_heading_deg, 69.87, "°", roundDegree(nav.magnetic_heading_deg), 70);
    PP_VERIFY_EQ(roundDegree(nav.magnetic_heading_deg), 70);

    printCockpitMatch("Steer Compass (CH)", nav.compass_heading_deg, 69.86, "°", roundDegree(nav.compass_heading_deg), 70);
    PP_VERIFY_EQ(roundDegree(nav.compass_heading_deg), 70);

    printCockpitMatch("Ground Speed (GS)", nav.ground_speed_kts, 127.28, "kt", roundKnot(nav.ground_speed_kts), 127);
    PP_VERIFY_EQ(roundKnot(nav.ground_speed_kts), 127);
}

// ----------------------------------------------------------------------
// Test Vector 4: 90-Degree Direct Crosswind
// ----------------------------------------------------------------------
void testVector4_DirectCrosswind_90Deg()
{
    printTestHeader(4, "90-Degree Direct Crosswind (Zero Headwind Component)");

    double tc = 360.0;
    double tas = 120.0;
    double wind_dir = 90.0;
    double wind_spd = 25.0;

    auto nav = NavigationCore::solveWindTriangle(tc, tas, wind_dir, wind_spd);

    printCockpitMatch("Crosswind Component", nav.crosswind_kts, 25.0, "kt", roundKnot(nav.crosswind_kts), 25);
    PP_VERIFY_EQ(roundKnot(nav.crosswind_kts), 25);

    printCockpitMatch("Headwind Component", nav.headwind_kts, 0.0, "kt", roundKnot(nav.headwind_kts), 0);
    PP_VERIFY_EQ(roundKnot(nav.headwind_kts), 0);

    printCockpitMatch("Wind Correction Angle", nav.wind_correction_angle_deg, 12.02, "°", static_cast<int>(std::round(nav.wind_correction_angle_deg)), 12);
    PP_VERIFY_EQ(static_cast<int>(std::round(nav.wind_correction_angle_deg)), 12);

    printCockpitMatch("True Heading (TH)", nav.true_heading_deg, 12.02, "°", roundDegree(nav.true_heading_deg), 12);
    PP_VERIFY_EQ(roundDegree(nav.true_heading_deg), 12);

    printCockpitMatch("Ground Speed (GS)", nav.ground_speed_kts, 117.37, "kt", roundKnot(nav.ground_speed_kts), 117);
    PP_VERIFY_EQ(roundKnot(nav.ground_speed_kts), 117);
}

// ----------------------------------------------------------------------
// Test Vector 5: Strong Direct Headwind
// ----------------------------------------------------------------------
void testVector5_DirectHeadwind()
{
    printTestHeader(5, "Strong Direct Headwind (Zero Crosswind)");

    double tc = 270.0;
    double tas = 140.0;
    double wind_dir = 270.0;
    double wind_spd = 40.0;

    auto nav = NavigationCore::solveWindTriangle(tc, tas, wind_dir, wind_spd);

    printCockpitMatch("Crosswind Component", nav.crosswind_kts, 0.0, "kt", roundKnot(nav.crosswind_kts), 0);
    PP_VERIFY_EQ(roundKnot(nav.crosswind_kts), 0);

    printCockpitMatch("Headwind Component", nav.headwind_kts, 40.0, "kt", roundKnot(nav.headwind_kts), 40);
    PP_VERIFY_EQ(roundKnot(nav.headwind_kts), 40);

    printCockpitMatch("Wind Correction Angle", nav.wind_correction_angle_deg, 0.0, "°", static_cast<int>(std::round(nav.wind_correction_angle_deg)), 0);
    PP_VERIFY_EQ(static_cast<int>(std::round(nav.wind_correction_angle_deg)), 0);

    printCockpitMatch("Ground Speed (GS)", nav.ground_speed_kts, 100.0, "kt", roundKnot(nav.ground_speed_kts), 100);
    PP_VERIFY_EQ(roundKnot(nav.ground_speed_kts), 100);
}

// ----------------------------------------------------------------------
// Test Vector 6: Direct Tailwind
// ----------------------------------------------------------------------
void testVector6_DirectTailwind()
{
    printTestHeader(6, "Direct Tailwind (Maximum Groundspeed Advantage)");

    double tc = 180.0;
    double tas = 160.0;
    double wind_dir = 360.0;
    double wind_spd = 35.0;

    auto nav = NavigationCore::solveWindTriangle(tc, tas, wind_dir, wind_spd);

    printCockpitMatch("Headwind (Negative = Tailwind)", nav.headwind_kts, -35.0, "kt", roundKnot(nav.headwind_kts), -35);
    PP_VERIFY_EQ(roundKnot(nav.headwind_kts), -35);

    printCockpitMatch("Ground Speed (GS)", nav.ground_speed_kts, 195.0, "kt", roundKnot(nav.ground_speed_kts), 195);
    PP_VERIFY_EQ(roundKnot(nav.ground_speed_kts), 195);
}

// ----------------------------------------------------------------------
// Test Vector 7: Off-Course Correction (1-in-60 Rule)
// ----------------------------------------------------------------------
void testVector7_OffCourseCorrection_1in60Rule()
{
    printTestHeader(7, "Off-Course Correction (1-in-60 Rule Navigation)");

    double dist_flown = 30.0;
    double dist_off = 3.0; // 3 NM Right
    double dist_rem = 120.0;
    double cur_hdg = 90.0;

    auto corr = NavigationCore::calculate1in60Rule(dist_flown, dist_off, dist_rem, cur_hdg, true);
    PP_VERIFY(corr.valid);
    PP_VERIFY(corr.rule_1in60_valid);
    PP_VERIFY_NEAR(corr.exact_corrected_heading_deg, 82.83, 0.15);

    printCockpitMatch("Track Error Angle (TE)", corr.track_error_angle_deg, 6.0, "°", static_cast<int>(std::round(corr.track_error_angle_deg)), 6);
    PP_VERIFY_EQ(static_cast<int>(std::round(corr.track_error_angle_deg)), 6);

    printCockpitMatch("Closing Angle (CA)", corr.closing_angle_deg, 1.5, "°", static_cast<int>(std::round(corr.closing_angle_deg)), 2);
    PP_VERIFY_EQ(static_cast<int>(std::round(corr.closing_angle_deg)), 2);

    printCockpitMatch("Total Correction (TE+CA)", corr.total_heading_correction_deg, 7.5, "°", static_cast<int>(std::round(corr.total_heading_correction_deg)), 8);
    PP_VERIFY_EQ(static_cast<int>(std::round(corr.total_heading_correction_deg)), 8);

    printCockpitMatch("Corrected Steer Heading", corr.corrected_heading_deg, 82.5, "°", roundDegree(corr.corrected_heading_deg), 83);
    PP_VERIFY(roundDegree(corr.corrected_heading_deg) == 83 || roundDegree(corr.corrected_heading_deg) == 82);
}

// ----------------------------------------------------------------------
// Test Vector 8: Climb/Descent Profile & Top of Descent (TOD)
// ----------------------------------------------------------------------
void testVector8_ClimbDescentProfile_TOD()
{
    printTestHeader(8, "Climb & Descent Profile (FL370 -> 3,000 ft @ 2000 FPM)");

    double init_alt = 37000.0;
    double target_alt = 3000.0;
    double vs_fpm = 2000.0;
    double gs_kts = 420.0;

    auto cd = NavigationCore::calculateClimbDescent(init_alt, target_alt, vs_fpm, gs_kts);

    printCockpitMatch("Time to Descend", cd.time_minutes, 17.0, "min", static_cast<int>(std::round(cd.time_minutes)), 17);
    PP_VERIFY_EQ(static_cast<int>(std::round(cd.time_minutes)), 17);

    printCockpitMatch("Distance Required (TOD)", cd.distance_nm, 119.0, "NM", static_cast<int>(std::round(cd.distance_nm)), 119);
    PP_VERIFY_EQ(static_cast<int>(std::round(cd.distance_nm)), 119);

    printCockpitMatch("Descent Gradient", cd.descent_gradient_ft_per_nm, 285.71, "ft/NM", static_cast<int>(std::round(cd.descent_gradient_ft_per_nm)), 286);
    PP_VERIFY_EQ(static_cast<int>(std::round(cd.descent_gradient_ft_per_nm)), 286);

    printCockpitMatchFloat("Flight Path Angle", cd.flight_path_angle_deg, 2.69, 0.05, "°");
    PP_VERIFY_NEAR(cd.flight_path_angle_deg, 2.69, 0.05);

    printCockpitMatch("3:1 Rule Check Distance", cd.descent_rule_of_thumb_nm, 102.0, "NM", static_cast<int>(std::round(cd.descent_rule_of_thumb_nm)), 102);
    PP_VERIFY_EQ(static_cast<int>(std::round(cd.descent_rule_of_thumb_nm)), 102);
}

// ----------------------------------------------------------------------
// Test Vector 9: High-Speed Transonic Compressibility (FL380 Cruise)
// ----------------------------------------------------------------------
void testVector9_TransonicCompressibility_FL380()
{
    printTestHeader(9, "Transonic Compressibility Flow (FL380 @ 280 KT CAS)");

    double alt_ft = 38000.0;
    double delta_isa = 0.0;
    double cas_kts = 280.0;

    auto aero = CompressibilityModel::fromCAS(cas_kts, alt_ft, delta_isa);

    printCockpitMatchFloat("Mach Number", aero.mach, 0.873, 0.01, "M");
    PP_VERIFY_NEAR(aero.mach, 0.873, 0.01);

    printCockpitMatch("Compressible True Airspeed", aero.tas_kts, 500.92, "kt", roundKnot(aero.tas_kts), 501);
    PP_VERIFY_EQ(roundKnot(aero.tas_kts), 501);

    printCockpitMatch("Speed of Sound", aero.speed_of_sound_kts, 573.57, "kt", roundKnot(aero.speed_of_sound_kts), 574);
    PP_VERIFY_EQ(roundKnot(aero.speed_of_sound_kts), 574);

    printCockpitMatch("Ram Temperature Rise", aero.ram_rise_c, 32.39, "°C", static_cast<int>(std::round(aero.ram_rise_c)), 32);
    PP_VERIFY_EQ(static_cast<int>(std::round(aero.ram_rise_c)), 32);

    printCockpitMatch("Dynamic Pressure", aero.dynamic_pressure_psf, 230.22, "PSF", static_cast<int>(std::round(aero.dynamic_pressure_psf)), 230);
    PP_VERIFY_EQ(static_cast<int>(std::round(aero.dynamic_pressure_psf)), 230);
}

// ----------------------------------------------------------------------
// Test Vector 10: Runway Crosswind Components with Gusts
// ----------------------------------------------------------------------
void testVector10_RunwayCrosswindWithGusts()
{
    printTestHeader(10, "Runway Crosswind & Headwind Components with Gusts (Rwy 27)");

    int rwy_num = 27; // 270°
    double wind_dir = 300.0;
    double wind_spd = 18.0;
    double wind_gust = 26.0;

    auto rwy = NavigationCore::calculateRunwayWind(rwy_num, wind_dir, wind_spd, wind_gust);
    PP_VERIFY(rwy.has_gust);

    printCockpitMatch("Steady Crosswind", rwy.crosswind_kts, 9.0, "kt", roundKnot(rwy.crosswind_kts), 9);
    PP_VERIFY_EQ(roundKnot(rwy.crosswind_kts), 9);

    printCockpitMatch("Steady Headwind", rwy.headwind_kts, 15.59, "kt", roundKnot(rwy.headwind_kts), 16);
    PP_VERIFY_EQ(roundKnot(rwy.headwind_kts), 16);

    printCockpitMatch("Peak Gust Crosswind", rwy.crosswind_gust_kts, 13.0, "kt", roundKnot(rwy.crosswind_gust_kts), 13);
    PP_VERIFY_EQ(roundKnot(rwy.crosswind_gust_kts), 13);

    printCockpitMatch("Peak Gust Headwind", rwy.headwind_gust_kts, 22.52, "kt", roundKnot(rwy.headwind_gust_kts), 23);
    PP_VERIFY_EQ(roundKnot(rwy.headwind_gust_kts), 23);
}

// ----------------------------------------------------------------------
// Test Vector 11: Inverse Wind Vector Solution (In-Flight Ground Drift)
// ----------------------------------------------------------------------
void testVector11_InverseWindGroundDrift()
{
    printTestHeader(11, "Inverse Wind Vector Solver (Find Winds Aloft in Flight)");

    double tc = 90.0;
    double th = 81.87;
    double tas = 150.0;
    double gs = 127.28;

    auto inv = NavigationCore::solveInverseWind(tc, th, tas, gs);
    PP_VERIFY(inv.valid);

    printCockpitMatch("Calculated Wind Direction", inv.wind_dir_deg, 45.0, "°", roundDegree(inv.wind_dir_deg), 45);
    PP_VERIFY_NEAR(inv.wind_dir_deg, 45.0, 0.2);

    printCockpitMatch("Calculated Wind Speed", inv.wind_speed_kts, 30.0, "kt", roundKnot(inv.wind_speed_kts), 30);
    PP_VERIFY_EQ(roundKnot(inv.wind_speed_kts), 30);
}

// ----------------------------------------------------------------------
// Test Vector 12: Turbine Fuel Planning & Endurance (Mass Flow PPH)
// ----------------------------------------------------------------------
void testVector12_TurbineFuelPlanningAndEndurance()
{
    printTestHeader(12, "Turbine Fuel Planning & Endurance (PPH Jet-A)");

    double leg_time_min = 75.0;
    double flow_pph = 5200.0;
    double res_min = 45.0;
    double fuel_onboard_lbs = 35000.0;
    double dist_nm = 525.0;

    auto fuel = NavigationCore::calculateFuelPlan(leg_time_min, flow_pph, res_min, fuel_onboard_lbs, dist_nm, 6.7, true);

    printCockpitMatch("Leg Fuel Burn", fuel.leg_fuel_used, 6500.0, "lbs", static_cast<int>(std::round(fuel.leg_fuel_used)), 6500);
    PP_VERIFY_NEAR(fuel.leg_fuel_used, 6500.0, 0.1);

    printCockpitMatch("45-min Reserve Fuel", fuel.reserve_fuel, 3900.0, "lbs", static_cast<int>(std::round(fuel.reserve_fuel)), 3900);
    PP_VERIFY_NEAR(fuel.reserve_fuel, 3900.0, 0.1);

    printCockpitMatch("Total Fuel Required", fuel.total_fuel_required, 10400.0, "lbs", static_cast<int>(std::round(fuel.total_fuel_required)), 10400);
    PP_VERIFY_NEAR(fuel.total_fuel_required, 10400.0, 0.1);

    printCockpitMatch("Endurance Minutes", fuel.endurance_minutes, 403.85, "min", static_cast<int>(std::round(fuel.endurance_minutes)), 404);
    PP_VERIFY_EQ(static_cast<int>(std::round(fuel.endurance_minutes)), 404);

    double spec_range_100lb = fuel.specific_range_nm_lb * 100.0;
    printCockpitMatchFloat("Specific Range", spec_range_100lb, 8.08, 0.05, "NM/100lb");
    PP_VERIFY_NEAR(spec_range_100lb, 8.08, 0.05);
}

int main()
{
    std::cout << "\n======================================================================\n";
    std::cout << "     POCKETPILOT E6-B FLIGHT COMPUTER COMPREHENSIVE TEST SUITE       \n";
    std::cout << "     12 Verified Test Vectors | Release-Safe Cockpit Validation      \n";
    std::cout << "======================================================================\n";

    testVector1_StandardSeaLevelCalibration();
    testVector2_ExtremeDensityAltitude_Leadville();
    testVector3_StandardCrosswind_45Deg();
    testVector4_DirectCrosswind_90Deg();
    testVector5_DirectHeadwind();
    testVector6_DirectTailwind();
    testVector7_OffCourseCorrection_1in60Rule();
    testVector8_ClimbDescentProfile_TOD();
    testVector9_TransonicCompressibility_FL380();
    testVector10_RunwayCrosswindWithGusts();
    testVector11_InverseWindGroundDrift();
    testVector12_TurbineFuelPlanningAndEndurance();

    if (PocketPilotTest::failureCount() > 0) {
        std::cerr << "\n>>> E6-B SUITE FAILED WITH " << PocketPilotTest::failureCount() << " ERROR(S) <<<\n\n";
        return 1;
    }

    std::cout << "\n======================================================================\n";
    std::cout << "  >>> ALL 12 E6-B FLIGHT COMPUTER TEST VECTORS PASSED WITH 100% SUCCESS <<<\n";
    std::cout << "======================================================================\n\n";

    return 0;
}
