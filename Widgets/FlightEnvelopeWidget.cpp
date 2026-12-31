#include "FlightEnvelopeWidget.h"
#include "ThemeManager.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr double MAX_INTERACTIVE_ALT_FT = 65000.0;
} // namespace

FlightEnvelopeWidget::FlightEnvelopeWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(380, 300);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, QOverload<>::of(&QWidget::update));

    const auto presets = AeroCore::FlightEnvelope::getPresets();
    if (presets.size() > 3) {
        m_profile = presets[3]; // Boeing 737-800 default
    } else if (!presets.empty()) {
        m_profile = presets.front();
    }
    m_aero_state = AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
    m_has_aero_state = true;
}

void FlightEnvelopeWidget::setAircraftProfile(const AeroCore::AircraftProfile& profile)
{
    m_profile = profile;
    m_envelope_cache_valid = false;
    m_has_drag_bounds = false;
    update();
}

void FlightEnvelopeWidget::setLoadFactor(double load_factor_g)
{
    const double clamped = std::clamp(load_factor_g, 0.5, 4.0);
    if (std::abs(clamped - m_load_factor_g) < 1e-6) return;
    m_load_factor_g = clamped;
    m_envelope_cache_valid = false;
    update();
}

void FlightEnvelopeWidget::setShowTextbookOverlay(bool show)
{
    if (m_show_textbook_overlay == show) return;
    m_show_textbook_overlay = show;
    update();
}

void FlightEnvelopeWidget::setOperatingState(double altitude_ft, double cas_kts, double delta_isa_c)
{
    const bool atmoChanged = (std::abs(delta_isa_c - m_delta_isa_c) > 1e-6);
    m_altitude_ft = std::clamp(altitude_ft, 0.0, MAX_INTERACTIVE_ALT_FT);
    m_cas_kts = std::max(0.0, cas_kts);
    m_delta_isa_c = delta_isa_c;
    m_aero_state = AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
    m_has_aero_state = true;
    if (atmoChanged) {
        m_envelope_cache_valid = false;
    }
    update();
}

void FlightEnvelopeWidget::setOperatingState(double altitude_ft, const AeroCore::HighAltitudeAirspeedState& aero, double delta_isa_c)
{
    const bool atmoChanged = (std::abs(delta_isa_c - m_delta_isa_c) > 1e-6);
    m_altitude_ft = std::clamp(altitude_ft, 0.0, MAX_INTERACTIVE_ALT_FT);
    m_cas_kts = std::max(0.0, aero.cas_kts);
    m_delta_isa_c = delta_isa_c;
    m_aero_state = aero;
    m_has_aero_state = true;
    if (atmoChanged) {
        m_envelope_cache_valid = false;
    }
    update();
}

QRectF FlightEnvelopeWidget::computePlotRect() const
{
    const double leftMargin = 54.0;
    const double rightMargin = 24.0;
    const double topMargin = 32.0;
    const double bottomMargin = 42.0;
    return QRectF(leftMargin, topMargin,
                  std::max(10.0, width() - leftMargin - rightMargin),
                  std::max(10.0, height() - topMargin - bottomMargin));
}

const std::vector<AeroCore::EnvelopePoint>& FlightEnvelopeWidget::getEnvelopePoints(double max_alt) const
{
    if (!m_envelope_cache_valid || std::abs(max_alt - m_cached_max_alt) > 1e-3) {
        m_cached_envelope = AeroCore::FlightEnvelope::generateEnvelope(m_profile, max_alt, m_delta_isa_c, 90, m_load_factor_g);
        m_cached_max_alt = max_alt;
        m_envelope_cache_valid = true;
    }
    return m_cached_envelope;
}

FlightEnvelopeWidget::PlotBounds FlightEnvelopeWidget::computePlotBounds(const AeroCore::AircraftOperatingState& opState) const
{
    if (m_dragging && m_has_drag_bounds) {
        PlotBounds latched = m_drag_bounds;
        latched.plotRect = computePlotRect();
        return latched;
    }

    PlotBounds b;
    b.plotRect = computePlotRect();

    const double baseMaxAlt = (!m_profile.has_mach_limit || m_profile.is_piston)
        ? std::max(m_profile.service_ceiling_ft + 6000.0, 20000.0)
        : std::max(m_profile.service_ceiling_ft + 7000.0, std::min(opState.coffin_corner_alt_ft + 5000.0, 65000.0));

    b.maxAlt = std::ceil(std::max(baseMaxAlt, m_altitude_ft + 2000.0) / 5000.0) * 5000.0;
    b.altStep = (b.maxAlt <= 25000.0) ? 5000 : 10000;

    // Determine peak envelope TAS up to maxAlt so both GA piston and supersonic operating points fit cleanly
    const auto& samplePts = getEnvelopePoints(b.maxAlt);
    double peakLimitTas = 180.0;
    for (const auto& pt : samplePts) {
        peakLimitTas = std::max(peakLimitTas, pt.speed_limit_tas_kts);
    }

    const double rawMaxTas = std::max({peakLimitTas * 1.18, opState.current_tas_kts * 1.12, 220.0});
    b.maxTas = std::ceil(rawMaxTas / 50.0) * 50.0;

    if (b.maxTas <= 300.0) b.tasStep = 50;
    else if (b.maxTas <= 750.0) b.tasStep = 100;
    else if (b.maxTas <= 1200.0) b.tasStep = 200;
    else b.tasStep = 300;

    return b;
}

double FlightEnvelopeWidget::altToY(double alt_ft, const QRectF& plotRect, double max_alt) const
{
    const double norm = alt_ft / max_alt;
    return plotRect.bottom() - norm * plotRect.height();
}

double FlightEnvelopeWidget::yToAlt(double y, const QRectF& plotRect, double max_alt) const
{
    const double norm = (plotRect.bottom() - y) / plotRect.height();
    const double raw = std::clamp(norm * max_alt, 0.0, std::min(max_alt, MAX_INTERACTIVE_ALT_FT));
    return std::round(raw / 100.0) * 100.0;
}

double FlightEnvelopeWidget::tasToX(double tas_kts, const QRectF& plotRect, double max_tas) const
{
    const double norm = tas_kts / max_tas;
    return plotRect.left() + norm * plotRect.width();
}

double FlightEnvelopeWidget::xToTas(double x, const QRectF& plotRect, double max_tas) const
{
    const double norm = (x - plotRect.left()) / plotRect.width();
    return std::clamp(norm * max_tas, 20.0, max_tas);
}

void FlightEnvelopeWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const auto& pal = ThemeManager::currentPalette();
    const AeroCore::HighAltitudeAirspeedState& activeAero = m_has_aero_state
        ? m_aero_state
        : AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
    const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(
        m_profile, m_altitude_ft, activeAero, m_delta_isa_c, m_load_factor_g);
    const PlotBounds b = computePlotBounds(opState);
    const QRectF& plotRect = b.plotRect;

    if (plotRect.width() < 50.0 || plotRect.height() < 50.0) return;

    p.fillRect(rect(), ThemePalette::color(pal.plotOuterBg));
    p.fillRect(plotRect, ThemePalette::color(pal.plotCanvasBg));

    // Altitude Grid
    p.setFont(QFont("Segoe UI", 8));
    for (int alt = 0; alt <= static_cast<int>(b.maxAlt); alt += b.altStep) {
        const double y = altToY(alt, plotRect, b.maxAlt);
        p.setPen(QPen(ThemePalette::color(pal.plotGrid), 1, Qt::DashLine));
        p.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));

        p.setPen(ThemePalette::color(pal.textMuted));
        const QString lbl = (alt == 0) ? "SL" : QString("FL%1").arg(alt / 100);
        p.drawText(QRectF(4.0, y - 8.0, plotRect.left() - 10.0, 16.0), Qt::AlignRight | Qt::AlignVCenter, lbl);
    }

    // Speed Grid
    for (int tas = b.tasStep; tas <= static_cast<int>(b.maxTas); tas += b.tasStep) {
        const double x = tasToX(tas, plotRect, b.maxTas);
        p.setPen(QPen(ThemePalette::color(pal.plotGrid), 1, Qt::DashLine));
        p.drawLine(QPointF(x, plotRect.top()), QPointF(x, plotRect.bottom()));

        p.setPen(ThemePalette::color(pal.textMuted));
        p.drawText(QRectF(x - 24.0, plotRect.bottom() + 4.0, 48.0, 14.0), Qt::AlignCenter, QString("%1").arg(tas));
    }
    p.setFont(QFont("Segoe UI", 7, QFont::Bold));
    p.setPen(ThemePalette::color(pal.primary, 205));
    p.drawText(QRectF(plotRect.left(), height() - 18.0, plotRect.width(), 16.0), Qt::AlignCenter, "TRUE AIRSPEED (TAS KT)");

    // Clip curves, fills, ceiling/crossover lines, and markers cleanly to plotRect
    p.save();
    p.setClipRect(plotRect);

    // Service Ceiling Line
    const double ceilY = altToY(m_profile.service_ceiling_ft, plotRect, b.maxAlt);
    p.setPen(QPen(ThemePalette::color(pal.accent, 170), 1.2, Qt::DashDotLine));
    p.drawLine(QPointF(plotRect.left(), ceilY), QPointF(plotRect.right(), ceilY));
    p.setFont(QFont("Segoe UI", 8));
    p.setPen(ThemePalette::color(pal.accent, 215));
    p.drawText(QRectF(plotRect.left() + 8.0, ceilY - 16.0, 220.0, 14.0), Qt::AlignLeft,
               QString("SERVICE CEILING (FL%1)").arg(static_cast<int>(m_profile.service_ceiling_ft / 100.0)));

    // Crossover Altitude Line (only for Mach-limited aircraft)
    if (opState.has_crossover && opState.crossover_alt_ft > 500.0 && opState.crossover_alt_ft < b.maxAlt - 500.0) {
        const double crossY = altToY(opState.crossover_alt_ft, plotRect, b.maxAlt);
        p.setPen(QPen(ThemePalette::color(pal.primary, 115), 1.0, Qt::DotLine));
        p.drawLine(QPointF(plotRect.left(), crossY), QPointF(plotRect.right(), crossY));
        p.setPen(ThemePalette::color(pal.primary, 185));
        p.drawText(QRectF(plotRect.left() + 8.0, crossY + 2.0, 220.0, 14.0), Qt::AlignLeft,
                   QString("CROSSOVER (FL%1)").arg(static_cast<int>(std::round(opState.crossover_alt_ft / 100.0))));
    }

    // Generate/Reuse Envelope Curves and Bowtie-Free Shaded Polygon
    const auto& points = getEnvelopePoints(b.maxAlt);

    QPainterPath stallPath;
    QPainterPath textbookStallPath;
    QPainterPath limitPath;
    std::vector<QPointF> validStallPts;
    std::vector<QPointF> validLimitPts;

    for (size_t i = 0; i < points.size(); ++i) {
        const double y = altToY(points[i].altitude_ft, plotRect, b.maxAlt);
        const double xStall = tasToX(points[i].stall_tas_kts, plotRect, b.maxTas);
        const double xTextbook = tasToX(points[i].textbook_stall_tas_kts, plotRect, b.maxTas);
        const double xLimit = tasToX(points[i].speed_limit_tas_kts, plotRect, b.maxTas);

        if (i == 0) {
            stallPath.moveTo(xStall, y);
            textbookStallPath.moveTo(xTextbook, y);
            limitPath.moveTo(xLimit, y);
        } else {
            stallPath.lineTo(xStall, y);
            textbookStallPath.lineTo(xTextbook, y);
            limitPath.lineTo(xLimit, y);
        }

        if (points[i].stall_tas_kts <= points[i].speed_limit_tas_kts) {
            validStallPts.emplace_back(xStall, y);
            validLimitPts.emplace_back(xLimit, y);
        } else if (i > 0 && points[i - 1].stall_tas_kts <= points[i - 1].speed_limit_tas_kts) {
            // Interpolate exact Coffin Corner apex where stall_tas == speed_limit_tas
            const double prevGap = points[i - 1].speed_limit_tas_kts - points[i - 1].stall_tas_kts;
            const double curOverlap = points[i].stall_tas_kts - points[i].speed_limit_tas_kts;
            const double denom = prevGap + curOverlap;
            const double t = (denom > 1e-9) ? (prevGap / denom) : 0.5;
            const double apexAlt = points[i - 1].altitude_ft + t * (points[i].altitude_ft - points[i - 1].altitude_ft);
            const double apexTas = points[i - 1].stall_tas_kts + t * (points[i].stall_tas_kts - points[i - 1].stall_tas_kts);
            const QPointF apexPt(tasToX(apexTas, plotRect, b.maxTas), altToY(apexAlt, plotRect, b.maxAlt));
            validStallPts.push_back(apexPt);
            validLimitPts.push_back(apexPt);
        }
    }

    if (validStallPts.size() >= 2) {
        QPainterPath polygonEnvelope;
        polygonEnvelope.moveTo(validStallPts.front());
        for (size_t i = 1; i < validStallPts.size(); ++i) {
            polygonEnvelope.lineTo(validStallPts[i]);
        }
        for (int i = static_cast<int>(validLimitPts.size()) - 1; i >= 0; --i) {
            polygonEnvelope.lineTo(validLimitPts[static_cast<size_t>(i)]);
        }
        polygonEnvelope.closeSubpath();

        QLinearGradient envGrad(plotRect.left(), plotRect.bottom(), plotRect.left(), plotRect.top());
        envGrad.setColorAt(0.0, ThemePalette::color(pal.envGradLow, 45));
        envGrad.setColorAt(0.7, ThemePalette::color(pal.envGradMid, 35));
        envGrad.setColorAt(1.0, ThemePalette::color(pal.envGradHigh, 25));
        p.setBrush(envGrad);
        p.setPen(Qt::NoPen);
        p.drawPath(polygonEnvelope);
    }

    // Optional Textbook 1.0g Constant-C_L,max Reference Overlay (off by default)
    if (m_show_textbook_overlay) {
        p.setPen(QPen(ThemePalette::color(pal.neutralMetric, 160), 1.5, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(textbookStallPath);
    }

    // Primary Low-Speed Buffet / Stall Boundary
    p.setPen(QPen(ThemePalette::color(pal.stallLine), 2.5));
    p.setBrush(Qt::NoBrush);
    p.drawPath(stallPath);

    // High-Speed Boundary (VMO/MMO or VNE)
    p.setPen(QPen(ThemePalette::color(pal.primary), 2.5));
    p.drawPath(limitPath);

    // Current Operating Point & Speed Window Bracket
    const double curY = altToY(m_altitude_ft, plotRect, b.maxAlt);
    const double curX = tasToX(opState.current_tas_kts, plotRect, b.maxTas);
    const double stallX = tasToX(opState.stall_tas_kts, plotRect, b.maxTas);
    const double limitX = tasToX(opState.limit_tas_kts, plotRect, b.maxTas);

    if (!opState.is_above_coffin_corner) {
        p.setPen(QPen(ThemePalette::color(pal.textPrimary, 115), 2.0));
        p.drawLine(QPointF(stallX, curY), QPointF(limitX, curY));
        p.drawLine(QPointF(stallX, curY - 5.0), QPointF(stallX, curY + 5.0));
        p.drawLine(QPointF(limitX, curY - 5.0), QPointF(limitX, curY + 5.0));
    }

    QColor stateColor = ThemePalette::color(pal.safe);
    QString bannerText;
    QColor bannerColor = ThemePalette::color(pal.warnBannerDangerBg, 230);
    QColor bannerBorder = ThemePalette::color(pal.warnBannerBorder);

    if (opState.is_above_coffin_corner) {
        stateColor = ThemePalette::color(pal.danger);
        bannerText = QString("⚠ ABOVE %1g COFFIN CORNER").arg(m_load_factor_g, 0, 'f', 1);
    } else if (opState.is_in_stall) {
        stateColor = ThemePalette::color(pal.danger);
        bannerText = (m_load_factor_g > 1.05)
            ? QString("⚠ LOW-SPEED BUFFET (%1g)").arg(m_load_factor_g, 0, 'f', 1)
            : "⚠ STALL REGIME (< VS1)";
    } else if (opState.is_overspeed) {
        stateColor = ThemePalette::color(pal.danger);
        bannerText = (!m_profile.has_mach_limit) ? "⚠ OVERSPEED (> VNE)" : "⚠ OVERSPEED (> VMO/MMO)";
    } else if (opState.is_coffin_corner_warning) {
        stateColor = ThemePalette::color(pal.caution);
        bannerText = QString("⚠ COFFIN CORNER (%1g < 30 KT)").arg(m_load_factor_g, 0, 'f', 1);
        bannerColor = ThemePalette::color(pal.warnBannerCautionBg, 230);
        bannerBorder = ThemePalette::color(pal.caution);
    } else if (opState.is_above_service_ceiling) {
        stateColor = ThemePalette::color(pal.caution);
        const QString ceilStr = (m_profile.service_ceiling_ft >= 18000.0)
            ? QString("FL%1").arg(static_cast<int>(std::round(m_profile.service_ceiling_ft / 100.0)))
            : QString("%1 FT").arg(static_cast<int>(std::round(m_profile.service_ceiling_ft)));
        bannerText = QString("⚠ ABOVE SERVICE CEILING (%1)").arg(ceilStr);
        bannerColor = ThemePalette::color(pal.warnBannerCautionBg, 230);
        bannerBorder = ThemePalette::color(pal.caution);
    }

    p.setPen(QPen(ThemePalette::color(pal.textPrimary), 2));
    p.setBrush(stateColor);
    p.drawEllipse(QPointF(curX, curY), 7.0, 7.0);

    // Floating Operating Readout Box (dynamically sized & clamped)
    const QString stateSummary = QString("FL%1 | CAS %2 kt | TAS %3 kt | M %4 | %5g Win %6 kt")
        .arg(static_cast<int>(std::round(m_altitude_ft / 100.0)))
        .arg(static_cast<int>(std::round(opState.current_cas_kts)))
        .arg(static_cast<int>(std::round(opState.current_tas_kts)))
        .arg(opState.current_mach, 0, 'f', 2)
        .arg(m_load_factor_g, 0, 'f', 1)
        .arg(static_cast<int>(std::round(opState.total_speed_window_kts)));

    const QFont boxFont("Segoe UI", 8, QFont::Bold);
    p.setFont(boxFont);
    const int boxW = std::min(static_cast<int>(plotRect.width() - 16.0), QFontMetrics(boxFont).horizontalAdvance(stateSummary) + 18);
    const double boxY = (curY - 32.0 >= plotRect.top() + 4.0) ? (curY - 32.0) : std::min(curY + 10.0, plotRect.bottom() - 28.0);
    const QRectF boxRect(plotRect.left() + 8.0, boxY, boxW, 22.0);

    p.setPen(QPen(QColor(stateColor.red(), stateColor.green(), stateColor.blue(), 130), 1));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 238));
    p.drawRoundedRect(boxRect, 4, 4);
    p.setPen(stateColor);
    p.drawText(boxRect, Qt::AlignCenter, stateSummary);

    // Top-right Warning Banner
    if (!bannerText.isEmpty()) {
        const int warnW = std::min(static_cast<int>(plotRect.width() - 16.0), QFontMetrics(boxFont).horizontalAdvance(bannerText) + 20);
        const QRectF warnRect(plotRect.right() - warnW - 8.0, plotRect.top() + 8.0, warnW, 22.0);
        p.setPen(QPen(bannerBorder, 1));
        p.setBrush(bannerColor);
        p.drawRoundedRect(warnRect, 4, 4);
        p.setPen(ThemePalette::color(pal.warnBannerText));
        p.drawText(warnRect, Qt::AlignCenter, bannerText);
    }

    p.restore();

    // Plot Frame Border
    p.setPen(QPen(ThemePalette::color(pal.plotFrame), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(plotRect);

    // Header Title & Legend (elided to prevent collisions)
    const QFont titleFont("Segoe UI", 9, QFont::Bold);
    p.setFont(titleFont);
    p.setPen(ThemePalette::color(pal.textPrimary));
    const double legendSpace = m_show_textbook_overlay ? 295.0 : 210.0;
    const int titleW = std::max(80, static_cast<int>(plotRect.width() - legendSpace));
    const QString titleStr = QFontMetrics(titleFont).elidedText(
        QString("ENVELOPE: %1").arg(QString::fromStdString(m_profile.name)), Qt::ElideRight, titleW);
    p.drawText(QRectF(plotRect.left(), 6.0, titleW, 20.0), Qt::AlignLeft | Qt::AlignVCenter, titleStr);

    p.setFont(QFont("Segoe UI", 8));
    if (m_show_textbook_overlay) {
        p.setPen(ThemePalette::color(pal.neutralMetric));
        p.drawText(QRectF(width() - 312.0, 6.0, 96.0, 20.0), Qt::AlignRight | Qt::AlignVCenter, "-- 1.0g Const CL");
    }
    p.setPen(ThemePalette::color(pal.stallLine));
    const QString lowLegend = (m_profile.has_mach_limit)
        ? QString("— Buffet (%1g)").arg(m_load_factor_g, 0, 'f', 1)
        : QString("— Stall (%1g)").arg(m_load_factor_g, 0, 'f', 1);
    p.drawText(QRectF(width() - 214.0, 6.0, 94.0, 20.0), Qt::AlignRight | Qt::AlignVCenter, lowLegend);
    p.setPen(ThemePalette::color(pal.primary));
    p.drawText(QRectF(width() - 118.0, 6.0, 96.0, 20.0), Qt::AlignRight | Qt::AlignVCenter,
               (!m_profile.has_mach_limit) ? "— VNE Limit" : "— VMO/MMO");
}

void FlightEnvelopeWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const AeroCore::HighAltitudeAirspeedState& activeAero = m_has_aero_state
            ? m_aero_state
            : AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
        const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(
            m_profile, m_altitude_ft, activeAero, m_delta_isa_c, m_load_factor_g);
        const PlotBounds b = computePlotBounds(opState);
        if (!b.plotRect.contains(event->position())) return;

        // Latch bounds for the duration of the drag to prevent runaway axis-zoom feedback
        m_drag_bounds = b;
        m_has_drag_bounds = true;
        m_dragging = true;

        const double alt = yToAlt(event->position().y(), m_drag_bounds.plotRect, m_drag_bounds.maxAlt);
        const double tas = xToTas(event->position().x(), m_drag_bounds.plotRect, m_drag_bounds.maxTas);
        const AeroCore::HighAltitudeAirspeedState aero = AeroCore::CompressibilityModel::fromTAS(tas, alt, m_delta_isa_c);

        setOperatingState(alt, aero, m_delta_isa_c);
        emit pointSelected(m_altitude_ft, aero.cas_kts, aero.tas_kts);
    }
}

void FlightEnvelopeWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && m_has_drag_bounds) {
        m_drag_bounds.plotRect = computePlotRect();

        const double alt = yToAlt(event->position().y(), m_drag_bounds.plotRect, m_drag_bounds.maxAlt);
        const double tas = xToTas(event->position().x(), m_drag_bounds.plotRect, m_drag_bounds.maxTas);
        const AeroCore::HighAltitudeAirspeedState aero = AeroCore::CompressibilityModel::fromTAS(tas, alt, m_delta_isa_c);

        setOperatingState(alt, aero, m_delta_isa_c);
        emit pointSelected(m_altitude_ft, aero.cas_kts, aero.tas_kts);
    }
}

void FlightEnvelopeWidget::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    if (m_dragging) {
        m_dragging = false;
        m_has_drag_bounds = false;
        update();
    }
}
