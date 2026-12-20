#pragma once

#include <string>
#include <vector>

namespace AeroCore {

struct CompassDeviationEntry {
    double for_magnetic_deg = 0.0;  // Magnetic Heading reference (e.g. 0, 30, 60...)
    double steer_compass_deg = 0.0; // Compass Heading to steer (e.g. 1, 28, 59...)
    double deviation_deg = 0.0;     // Steer - For (e.g. +1, -2, -1...)
};

struct TVMDCResult {
    double true_heading_deg = 0.0;
    double variation_deg = 0.0;     // Positive = East (+E), Negative = West (-W)
    double magnetic_heading_deg = 0.0;
    double deviation_deg = 0.0;     // Interpolated compass deviation
    double compass_heading_deg = 0.0;
    std::string variation_str;      // e.g. "12.5° E" or "7.0° W"
    std::string deviation_str;      // e.g. "+1.2°" or "-0.8°"
    std::string steer_compass_str;  // e.g. "082°"
};

struct WindTriangleResult {
    double true_course_deg = 0.0;
    double true_heading_deg = 0.0;
    double magnetic_variation_deg = 0.0;
    double magnetic_heading_deg = 0.0;
    double compass_deviation_deg = 0.0;
    double compass_heading_deg = 0.0;
    double wind_correction_angle_deg = 0.0;
    double ground_speed_kts = 0.0;
    double true_airspeed_kts = 0.0;
    double wind_dir_deg = 0.0;
    double wind_speed_kts = 0.0;
    double crosswind_kts = 0.0;      // Positive = right crosswind, negative = left crosswind
    double headwind_kts = 0.0;       // Positive = headwind, negative = tailwind
    bool valid = false;
    std::string error_message;
};

struct InverseWindResult {
    double wind_dir_deg = 0.0;
    double wind_speed_kts = 0.0;
    double crosswind_kts = 0.0;
    double headwind_kts = 0.0;
    bool valid = false;
};

struct TimeSpeedDistResult {
    double distance_nm = 0.0;
    double ground_speed_kts = 0.0;
    double time_minutes = 0.0;
    double time_hours = 0.0;
};

struct FuelPlanResult {
    double leg_time_minutes = 0.0;
    double fuel_flow_rate_gph = 0.0; // Fuel flow rate in active units (GPH or PPH)
    double leg_fuel_used = 0.0;
    double reserve_time_minutes = 0.0;
    double reserve_fuel = 0.0;
    double total_fuel_required = 0.0;
    double total_fuel_onboard = 0.0;
    double remaining_fuel = 0.0;
    double endurance_minutes = 0.0;
    double specific_range_nm_gal = 0.0;
    double specific_range_nm_lb = 0.0;
    double max_range_nm = 0.0;       // Total zero-reserve range based on current GS/FF
    double safe_range_nm = 0.0;      // Range including required reserve
    bool is_fuel_sufficient = true;  // Remaining fuel at destination >= 0
    bool is_reserve_violated = false;// Remaining fuel at destination < reserve_fuel
};

struct ClimbDescentResult {
    double initial_alt_ft = 0.0;
    double target_alt_ft = 0.0;
    double altitude_change_ft = 0.0;
    double vertical_speed_fpm = 0.0;
    double ground_speed_kts = 0.0;
    double time_minutes = 0.0;
    double distance_nm = 0.0;
    double descent_gradient_ft_per_nm = 0.0;
    double gradient_percent = 0.0;
    double flight_path_angle_deg = 0.0;
    double descent_rule_of_thumb_nm = 0.0; // 3:1 rule (descents only; 0 for climbs/level)
    double target_3deg_fpm = 0.0;          // Required VS for a standard 3.0° path
    bool is_climb = false;
    bool is_level = false;
};

struct RunwayWindResult {
    int runway_number = 0;          // e.g., 27 for Runway 27
    double runway_heading_deg = 0.0;// e.g., 270°
    double wind_dir_deg = 0.0;
    double wind_speed_kts = 0.0;
    double wind_gust_kts = 0.0;
    double crosswind_kts = 0.0;
    double crosswind_gust_kts = 0.0;
    double headwind_kts = 0.0;
    double headwind_gust_kts = 0.0;
    bool is_left_crosswind = false;
    bool is_tailwind = false;
};

enum class HoldingEntryType {
    Direct = 3,
    Teardrop = 2,
    Parallel = 1
};

struct HoldingPatternResult {
    double inbound_course_deg = 0.0;
    double aircraft_heading_deg = 0.0;
    bool is_standard_right = true;
    HoldingEntryType entry_type = HoldingEntryType::Direct;
    std::string entry_name;
    std::string entry_description;
    double outbound_heading_deg = 0.0;
    double teardrop_heading_deg = 0.0;
};

struct OffCourseCorrectionResult {
    double distance_flown_nm = 0.0;
    double distance_off_course_nm = 0.0;
    double distance_remaining_nm = 0.0;
    bool is_right_of_course = false;
    double track_error_angle_deg = 0.0;        // Angle to parallel planned track: (dist_off / dist_flown) * 60
    double closing_angle_deg = 0.0;            // Angle to intercept fix: (dist_off / dist_remaining) * 60
    double total_heading_correction_deg = 0.0; // Total correction: Track Error + Closing Angle
    double corrected_heading_deg = 0.0;        // Corrected heading to fly directly to waypoint
    bool valid = false;
};

class NavigationCore {
public:
    // Solve standard forward wind triangle with optional Magnetic Variation & Deviation
    static WindTriangleResult solveWindTriangle(double true_course_deg, double tas_kts, double wind_dir_deg, double wind_speed_kts, double variation_deg = 0.0, const std::vector<CompassDeviationEntry>& dev_card = {});

    // Solve inverse wind triangle (find wind given course, heading, TAS, and GS)
    static InverseWindResult solveInverseWind(double true_course_deg, double true_heading_deg, double tas_kts, double ground_speed_kts);

    // 1-in-60 rule off-course correction
    static OffCourseCorrectionResult calculate1in60Rule(double distance_flown_nm, double distance_off_course_nm, double distance_remaining_nm, double current_heading_deg, bool is_right_of_course);

    // Magnetic Variation (East is Least / subtract East, West is Best / add West)
    // variation_deg: positive for East (+E), negative for West (-W)
    static double trueToMagnetic(double true_deg, double variation_deg);
    static double magneticToTrue(double mag_deg, double variation_deg);

    // Compass Deviation Card & Interpolation (TVMDC)
    static std::vector<CompassDeviationEntry> getDefaultDeviationCard();
    static std::vector<CompassDeviationEntry> getZeroDeviationCard();
    static double interpolateCompassDeviation(double magnetic_heading_deg, const std::vector<CompassDeviationEntry>& card = {});
    static TVMDCResult calculateTVMDC(double true_heading_deg, double variation_deg = 0.0, const std::vector<CompassDeviationEntry>& card = {});

    // Time, speed, distance calculations
    static TimeSpeedDistResult calculateETE(double distance_nm, double ground_speed_kts);
    static TimeSpeedDistResult calculateDistance(double ground_speed_kts, double time_minutes);
    static TimeSpeedDistResult calculateRequiredGS(double distance_nm, double time_minutes);

    // Fuel calculations
    static FuelPlanResult calculateFuelPlan(double leg_time_minutes, double fuel_flow_rate, double reserve_minutes, double total_fuel_onboard, double distance_nm, double fuel_density_lb_per_gal = 6.0, bool is_pph = false);

    // Climb and descent calculations
    static ClimbDescentResult calculateClimbDescent(double initial_alt_ft, double target_alt_ft, double vertical_speed_fpm, double ground_speed_kts);

    // Runway crosswind and headwind components
    static RunwayWindResult calculateRunwayWind(int runway_number, double wind_dir_deg, double wind_speed_kts, double wind_gust_kts = 0.0);

    // Holding pattern entry calculation (ICAO Doc 8168 / FAA AIM 5-3-8)
    static HoldingPatternResult calculateHoldingEntry(double inbound_course_deg, double aircraft_heading_deg, bool is_standard_right = true);

    // Helper: Normalize degree angle into [0, 360) with O(1) fmod
    static double normalizeHeading(double deg);

    // Helper: Convert to cockpit aviation heading integer in [1, 360] (0 -> 360)
    static int toAviationHeading(double deg);

    // Helper: Format heading into 3-digit aviation string e.g. "090°", "360°"
    static std::string formatHeading(double deg);

    // Helper: Format minutes into readable HHh MMm or MMm SSs string
    static std::string formatTime(double minutes);
};

} // namespace AeroCore
