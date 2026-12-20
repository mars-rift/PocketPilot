#pragma once

namespace AeroCore {

// Shared mathematical and aviation conversion constants
inline constexpr double PI = 3.14159265358979323846;
inline constexpr double DEG2RAD = PI / 180.0;
inline constexpr double RAD2DEG = 180.0 / PI;

inline constexpr double FT_TO_M = 0.3048;
inline constexpr double M_TO_FT = 1.0 / FT_TO_M;
inline constexpr double NM_TO_M = 1852.0;
inline constexpr double NM_TO_FT = NM_TO_M / FT_TO_M;
inline constexpr double SM_TO_M = 1609.344;
inline constexpr double NM_TO_SM = NM_TO_M / SM_TO_M;

inline constexpr double KTS_TO_MS = NM_TO_M / 3600.0;
inline constexpr double MS_TO_KTS = 3600.0 / NM_TO_M;
inline constexpr double KTS_TO_FPS = NM_TO_FT / 3600.0;
inline constexpr double KTS_TO_FPM = NM_TO_FT / 60.0;
inline constexpr double KTS_TO_MPH = NM_TO_SM;
inline constexpr double KTS_TO_KMH = NM_TO_M / 1000.0;

inline constexpr double HPA_PER_INHG = 33.8638866667;
inline constexpr double PA_PER_INHG = HPA_PER_INHG * 100.0;
inline constexpr double PSI_PER_INHG = 0.4911541522;
inline constexpr double MMHG_PER_INHG = 25.4;

inline constexpr double PA_TO_PSF = 0.02088543423315013;
inline constexpr double KGM3_TO_SLUGFT3 = 0.00194032033197972;

inline constexpr double GAL_TO_L = 3.785411784;
inline constexpr double LB_TO_KG = 0.45359237;
inline constexpr double AVGAS_LB_PER_GAL = 6.0;
inline constexpr double JETA_LB_PER_GAL = 6.7;
inline constexpr double FPM_TO_MS = FT_TO_M / 60.0;

class UnitConverter {
public:
    // Speed conversions
    static double ktsToMph(double kts) { return kts * KTS_TO_MPH; }
    static double mphToKts(double mph) { return mph / KTS_TO_MPH; }
    static double ktsToKmh(double kts) { return kts * KTS_TO_KMH; }
    static double kmhToKts(double kmh) { return kmh / KTS_TO_KMH; }
    static double ktsToMs(double kts) { return kts * KTS_TO_MS; }
    static double msToKts(double ms) { return ms * MS_TO_KTS; }
    static double ktsToFps(double kts) { return kts * KTS_TO_FPS; }
    static double fpsToKts(double fps) { return fps / KTS_TO_FPS; }

    // Distance conversions
    static double nmToSm(double nm) { return nm * NM_TO_SM; }
    static double smToNm(double sm) { return sm / NM_TO_SM; }
    static double nmToKm(double nm) { return nm * KTS_TO_KMH; }
    static double kmToNm(double km) { return km / KTS_TO_KMH; }
    static double nmToFt(double nm) { return nm * NM_TO_FT; }
    static double ftToNm(double ft) { return ft / NM_TO_FT; }
    static double ftToM(double ft) { return ft * FT_TO_M; }
    static double mToFt(double m) { return m * M_TO_FT; }

    // Temperature conversions
    static double cToF(double c) { return c * 1.8 + 32.0; }
    static double fToC(double f) { return (f - 32.0) / 1.8; }
    static double cToK(double c) { return c + 273.15; }
    static double kToC(double k) { return k - 273.15; }
    static double fToR(double f) { return f + 459.67; }
    static double rToF(double r) { return r - 459.67; }

    // Pressure conversions
    static double inHgToHpa(double inhg) { return inhg * HPA_PER_INHG; }
    static double hpaToInHg(double hpa) { return hpa / HPA_PER_INHG; }
    static double inHgToPsi(double inhg) { return inhg * PSI_PER_INHG; }
    static double psiToInHg(double psi) { return psi / PSI_PER_INHG; }
    static double inHgToMmHg(double inhg) { return inhg * MMHG_PER_INHG; }
    static double mmHgToInHg(double mmhg) { return mmhg / MMHG_PER_INHG; }

    // Fuel Volume & Weight (Avgas 6.0 lbs/gal, Jet-A 6.7 lbs/gal)
    static double galToLiters(double gal) { return gal * GAL_TO_L; }
    static double litersToGal(double l) { return l / GAL_TO_L; }
    static double lbsToKg(double lbs) { return lbs * LB_TO_KG; }
    static double kgToLbs(double kg) { return kg / LB_TO_KG; }

    static double avgasGalToLbs(double gal) { return gal * AVGAS_LB_PER_GAL; }
    static double avgasLbsToGal(double lbs) { return lbs / AVGAS_LB_PER_GAL; }
    static double jetAGalToLbs(double gal) { return gal * JETA_LB_PER_GAL; }
    static double jetALbsToGal(double lbs) { return lbs / JETA_LB_PER_GAL; }

    // Climb / Descent rate conversions
    static double fpmToMs(double fpm) { return fpm * FPM_TO_MS; }
    static double msToFpm(double ms) { return ms / FPM_TO_MS; }
    static double ftPerNmToFpm(double ft_per_nm, double gs_kts) { return ft_per_nm * (gs_kts / 60.0); }
    static double fpmToFtPerNm(double fpm, double gs_kts) { return (gs_kts > 0.0) ? (fpm * 60.0 / gs_kts) : 0.0; }
};

} // namespace AeroCore
