#include "FlightEnvelopeWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <vector>

FlightEnvelopeWidget::FlightEnvelopeWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(380, 300);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);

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
    update();
}

void FlightEnvelopeWidget::setOperatingState(double altitude_ft, double cas_kts, double delta_isa_c)
{
    m_altitude_ft = std::clamp(altitude_ft, 0.0, 60000.0);
    m_cas_kts = std::max(0.0, cas_kts);
    m_delta_isa_c = delta_isa_c;
    m_aero_state = AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
    m_has_aero_state = true;
    update();
}

void FlightEnvelopeWidget::setOperatingState(double altitude_ft, const AeroCore::HighAltitudeAirspeedState& aero, double delta_isa_c)
{
    m_altitude_ft = std::clamp(altitude_ft, 0.0, 60000.0);
    m_cas_kts = std::max(0.0, aero.cas_kts);
    m_delta_isa_c = delta_isa_c;
    m_aero_state = aero;
    m_has_aero_state = true;
    update();
}

FlightEnvelopeWidget::PlotBounds FlightEnvelopeWidget::computePlotBounds(const AeroCore::AircraftOperatingState& opState) const
{
    PlotBounds b;
    const double leftMargin = 54.0;
    const double rightMargin = 24.0;
    const double topMargin = 32.0;
    const double bottomMargin = 42.0;
    b.plotRect = QRectF(leftMargin, topMargin,
                        std::max(10.0, width() - leftMargin - rightMargin),
                        std::max(10.0, height() - topMargin - bottomMargin));

    const double baseMaxAlt = m_profile.is_piston
        ? std::max(m_profile.service_ceiling_ft + 6000.0, 20000.0)
        : std::max(m_profile.service_ceiling_ft + 7000.0, std::min(opState.coffin_corner_alt_ft + 4000.0, 65000.0));

    b.maxAlt = std::ceil(std::max(baseMaxAlt, m_altitude_ft + 2000.0) / 5000.0) * 5000.0;
    b.altStep = (b.maxAlt <= 25000.0) ? 5000 : 10000;

    // Determine peak envelope TAS up to maxAlt so both GA piston and supersonic operating points fit cleanly
    const auto samplePts = AeroCore::FlightEnvelope::generateEnvelope(m_profile, b.maxAlt, m_delta_isa_c, 24);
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
    const double raw = std::clamp(norm * max_alt, 0.0, 60000.0);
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

    const AeroCore::HighAltitudeAirspeedState& activeAero = m_has_aero_state
        ? m_aero_state
        : AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
    const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(m_profile, m_altitude_ft, activeAero, m_delta_isa_c);
    const PlotBounds b = computePlotBounds(opState);
    const QRectF& plotRect = b.plotRect;

    if (plotRect.width() < 50.0 || plotRect.height() < 50.0) return;

    p.fillRect(rect(), QColor(16, 20, 26));
    p.fillRect(plotRect, QColor(22, 27, 34));

    // Altitude Grid
    p.setFont(QFont("Segoe UI", 8));
    for (int alt = 0; alt <= static_cast<int>(b.maxAlt); alt += b.altStep) {
        const double y = altToY(alt, plotRect, b.maxAlt);
        p.setPen(QPen(QColor(40, 50, 65), 1, Qt::DashLine));
        p.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));

        p.setPen(QColor(130, 150, 175));
        const QString lbl = (alt == 0) ? "SL" : QString("FL%1").arg(alt / 100);
        p.drawText(QRectF(4.0, y - 8.0, plotRect.left() - 10.0, 16.0), Qt::AlignRight | Qt::AlignVCenter, lbl);
    }

    // Speed Grid
    for (int tas = b.tasStep; tas <= static_cast<int>(b.maxTas); tas += b.tasStep) {
        const double x = tasToX(tas, plotRect, b.maxTas);
        p.setPen(QPen(QColor(40, 50, 65), 1, Qt::DashLine));
        p.drawLine(QPointF(x, plotRect.top()), QPointF(x, plotRect.bottom()));

        p.setPen(QColor(130, 150, 175));
        p.drawText(QRectF(x - 24.0, plotRect.bottom() + 4.0, 48.0, 14.0), Qt::AlignCenter, QString("%1").arg(tas));
    }
    p.setFont(QFont("Segoe UI", 7, QFont::Bold));
    p.setPen(QColor(0, 210, 255, 200));
    p.drawText(QRectF(plotRect.left(), height() - 18.0, plotRect.width(), 16.0), Qt::AlignCenter, "TRUE AIRSPEED (TAS KT)");

    // Clip curves, fills, ceiling/crossover lines, and markers cleanly to plotRect
    p.save();
    p.setClipRect(plotRect);

    // Service Ceiling Line
    const double ceilY = altToY(m_profile.service_ceiling_ft, plotRect, b.maxAlt);
    p.setPen(QPen(QColor(255, 180, 0, 165), 1.2, Qt::DashDotLine));
    p.drawLine(QPointF(plotRect.left(), ceilY), QPointF(plotRect.right(), ceilY));
    p.setFont(QFont("Segoe UI", 8));
    p.setPen(QColor(255, 180, 0, 210));
    p.drawText(QRectF(plotRect.left() + 8.0, ceilY - 16.0, 220.0, 14.0), Qt::AlignLeft,
               QString("SERVICE CEILING (FL%1)").arg(static_cast<int>(m_profile.service_ceiling_ft / 100.0)));

    // Crossover Altitude Line (where VMO CAS meets MMO)
    if (!m_profile.is_piston && opState.crossover_alt_ft > 500.0 && opState.crossover_alt_ft < b.maxAlt - 500.0) {
        const double crossY = altToY(opState.crossover_alt_ft, plotRect, b.maxAlt);
        p.setPen(QPen(QColor(0, 210, 255, 110), 1.0, Qt::DotLine));
        p.drawLine(QPointF(plotRect.left(), crossY), QPointF(plotRect.right(), crossY));
        p.setPen(QColor(0, 210, 255, 180));
        p.drawText(QRectF(plotRect.left() + 8.0, crossY + 2.0, 220.0, 14.0), Qt::AlignLeft,
                   QString("CROSSOVER (FL%1)").arg(static_cast<int>(std::round(opState.crossover_alt_ft / 100.0))));
    }

    // Generate Envelope Curves and Bowtie-Free Shaded Polygon
    const auto points = AeroCore::FlightEnvelope::generateEnvelope(m_profile, b.maxAlt, m_delta_isa_c, 90);

    QPainterPath stallPath;
    QPainterPath limitPath;
    std::vector<QPointF> validStallPts;
    std::vector<QPointF> validLimitPts;

    for (size_t i = 0; i < points.size(); ++i) {
        const double y = altToY(points[i].altitude_ft, plotRect, b.maxAlt);
        const double xStall = tasToX(points[i].stall_tas_kts, plotRect, b.maxTas);
        const double xLimit = tasToX(points[i].speed_limit_tas_kts, plotRect, b.maxTas);

        if (i == 0) {
            stallPath.moveTo(xStall, y);
            limitPath.moveTo(xLimit, y);
        } else {
            stallPath.lineTo(xStall, y);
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
        envGrad.setColorAt(0.0, QColor(0, 255, 157, 45));
        envGrad.setColorAt(0.7, QColor(0, 210, 255, 35));
        envGrad.setColorAt(1.0, QColor(255, 180, 0, 25));
        p.setBrush(envGrad);
        p.setPen(Qt::NoPen);
        p.drawPath(polygonEnvelope);
    }

    // Stall Boundary (Red/Coral)
    p.setPen(QPen(QColor(255, 90, 90), 2.5));
    p.setBrush(Qt::NoBrush);
    p.drawPath(stallPath);

    // High-Speed Boundary (VMO/MMO) (Cyan)
    p.setPen(QPen(QColor(0, 210, 255), 2.5));
    p.drawPath(limitPath);

    // Current Operating Point & Speed Window Bracket
    const double curY = altToY(m_altitude_ft, plotRect, b.maxAlt);
    const double curX = tasToX(opState.current_tas_kts, plotRect, b.maxTas);
    const double stallX = tasToX(opState.stall_tas_kts, plotRect, b.maxTas);
    const double limitX = tasToX(opState.limit_tas_kts, plotRect, b.maxTas);

    if (!opState.is_above_coffin_corner) {
        p.setPen(QPen(QColor(255, 255, 255, 110), 2.0));
        p.drawLine(QPointF(stallX, curY), QPointF(limitX, curY));
        p.drawLine(QPointF(stallX, curY - 5.0), QPointF(stallX, curY + 5.0));
        p.drawLine(QPointF(limitX, curY - 5.0), QPointF(limitX, curY + 5.0));
    }

    QColor stateColor(0, 255, 157);
    QString bannerText;
    QColor bannerColor(180, 40, 40, 225);

    if (opState.is_in_stall) {
        stateColor = QColor(255, 60, 60);
        bannerText = "⚠ STALL REGIME (< VS1)";
    } else if (opState.is_overspeed) {
        stateColor = QColor(255, 60, 60);
        bannerText = m_profile.is_piston ? "⚠ OVERSPEED (> VNE)" : "⚠ OVERSPEED (> VMO/MMO)";
    } else if (opState.is_above_coffin_corner) {
        stateColor = QColor(255, 60, 60);
        bannerText = "⚠ ABOVE COFFIN CORNER";
    } else if (opState.is_coffin_corner_warning) {
        stateColor = QColor(255, 180, 0);
        bannerText = "⚠ COFFIN CORNER (< 30 KT)";
        bannerColor = QColor(170, 105, 10, 225);
    }

    p.setPen(QPen(QColor(255, 255, 255), 2));
    p.setBrush(stateColor);
    p.drawEllipse(QPointF(curX, curY), 7.0, 7.0);

    // Floating Operating Readout Box (dynamically sized & clamped)
    const QString stateSummary = QString("FL%1 | CAS %2 kt | TAS %3 kt | M %4 | Win %5 kt")
        .arg(static_cast<int>(std::round(m_altitude_ft / 100.0)))
        .arg(static_cast<int>(std::round(opState.current_cas_kts)))
        .arg(static_cast<int>(std::round(opState.current_tas_kts)))
        .arg(opState.current_mach, 0, 'f', 2)
        .arg(static_cast<int>(std::round(opState.total_speed_window_kts)));

    const QFont boxFont("Segoe UI", 8, QFont::Bold);
    p.setFont(boxFont);
    const int boxW = std::min(static_cast<int>(plotRect.width() - 16.0), QFontMetrics(boxFont).horizontalAdvance(stateSummary) + 18);
    const double boxY = (curY - 32.0 >= plotRect.top() + 4.0) ? (curY - 32.0) : std::min(curY + 10.0, plotRect.bottom() - 28.0);
    const QRectF boxRect(plotRect.left() + 8.0, boxY, boxW, 22.0);

    p.setPen(QPen(QColor(stateColor.red(), stateColor.green(), stateColor.blue(), 120), 1));
    p.setBrush(QColor(16, 22, 32, 235));
    p.drawRoundedRect(boxRect, 4, 4);
    p.setPen(stateColor);
    p.drawText(boxRect, Qt::AlignCenter, stateSummary);

    // Top-right Warning Banner
    if (!bannerText.isEmpty()) {
        const int warnW = std::min(static_cast<int>(plotRect.width() - 16.0), QFontMetrics(boxFont).horizontalAdvance(bannerText) + 20);
        const QRectF warnRect(plotRect.right() - warnW - 8.0, plotRect.top() + 8.0, warnW, 22.0);
        p.setPen(Qt::NoPen);
        p.setBrush(bannerColor);
        p.drawRoundedRect(warnRect, 4, 4);
        p.setPen(QColor(255, 255, 255));
        p.drawText(warnRect, Qt::AlignCenter, bannerText);
    }

    p.restore();

    // Plot Frame Border
    p.setPen(QPen(QColor(46, 58, 76), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(plotRect);

    // Header Title & Legend (elided to prevent collisions)
    const QFont titleFont("Segoe UI", 9, QFont::Bold);
    p.setFont(titleFont);
    p.setPen(QColor(220, 235, 255));
    const double legendSpace = 195.0;
    const int titleW = std::max(80, static_cast<int>(plotRect.width() - legendSpace));
    const QString titleStr = QFontMetrics(titleFont).elidedText(
        QString("ENVELOPE: %1").arg(QString::fromStdString(m_profile.name)), Qt::ElideRight, titleW);
    p.drawText(QRectF(plotRect.left(), 6.0, titleW, 20.0), Qt::AlignLeft | Qt::AlignVCenter, titleStr);

    p.setFont(QFont("Segoe UI", 8));
    p.setPen(QColor(255, 90, 90));
    p.drawText(QRectF(width() - 210.0, 6.0, 88.0, 20.0), Qt::AlignRight | Qt::AlignVCenter, "— Stall (VS1)");
    p.setPen(QColor(0, 210, 255));
    p.drawText(QRectF(width() - 118.0, 6.0, 96.0, 20.0), Qt::AlignRight | Qt::AlignVCenter, m_profile.is_piston ? "— VNE Limit" : "— VMO/MMO");
}

void FlightEnvelopeWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const AeroCore::HighAltitudeAirspeedState& activeAero = m_has_aero_state
            ? m_aero_state
            : AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
        const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(m_profile, m_altitude_ft, activeAero, m_delta_isa_c);
        const PlotBounds b = computePlotBounds(opState);
        if (!b.plotRect.contains(event->position())) return;

        m_dragging = true;
        const double alt = yToAlt(event->position().y(), b.plotRect, b.maxAlt);
        const double tas = xToTas(event->position().x(), b.plotRect, b.maxTas);
        const AeroCore::HighAltitudeAirspeedState aero = AeroCore::CompressibilityModel::fromTAS(tas, alt, m_delta_isa_c);

        setOperatingState(alt, aero, m_delta_isa_c);
        emit pointSelected(m_altitude_ft, aero.cas_kts, aero.tas_kts);
    }
}

void FlightEnvelopeWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        const AeroCore::HighAltitudeAirspeedState& activeAero = m_has_aero_state
            ? m_aero_state
            : AeroCore::CompressibilityModel::fromCAS(m_cas_kts, m_altitude_ft, m_delta_isa_c);
        const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(m_profile, m_altitude_ft, activeAero, m_delta_isa_c);
        const PlotBounds b = computePlotBounds(opState);

        const double alt = yToAlt(event->position().y(), b.plotRect, b.maxAlt);
        const double tas = xToTas(event->position().x(), b.plotRect, b.maxTas);
        const AeroCore::HighAltitudeAirspeedState aero = AeroCore::CompressibilityModel::fromTAS(tas, alt, m_delta_isa_c);

        setOperatingState(alt, aero, m_delta_isa_c);
        emit pointSelected(m_altitude_ft, aero.cas_kts, aero.tas_kts);
    }
}

void FlightEnvelopeWidget::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    m_dragging = false;
}
