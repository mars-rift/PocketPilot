#include "NavigationCore.h"
#include "UnitConverter.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace AeroCore {

namespace {

double shortestAngleDeltaDeg(double from_deg, double to_deg)
{
    double diff = NavigationCore::normalizeHeading(to_deg) - NavigationCore::normalizeHeading(from_deg);
    while (diff <= -180.0) diff += 360.0;
    while (diff > 180.0) diff -= 360.0;
    return diff;
}

} // namespace

double NavigationCore::normalizeHeading(double deg)
{
    if (!std::isfinite(deg)) return 0.0;
    double res = std::fmod(deg, 360.0);
    if (res < 0.0) res += 360.0;
    if (res >= 360.0) res -= 360.0;
    if (res == 0.0) res = 0.0; // Eliminate -0.0
    return res;
}

int NavigationCore::toAviationHeading(double deg)
{
    int hdg = static_cast<int>(std::round(normalizeHeading(deg)));
    return (hdg == 0 || hdg == 360) ? 360 : hdg;
}

std::string NavigationCore::formatHeading(double deg)
{
    int hdg = toAviationHeading(deg);
    std::ostringstream oss;
    oss << std::setw(3) << std::setfill('0') << hdg << "°";
    return oss.str();
}

std::string NavigationCore::formatVariation(double variation_deg)
{
    if (!std::isfinite(variation_deg) || std::abs(variation_deg) < 0.05) {
        return "0.0°";
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << std::abs(variation_deg) << "° " << (variation_deg > 0.0 ? "E" : "W");
    return oss.str();
}

std::string NavigationCore::formatDeviation(double deviation_deg)
{
    if (!std::isfinite(deviation_deg) || std::abs(deviation_deg) < 0.05) {
        return "0.0°";
    }
    // deviation_deg = Steer (CH) - For (MH):
    // Positive steer delta means adding to MH -> West deviation ("West is Best")
    // Negative steer delta means subtracting from MH -> East deviation ("East is Least")
    std::ostringstream oss;
    oss << (deviation_deg > 0.0 ? "+" : "-")
        << std::fixed << std::setprecision(1) << std::abs(deviation_deg) << "° ("
        << std::fixed << std::setprecision(1) << std::abs(deviation_deg) << "° "
        << (deviation_deg > 0.0 ? "W" : "E") << ")";
    return oss.str();
}

double NavigationCore::trueToMagnetic(double true_deg, double variation_deg)
{
    if (!std::isfinite(variation_deg)) variation_deg = 0.0;
    // East is Least (-), West is Best (+)
    // variation_deg: +E (East), -W (West)
    return normalizeHeading(true_deg - variation_deg);
}

double NavigationCore::magneticToTrue(double mag_deg, double variation_deg)
{
    if (!std::isfinite(variation_deg)) variation_deg = 0.0;
    return normalizeHeading(mag_deg + variation_deg);
}

std::vector<CompassDeviationEntry> NavigationCore::getDefaultDeviationCard()
{
    return {
        {   0.0,   1.0,  +1.0 },
        {  30.0,  28.0,  -2.0 },
        {  60.0,  59.0,  -1.0 },
        {  90.0,  92.0,  +2.0 },
        { 120.0, 121.0,  +1.0 },
        { 150.0, 149.0,  -1.0 },
        { 180.0, 179.0,  -1.0 },
        { 210.0, 212.0,  +2.0 },
        { 240.0, 242.0,  +2.0 },
        { 270.0, 271.0,  +1.0 },
        { 300.0, 299.0,  -1.0 },
        { 330.0, 328.0,  -2.0 }
    };
}

std::vector<CompassDeviationEntry> NavigationCore::getZeroDeviationCard()
{
    return { { 0.0, 0.0, 0.0 } };
}

double NavigationCore::interpolateCompassDeviation(double magnetic_heading_deg, const std::vector<CompassDeviationEntry>& card)
{
    std::vector<CompassDeviationEntry> sorted_custom;
    const std::vector<CompassDeviationEntry>* table_ptr = nullptr;
    const std::vector<CompassDeviationEntry> default_card = getDefaultDeviationCard();

    if (card.empty()) {
        table_ptr = &default_card;
    } else {
        sorted_custom = card;
        for (auto& e : sorted_custom) {
            e.for_magnetic_deg = normalizeHeading(e.for_magnetic_deg);
            const double implied_delta = shortestAngleDeltaDeg(e.for_magnetic_deg, e.steer_compass_deg);
            // If caller supplied (for, steer) and left deviation_deg unset at 0.0, infer steer - for automatically
            if (std::abs(e.deviation_deg) < 1e-9 && std::abs(implied_delta) > 1e-6) {
                e.deviation_deg = implied_delta;
            }
        }
        std::sort(sorted_custom.begin(), sorted_custom.end(), [](const CompassDeviationEntry& a, const CompassDeviationEntry& b) {
            return a.for_magnetic_deg < b.for_magnetic_deg;
        });
        table_ptr = &sorted_custom;
    }

    const auto& table = *table_ptr;
    if (table.empty()) return 0.0;
    if (table.size() == 1) return table[0].deviation_deg;

    const double mh = normalizeHeading(magnetic_heading_deg);

    // Boundary wrap between last entry and first entry across 360°/000°
    if (mh >= table.back().for_magnetic_deg) {
        const double span = (360.0 - table.back().for_magnetic_deg) + table.front().for_magnetic_deg;
        if (span <= 0.0) return table.back().deviation_deg;
        const double t = (mh - table.back().for_magnetic_deg) / span;
        return table.back().deviation_deg + t * (table.front().deviation_deg - table.back().deviation_deg);
    }

    if (mh < table.front().for_magnetic_deg) {
        const double span = (360.0 - table.back().for_magnetic_deg) + table.front().for_magnetic_deg;
        if (span <= 0.0) return table.front().deviation_deg;
        const double t = (mh + (360.0 - table.back().for_magnetic_deg)) / span;
        return table.back().deviation_deg + t * (table.front().deviation_deg - table.back().deviation_deg);
    }

    for (size_t i = 0; i + 1 < table.size(); ++i) {
        if (mh >= table[i].for_magnetic_deg && mh <= table[i + 1].for_magnetic_deg) {
            const double span = table[i + 1].for_magnetic_deg - table[i].for_magnetic_deg;
            if (span <= 0.0) return table[i].deviation_deg;
            const double t = (mh - table[i].for_magnetic_deg) / span;
            return table[i].deviation_deg + t * (table[i + 1].deviation_deg - table[i].deviation_deg);
        }
    }

    return table.back().deviation_deg;
}

TVMDCResult NavigationCore::calculateTVMDC(double true_heading_deg, double variation_deg, const std::vector<CompassDeviationEntry>& card)
{
    if (!std::isfinite(variation_deg)) variation_deg = 0.0;

    TVMDCResult res;
    res.true_heading_deg = normalizeHeading(true_heading_deg);
    res.variation_deg = variation_deg;
    res.magnetic_heading_deg = trueToMagnetic(res.true_heading_deg, variation_deg);
    res.deviation_deg = interpolateCompassDeviation(res.magnetic_heading_deg, card);
    res.compass_heading_deg = normalizeHeading(res.magnetic_heading_deg + res.deviation_deg);
    res.variation_str = formatVariation(variation_deg);
    res.deviation_str = formatDeviation(res.deviation_deg);
    res.steer_compass_str = formatHeading(res.compass_heading_deg);
    return res;
}

WindTriangleResult NavigationCore::solveWindTriangle(
    double true_course_deg,
    double tas_kts,
    double wind_dir_deg,
    double wind_speed_kts,
    double variation_deg,
    const std::vector<CompassDeviationEntry>& dev_card)
{
    WindTriangleResult result;
    result.true_course_deg = normalizeHeading(true_course_deg);
    result.true_airspeed_kts = tas_kts;
    result.wind_dir_deg = normalizeHeading(wind_dir_deg);
    result.wind_speed_kts = wind_speed_kts;
    result.magnetic_variation_deg = std::isfinite(variation_deg) ? variation_deg : 0.0;
    result.variation_str = formatVariation(result.magnetic_variation_deg);

    if (!std::isfinite(true_course_deg) || !std::isfinite(tas_kts) ||
        !std::isfinite(wind_dir_deg) || !std::isfinite(wind_speed_kts)) {
        result.valid = false;
        result.error_message = "Invalid non-finite wind triangle input";
        return result;
    }

    if (tas_kts <= 0.0) {
        result.valid = false;
        result.error_message = "TAS must be greater than 0";
        return result;
    }

    if (wind_speed_kts < 0.0) {
        result.valid = false;
        result.error_message = "Wind speed cannot be negative";
        return result;
    }

    // Wind angle relative to course: wind blowing FROM wind_dir
    const double wind_angle_rad = (result.wind_dir_deg - result.true_course_deg) * DEG2RAD;

    // Crosswind component (from right if positive, left if negative)
    const double xw = wind_speed_kts * std::sin(wind_angle_rad);
    // Headwind component (headwind if positive, tailwind if negative)
    const double hw = wind_speed_kts * std::cos(wind_angle_rad);

    result.crosswind_kts = xw;
    result.headwind_kts = hw;

    // Check if crosswind exceeds aircraft airspeed (cannot track desired course)
    const double sin_wca = xw / tas_kts;
    if (std::abs(sin_wca) > 1.0) {
        result.valid = false;
        result.error_message = "Crosswind exceeds aircraft TAS — cannot maintain course";
        return result;
    }

    const double wca_rad = std::asin(sin_wca);
    const double wca_deg = wca_rad * RAD2DEG;
    result.wind_correction_angle_deg = wca_deg;

    // True Heading = True Course + WCA
    result.true_heading_deg = normalizeHeading(result.true_course_deg + wca_deg);

    // Compute TVMDC (True -> Magnetic -> Compass)
    const auto tvmdc = calculateTVMDC(result.true_heading_deg, result.magnetic_variation_deg, dev_card);
    result.magnetic_heading_deg = tvmdc.magnetic_heading_deg;
    result.compass_deviation_deg = tvmdc.deviation_deg;
    result.compass_heading_deg = tvmdc.compass_heading_deg;
    result.variation_str = tvmdc.variation_str;
    result.deviation_str = tvmdc.deviation_str;

    // Ground Speed = TAS * cos(WCA) - HW
    const double gs = tas_kts * std::cos(wca_rad) - hw;
    if (gs <= 0.0) {
        result.valid = false;
        result.error_message = "Headwind equals or exceeds forward TAS component (zero/negative GS)";
        result.ground_speed_kts = 0.0;
        return result;
    }

    result.ground_speed_kts = gs;
    result.valid = true;
    result.error_message = "";
    return result;
}

InverseWindResult NavigationCore::solveInverseWind(double true_course_deg, double true_heading_deg, double tas_kts, double ground_speed_kts)
{
    InverseWindResult result;
    result.valid = false;

    if (!std::isfinite(true_course_deg) || !std::isfinite(true_heading_deg) ||
        !std::isfinite(tas_kts) || !std::isfinite(ground_speed_kts)) {
        return result;
    }

    if (tas_kts <= 0.0 || ground_speed_kts < 0.0) {
        return result;
    }

    const double tc_rad = normalizeHeading(true_course_deg) * DEG2RAD;
    const double th_rad = normalizeHeading(true_heading_deg) * DEG2RAD;

    // Aircraft air vector: V_a = (TAS * sin(TH), TAS * cos(TH))
    const double v_ax = tas_kts * std::sin(th_rad);
    const double v_ay = tas_kts * std::cos(th_rad);

    // Aircraft ground track vector: V_g = (GS * sin(TC), GS * cos(TC))
    const double v_gx = ground_speed_kts * std::sin(tc_rad);
    const double v_gy = ground_speed_kts * std::cos(tc_rad);

    // Wind vector (blowing TO): V_w = V_g - V_a
    const double v_wx = v_gx - v_ax;
    const double v_wy = v_gy - v_ay;

    const double wind_speed = std::hypot(v_wx, v_wy);
    result.wind_speed_kts = wind_speed;

    if (wind_speed < 0.01) {
        result.wind_dir_deg = 0.0;
        result.crosswind_kts = 0.0;
        result.headwind_kts = 0.0;
        result.valid = true;
        return result;
    }

    // Direction wind is blowing FROM: -V_w
    const double wind_from_rad = std::atan2(-v_wx, -v_wy);
    const double wind_from_deg = normalizeHeading(wind_from_rad * RAD2DEG);
    result.wind_dir_deg = wind_from_deg;

    const double wind_rel_rad = (wind_from_deg - normalizeHeading(true_course_deg)) * DEG2RAD;
    result.crosswind_kts = wind_speed * std::sin(wind_rel_rad);
    result.headwind_kts = wind_speed * std::cos(wind_rel_rad);
    result.valid = true;

    return result;
}

TimeSpeedDistResult NavigationCore::calculateETE(double distance_nm, double ground_speed_kts)
{
    TimeSpeedDistResult res;
    res.distance_nm = std::isfinite(distance_nm) ? std::max(0.0, distance_nm) : 0.0;
    res.ground_speed_kts = std::isfinite(ground_speed_kts) ? std::max(0.0, ground_speed_kts) : 0.0;
    if (res.ground_speed_kts > 0.0) {
        res.time_hours = res.distance_nm / res.ground_speed_kts;
        res.time_minutes = res.time_hours * 60.0;
    } else {
        res.time_hours = 0.0;
        res.time_minutes = 0.0;
    }
    return res;
}

TimeSpeedDistResult NavigationCore::calculateDistance(double ground_speed_kts, double time_minutes)
{
    TimeSpeedDistResult res;
    res.ground_speed_kts = std::isfinite(ground_speed_kts) ? std::max(0.0, ground_speed_kts) : 0.0;
    res.time_minutes = std::isfinite(time_minutes) ? std::max(0.0, time_minutes) : 0.0;
    res.time_hours = res.time_minutes / 60.0;
    res.distance_nm = res.ground_speed_kts * res.time_hours;
    return res;
}

TimeSpeedDistResult NavigationCore::calculateRequiredGS(double distance_nm, double time_minutes)
{
    TimeSpeedDistResult res;
    res.distance_nm = std::isfinite(distance_nm) ? std::max(0.0, distance_nm) : 0.0;
    res.time_minutes = std::isfinite(time_minutes) ? std::max(0.0, time_minutes) : 0.0;
    res.time_hours = res.time_minutes / 60.0;
    if (res.time_hours > 0.0) {
        res.ground_speed_kts = res.distance_nm / res.time_hours;
    } else {
        res.ground_speed_kts = 0.0;
    }
    return res;
}

FuelPlanResult NavigationCore::calculateFuelPlan(
    double leg_time_minutes,
    double fuel_flow_rate,
    double reserve_minutes,
    double total_fuel_onboard,
    double distance_nm,
    double fuel_density_lb_per_gal,
    bool is_pph)
{
    FuelPlanResult plan;
    plan.leg_time_minutes = std::isfinite(leg_time_minutes) ? std::max(0.0, leg_time_minutes) : 0.0;
    plan.fuel_flow_rate_gph = std::isfinite(fuel_flow_rate) ? std::max(0.0, fuel_flow_rate) : 0.0;
    plan.reserve_time_minutes = std::isfinite(reserve_minutes) ? std::max(0.0, reserve_minutes) : 0.0;
    plan.total_fuel_onboard = std::isfinite(total_fuel_onboard) ? std::max(0.0, total_fuel_onboard) : 0.0;
    const double safe_dist = std::isfinite(distance_nm) ? std::max(0.0, distance_nm) : 0.0;
    const double safe_density = (std::isfinite(fuel_density_lb_per_gal) && fuel_density_lb_per_gal > 0.0) ? fuel_density_lb_per_gal : 6.0;

    const double leg_hours = plan.leg_time_minutes / 60.0;
    const double reserve_hours = plan.reserve_time_minutes / 60.0;

    plan.leg_fuel_used = plan.fuel_flow_rate_gph * leg_hours;
    plan.reserve_fuel = plan.fuel_flow_rate_gph * reserve_hours;
    plan.total_fuel_required = plan.leg_fuel_used + plan.reserve_fuel;
    plan.remaining_fuel = plan.total_fuel_onboard - plan.leg_fuel_used;
    plan.is_fuel_sufficient = (plan.remaining_fuel >= 0.0);
    plan.is_reserve_violated = (plan.remaining_fuel < plan.reserve_fuel);

    if (plan.fuel_flow_rate_gph > 0.0) {
        plan.endurance_minutes = (plan.total_fuel_onboard / plan.fuel_flow_rate_gph) * 60.0;
    } else {
        plan.endurance_minutes = 0.0;
    }

    if (plan.leg_fuel_used > 0.0 && safe_dist > 0.0) {
        if (is_pph) {
            plan.specific_range_nm_lb = safe_dist / plan.leg_fuel_used;
            plan.specific_range_nm_gal = safe_dist / (plan.leg_fuel_used / safe_density);
        } else {
            plan.specific_range_nm_gal = safe_dist / plan.leg_fuel_used;
            plan.specific_range_nm_lb = safe_dist / (plan.leg_fuel_used * safe_density);
        }
    }

    if (leg_hours > 0.0 && safe_dist > 0.0 && plan.fuel_flow_rate_gph > 0.0) {
        const double gs_kts = safe_dist / leg_hours;
        plan.max_range_nm = gs_kts * (plan.endurance_minutes / 60.0);
        const double safe_endurance_hr = std::max(0.0, (plan.endurance_minutes - plan.reserve_time_minutes) / 60.0);
        plan.safe_range_nm = gs_kts * safe_endurance_hr;
    }

    return plan;
}

ClimbDescentResult NavigationCore::calculateClimbDescent(double initial_alt_ft, double target_alt_ft, double vertical_speed_fpm, double ground_speed_kts)
{
    ClimbDescentResult res;
    res.initial_alt_ft = std::isfinite(initial_alt_ft) ? initial_alt_ft : 0.0;
    res.target_alt_ft = std::isfinite(target_alt_ft) ? target_alt_ft : 0.0;
    res.altitude_change_ft = std::abs(res.target_alt_ft - res.initial_alt_ft);
    res.vertical_speed_fpm = std::isfinite(vertical_speed_fpm) ? std::abs(vertical_speed_fpm) : 0.0;
    res.ground_speed_kts = std::isfinite(ground_speed_kts) ? std::max(0.0, ground_speed_kts) : 0.0;
    res.is_level = (res.altitude_change_ft < 1e-6);
    res.is_climb = (!res.is_level && res.target_alt_ft > res.initial_alt_ft);

    if (!res.is_level && res.vertical_speed_fpm > 0.0) {
        res.time_minutes = res.altitude_change_ft / res.vertical_speed_fpm;
    } else {
        res.time_minutes = 0.0;
    }

    const double time_hours = res.time_minutes / 60.0;
    res.distance_nm = res.ground_speed_kts * time_hours;

    if (res.distance_nm > 0.0 && !res.is_level) {
        res.descent_gradient_ft_per_nm = res.altitude_change_ft / res.distance_nm;
        res.gradient_percent = (res.descent_gradient_ft_per_nm / NM_TO_FT) * 100.0;

        const double vs_fps = res.vertical_speed_fpm / 60.0;
        const double gs_fps = res.ground_speed_kts * KTS_TO_FPS;
        if (gs_fps > 0.0) {
            res.flight_path_angle_deg = std::atan(vs_fps / gs_fps) * RAD2DEG;
        }
    }

    // 3:1 rule of thumb applies to standard 3-degree descents only
    res.descent_rule_of_thumb_nm = (!res.is_climb && !res.is_level)
        ? ((res.altitude_change_ft / 1000.0) * 3.0)
        : 0.0;

    // Exact VS required to fly a 3.0° vertical flight path at current GS
    res.target_3deg_fpm = res.ground_speed_kts * KTS_TO_FPM * std::tan(3.0 * DEG2RAD);

    return res;
}

RunwayWindResult NavigationCore::calculateRunwayWind(int runway_number, double wind_dir_deg, double wind_speed_kts, double wind_gust_kts)
{
    const int normalized_rwy = ((runway_number - 1) % 36 + 36) % 36 + 1;
    return calculateRunwayWindExact(normalized_rwy, normalized_rwy * 10.0, wind_dir_deg, wind_speed_kts, wind_gust_kts);
}

RunwayWindResult NavigationCore::calculateRunwayWindExact(
    int runway_number,
    double runway_heading_deg,
    double wind_dir_deg,
    double wind_speed_kts,
    double wind_gust_kts)
{
    RunwayWindResult res;
    const int normalized_rwy = ((runway_number - 1) % 36 + 36) % 36 + 1;
    res.runway_number = normalized_rwy;
    res.runway_heading_deg = std::isfinite(runway_heading_deg) ? normalizeHeading(runway_heading_deg) : (normalized_rwy * 10.0);
    if (res.runway_heading_deg == 0.0) res.runway_heading_deg = 360.0;
    res.wind_dir_deg = normalizeHeading(wind_dir_deg);
    res.wind_speed_kts = std::isfinite(wind_speed_kts) ? std::max(0.0, wind_speed_kts) : 0.0;
    res.wind_gust_kts = std::isfinite(wind_gust_kts) ? std::max(0.0, wind_gust_kts) : 0.0;

    const double rwy_rad = res.runway_heading_deg * DEG2RAD;
    const double wind_rad = res.wind_dir_deg * DEG2RAD;
    const double rel_angle_rad = wind_rad - rwy_rad;

    // Crosswind: positive = from right, negative = from left
    const double xw = res.wind_speed_kts * std::sin(rel_angle_rad);
    // Headwind: positive = headwind, negative = tailwind
    const double hw = res.wind_speed_kts * std::cos(rel_angle_rad);

    res.crosswind_kts = std::abs(xw);
    res.is_left_crosswind = (xw < 0.0);
    res.headwind_kts = hw;
    res.is_tailwind = (hw < 0.0);
    res.has_gust = (res.wind_gust_kts > res.wind_speed_kts);

    if (res.has_gust) {
        res.crosswind_gust_kts = std::abs(res.wind_gust_kts * std::sin(rel_angle_rad));
        res.headwind_gust_kts = res.wind_gust_kts * std::cos(rel_angle_rad);
    } else {
        res.crosswind_gust_kts = res.crosswind_kts;
        res.headwind_gust_kts = res.headwind_kts;
    }

    return res;
}

HoldingPatternResult NavigationCore::calculateHoldingEntry(double inbound_course_deg, double aircraft_heading_deg, bool is_standard_right)
{
    HoldingPatternResult res;
    res.inbound_course_deg = normalizeHeading(inbound_course_deg);
    res.aircraft_heading_deg = normalizeHeading(aircraft_heading_deg);
    res.is_standard_right = is_standard_right;

    const double outbound_hdg = normalizeHeading(res.inbound_course_deg + 180.0);
    res.outbound_heading_deg = outbound_hdg;

    // Relative heading angle from inbound course in (-180, +180]
    double diff = res.aircraft_heading_deg - res.inbound_course_deg;
    while (diff <= -180.0) diff += 360.0;
    while (diff > 180.0) diff -= 360.0;

    std::ostringstream oss;

    if (is_standard_right) {
        // Standard Right Turns (Holding side is to the RIGHT of inbound course):
        // Sector 3 (Direct, 180°):   [-70°, +110°]
        // Sector 2 (Teardrop, 70°):  (+110°, +180°]
        // Sector 1 (Parallel, 110°): (-180°, -70°)
        const double tearHeading = normalizeHeading(outbound_hdg - 30.0);
        res.teardrop_heading_deg = tearHeading;

        if (diff >= -70.0 && diff <= 110.0) {
            res.entry_type = HoldingEntryType::Direct;
            res.entry_name = "SECTOR 3: DIRECT ENTRY";
            oss << "Cross fix -> Turn right to outbound " << formatHeading(outbound_hdg)
                << " for 1 min -> Turn right to intercept " << formatHeading(res.inbound_course_deg) << " inbound";
        } else if (diff > 110.0) {
            res.entry_type = HoldingEntryType::Teardrop;
            res.entry_name = "SECTOR 2: TEARDROP ENTRY";
            oss << "Cross fix -> Fly teardrop " << formatHeading(tearHeading)
                << " (30° into holding side) for 1 min -> Turn right to intercept " << formatHeading(res.inbound_course_deg) << " inbound";
        } else {
            res.entry_type = HoldingEntryType::Parallel;
            res.entry_name = "SECTOR 1: PARALLEL ENTRY";
            oss << "Cross fix -> Turn to outbound " << formatHeading(outbound_hdg)
                << " (non-holding side) for 1 min -> Turn left (>180°) into holding side to intercept " << formatHeading(res.inbound_course_deg) << " inbound";
        }
    } else {
        // Non-Standard Left Turns (Holding side is to the LEFT of inbound course):
        // Sector 3 (Direct, 180°):   [-110°, +70°]
        // Sector 2 (Teardrop, 70°):  (-180°, -110°) and +180°
        // Sector 1 (Parallel, 110°): (+70°, +180°)
        const double tearHeading = normalizeHeading(outbound_hdg + 30.0);
        res.teardrop_heading_deg = tearHeading;

        if (diff >= -110.0 && diff <= 70.0) {
            res.entry_type = HoldingEntryType::Direct;
            res.entry_name = "SECTOR 3: DIRECT ENTRY";
            oss << "Cross fix -> Turn left to outbound " << formatHeading(outbound_hdg)
                << " for 1 min -> Turn left to intercept " << formatHeading(res.inbound_course_deg) << " inbound";
        } else if (diff < -110.0 || diff >= 180.0 - 1e-9) {
            res.entry_type = HoldingEntryType::Teardrop;
            res.entry_name = "SECTOR 2: TEARDROP ENTRY";
            oss << "Cross fix -> Fly teardrop " << formatHeading(tearHeading)
                << " (30° into holding side) for 1 min -> Turn left to intercept " << formatHeading(res.inbound_course_deg) << " inbound";
        } else {
            res.entry_type = HoldingEntryType::Parallel;
            res.entry_name = "SECTOR 1: PARALLEL ENTRY";
            oss << "Cross fix -> Turn to outbound " << formatHeading(outbound_hdg)
                << " (non-holding side) for 1 min -> Turn right (>180°) into holding side to intercept " << formatHeading(res.inbound_course_deg) << " inbound";
        }
    }
    res.entry_description = oss.str();
    return res;
}

OffCourseCorrectionResult NavigationCore::calculate1in60Rule(
    double distance_flown_nm,
    double distance_off_course_nm,
    double distance_remaining_nm,
    double current_heading_deg,
    bool is_right_of_course)
{
    OffCourseCorrectionResult res;
    res.distance_flown_nm = distance_flown_nm;
    res.distance_off_course_nm = distance_off_course_nm;
    res.distance_remaining_nm = distance_remaining_nm;
    res.is_right_of_course = is_right_of_course;

    if (!std::isfinite(distance_flown_nm) || !std::isfinite(distance_off_course_nm) ||
        !std::isfinite(distance_remaining_nm) || !std::isfinite(current_heading_deg) ||
        distance_flown_nm <= 0.0 || distance_remaining_nm <= 0.0 || distance_off_course_nm < 0.0) {
        res.valid = false;
        res.rule_1in60_valid = false;
        res.warning_message = "Invalid distance inputs";
        res.corrected_heading_deg = normalizeHeading(current_heading_deg);
        res.exact_corrected_heading_deg = res.corrected_heading_deg;
        return res;
    }

    // Geometric feasibility guard: perpendicular distance off track cannot exceed distance flown from departure
    if (distance_off_course_nm > distance_flown_nm) {
        res.valid = false;
        res.rule_1in60_valid = false;
        res.small_angle_warning = true;
        res.warning_message = "Off-course distance exceeds distance flown (geometrically impossible)";
        res.corrected_heading_deg = normalizeHeading(current_heading_deg);
        res.exact_corrected_heading_deg = res.corrected_heading_deg;
        return res;
    }

    // 1-in-60 rule: Track Error Angle (TE) = (Distance Off / Distance Flown) * 60
    res.track_error_angle_deg = (distance_off_course_nm / distance_flown_nm) * 60.0;

    // Closing Angle (CA) = (Distance Off / Distance Remaining) * 60
    res.closing_angle_deg = (distance_off_course_nm / distance_remaining_nm) * 60.0;

    // Total heading correction = TE + CA
    res.total_heading_correction_deg = res.track_error_angle_deg + res.closing_angle_deg;

    // Exact trigonometric solution (always valid when geometrically feasible)
    res.exact_track_error_deg = std::asin(std::clamp(distance_off_course_nm / distance_flown_nm, 0.0, 1.0)) * RAD2DEG;
    res.exact_closing_angle_deg = std::atan2(distance_off_course_nm, distance_remaining_nm) * RAD2DEG;
    res.exact_total_correction_deg = res.exact_track_error_deg + res.exact_closing_angle_deg;

    const double turnSign = is_right_of_course ? -1.0 : +1.0;
    res.exact_corrected_heading_deg = normalizeHeading(current_heading_deg + turnSign * res.exact_total_correction_deg);

    // Hard breakdown guard: linear 1-in-60 fails geometrically when CA >= 90° or total turn >= 180°
    res.rule_1in60_valid = (res.closing_angle_deg < 90.0 && res.total_heading_correction_deg < 180.0);

    const double ratio_flown = distance_off_course_nm / distance_flown_nm;
    const double ratio_rem = distance_off_course_nm / distance_remaining_nm;
    if (!res.rule_1in60_valid) {
        res.small_angle_warning = true;
        std::ostringstream woss;
        woss << "1-in-60 small-angle breakdown (linear CA "
             << std::fixed << std::setprecision(1) << res.closing_angle_deg
             << "°, Total " << res.total_heading_correction_deg
             << "°) — Exact trig: TE " << res.exact_track_error_deg
             << "° + CA " << res.exact_closing_angle_deg
             << "° = " << res.exact_total_correction_deg
             << "° → steer " << formatHeading(res.exact_corrected_heading_deg);
        res.warning_message = woss.str();
        res.corrected_heading_deg = res.exact_corrected_heading_deg;
    } else {
        if (ratio_flown > 0.25 || ratio_rem > 0.25) {
            res.small_angle_warning = true;
            std::ostringstream woss;
            woss << "Off-course ratio > 25% — Exact trig: TE "
                 << std::fixed << std::setprecision(1) << res.exact_track_error_deg
                 << "° + CA " << res.exact_closing_angle_deg
                 << "° = " << res.exact_total_correction_deg
                 << "° → steer " << formatHeading(res.exact_corrected_heading_deg);
            res.warning_message = woss.str();
        }
        res.corrected_heading_deg = normalizeHeading(current_heading_deg + turnSign * res.total_heading_correction_deg);
    }

    res.valid = true;
    return res;
}

std::string NavigationCore::formatTime(double minutes)
{
    if (!std::isfinite(minutes) || minutes < 0.0) return "--:--";
    const long long total_sec = static_cast<long long>(std::llround(minutes * 60.0));
    std::ostringstream oss;

    if (total_sec >= 3600) {
        const long long total_min = (total_sec + 30) / 60;
        const long long hrs = total_min / 60;
        const long long mins = total_min % 60;
        oss << hrs << "h " << std::setw(2) << std::setfill('0') << mins << "m";
    } else {
        const long long mins = total_sec / 60;
        const long long secs = total_sec % 60;
        oss << mins << "m " << std::setw(2) << std::setfill('0') << secs << "s";
    }
    return oss.str();
}

} // namespace AeroCore
