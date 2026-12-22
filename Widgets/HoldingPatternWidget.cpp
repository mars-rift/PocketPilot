#include "HoldingPatternWidget.h"
#include "../AeroCore/UnitConverter.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

using AeroCore::PI;
using AeroCore::DEG2RAD;

HoldingPatternWidget::HoldingPatternWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(320, 260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_result = AeroCore::NavigationCore::calculateHoldingEntry(180.0, 0.0, true);
}

void HoldingPatternWidget::setHoldingState(const AeroCore::HoldingPatternResult& result)
{
    m_result = result;
    update();
}

void HoldingPatternWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.fillRect(rect(), QColor(16, 20, 26));

    const double bottomBarH = 34.0;
    const double availH = height() - bottomBarH;
    const double size = std::min(static_cast<double>(width()), availH);
    const double radius = std::max(70.0, (size / 2.0) - 24.0);
    const QPointF center(width() / 2.0, availH / 2.0);

    // Compass rose background
    p.setPen(QPen(QColor(50, 65, 82), 1.8));
    p.setBrush(QColor(22, 28, 38));
    p.drawEllipse(center, radius, radius);

    // Draw FAA/ICAO Sectors (where aircraft approaches FROM = heading + 180°)
    const QRectF sectorRect(center.x() - radius, center.y() - radius, radius * 2.0, radius * 2.0);
    auto drawSectorWedge = [&](double fromBearingStartDeg, double cwSpanDeg, const QColor& fillCol) {
        const int qtStart = static_cast<int>(std::round((90.0 - fromBearingStartDeg) * 16.0));
        const int qtSpan = static_cast<int>(std::round(-cwSpanDeg * 16.0));
        p.setPen(Qt::NoPen);
        p.setBrush(fillCol);
        p.drawPie(sectorRect, qtStart, qtSpan);
    };

    const double ic = m_result.inbound_course_deg;
    if (m_result.is_standard_right) {
        // Direct: approach from [IC+110 .. IC+290]
        drawSectorWedge(ic + 110.0, 180.0, QColor(0, 255, 157, 24));
        // Teardrop: approach from [IC+290 .. IC+360]
        drawSectorWedge(ic + 290.0, 70.0, QColor(255, 170, 0, 32));
        // Parallel: approach from [IC .. IC+110]
        drawSectorWedge(ic, 110.0, QColor(255, 96, 128, 32));
    } else {
        // Direct: approach from [IC+70 .. IC+250]
        drawSectorWedge(ic + 70.0, 180.0, QColor(0, 255, 157, 24));
        // Parallel: approach from [IC+250 .. IC+360]
        drawSectorWedge(ic + 250.0, 110.0, QColor(255, 96, 128, 32));
        // Teardrop: approach from [IC .. IC+70]
        drawSectorWedge(ic, 70.0, QColor(255, 170, 0, 32));
    }

    // Sector dividing lines (70° line and outbound/inbound axis)
    auto drawRadialLine = [&](double bearingDeg, const QColor& col) {
        const double rad = (bearingDeg - 90.0) * DEG2RAD;
        p.setPen(QPen(col, 1.0, Qt::DashLine));
        p.drawLine(center, QPointF(center.x() + radius * std::cos(rad), center.y() + radius * std::sin(rad)));
    };
    if (m_result.is_standard_right) {
        drawRadialLine(ic + 110.0, QColor(140, 165, 195, 130));
        drawRadialLine(ic + 290.0, QColor(140, 165, 195, 130));
        drawRadialLine(ic, QColor(140, 165, 195, 130));
    } else {
        drawRadialLine(ic + 70.0, QColor(140, 165, 195, 130));
        drawRadialLine(ic + 250.0, QColor(140, 165, 195, 130));
        drawRadialLine(ic, QColor(140, 165, 195, 130));
    }

    // Compass ticks and N/E/S/W labels
    p.setFont(QFont("Segoe UI", 8, QFont::Bold));
    for (int deg = 0; deg < 360; deg += 30) {
        const double rad = (deg - 90.0) * DEG2RAD;
        const bool card = (deg % 90 == 0);
        p.setPen(QPen(card ? QColor(0, 210, 255) : QColor(110, 130, 155), card ? 1.8 : 1.0));
        p.drawLine(QPointF(center.x() + radius * std::cos(rad), center.y() + radius * std::sin(rad)),
                   QPointF(center.x() + (radius - (card ? 10.0 : 6.0)) * std::cos(rad),
                           center.y() + (radius - (card ? 10.0 : 6.0)) * std::sin(rad)));
    }
    p.setPen(QColor(0, 210, 255));
    p.drawText(QRectF(center.x() - 10, center.y() - radius - 17, 20, 15), Qt::AlignCenter, "N");
    p.drawText(QRectF(center.x() + radius + 3, center.y() - 8, 18, 16), Qt::AlignCenter, "E");
    p.drawText(QRectF(center.x() - 10, center.y() + radius + 2, 20, 15), Qt::AlignCenter, "S");
    p.drawText(QRectF(center.x() - radius - 21, center.y() - 8, 18, 16), Qt::AlignCenter, "W");

    // Holding Pattern Racetrack & Aircraft Approach in inbound-aligned frame
    p.save();
    p.translate(center);
    p.rotate(ic);

    const double side = m_result.is_standard_right ? 1.0 : -1.0; // +X right of inbound, -X left
    const double holdW = radius * 0.34;
    const double holdL = radius * 0.56;

    // Racetrack outline
    QPainterPath racePath;
    racePath.moveTo(0.0, holdL);
    racePath.lineTo(0.0, 0.0);
    // Turn onto outbound at fix
    if (m_result.is_standard_right) {
        racePath.arcTo(QRectF(0.0, -holdW / 2.0, holdW, holdW), 180.0, -180.0);
    } else {
        racePath.arcTo(QRectF(-holdW, -holdW / 2.0, holdW, holdW), 0.0, 180.0);
    }
    racePath.lineTo(side * holdW, holdL);
    // Inbound turn
    if (m_result.is_standard_right) {
        racePath.arcTo(QRectF(0.0, holdL - holdW / 2.0, holdW, holdW), 0.0, -180.0);
    } else {
        racePath.arcTo(QRectF(-holdW, holdL - holdW / 2.0, holdW, holdW), 180.0, 180.0);
    }

    p.setPen(QPen(QColor(0, 210, 255, 190), 2.2));
    p.setBrush(QColor(0, 210, 255, 18));
    p.drawPath(racePath);

    // Bold Inbound Course leg & arrow pointing toward fix (0,0)
    p.setPen(QPen(QColor(0, 255, 200), 2.8));
    p.drawLine(QPointF(0.0, holdL), QPointF(0.0, 8.0));
    QPolygonF inArrow;
    inArrow << QPointF(0.0, 6.0) << QPointF(-4.5, 15.0) << QPointF(4.5, 15.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 255, 200));
    p.drawPolygon(inArrow);

    // Recommended Entry Path Preview (dashed highlighted maneuver)
    QColor entryColor(0, 255, 157);
    if (m_result.entry_type == AeroCore::HoldingEntryType::Direct) {
        QPainterPath dirPath;
        dirPath.moveTo(0.0, 0.0);
        if (m_result.is_standard_right) {
            dirPath.arcTo(QRectF(0.0, -holdW / 2.0, holdW, holdW), 180.0, -180.0);
        } else {
            dirPath.arcTo(QRectF(-holdW, -holdW / 2.0, holdW, holdW), 0.0, 180.0);
        }
        dirPath.lineTo(side * holdW, holdL * 0.85);
        p.setPen(QPen(entryColor, 2.2, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(dirPath);
    } else if (m_result.entry_type == AeroCore::HoldingEntryType::Teardrop) {
        entryColor = QColor(255, 170, 0);
        // 30° Teardrop leg into holding side
        const double tearLen = holdL * 0.92;
        const double tearX = side * tearLen * std::sin(30.0 * DEG2RAD);
        const double tearY = tearLen * std::cos(30.0 * DEG2RAD);
        QPainterPath tearPath;
        tearPath.moveTo(0.0, 0.0);
        tearPath.lineTo(tearX, tearY);
        tearPath.quadTo(side * holdW * 0.95, holdL + holdW * 0.45, 0.0, holdL * 0.85);
        p.setPen(QPen(entryColor, 2.2, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(tearPath);
    } else if (m_result.entry_type == AeroCore::HoldingEntryType::Parallel) {
        entryColor = QColor(255, 96, 128);
        // Parallel outbound on NON-holding side (-side) then turn >180° into holding side
        const double parX = -side * holdW * 0.42;
        const double parLen = holdL * 0.88;
        QPainterPath parPath;
        parPath.moveTo(0.0, 0.0);
        parPath.lineTo(parX, parLen);
        parPath.cubicTo(parX, holdL + holdW * 0.55, side * holdW * 0.65, holdL + holdW * 0.55, 0.0, holdL * 0.72);
        p.setPen(QPen(entryColor, 2.2, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(parPath);
    }

    // Aircraft Approach Vector (flying along aircraft_heading_deg into fix)
    const double relHdgRad = (m_result.aircraft_heading_deg - ic) * DEG2RAD;
    const QPointF dirVec(std::sin(relHdgRad), -std::cos(relHdgRad));
    const QPointF acStart = -dirVec * (radius * 0.82);
    const QPointF acMid = -dirVec * (radius * 0.52);

    p.setPen(QPen(entryColor, 2.4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(acStart, QPointF(0.0, 0.0));

    // Aircraft symbol along approach track
    p.save();
    p.translate(acMid);
    p.rotate(m_result.aircraft_heading_deg - ic);
    QPainterPath acSym;
    acSym.moveTo(0, -8);
    acSym.lineTo(6, 5);
    acSym.lineTo(0, 2);
    acSym.lineTo(-6, 5);
    acSym.closeSubpath();
    p.setPen(QPen(QColor(255, 255, 255), 1.0));
    p.setBrush(entryColor);
    p.drawPath(acSym);
    p.restore();

    p.restore();

    // Center Holding Fix Triangle Symbol
    QPolygonF fixTri;
    fixTri << QPointF(center.x(), center.y() - 6.0)
           << QPointF(center.x() - 5.5, center.y() + 4.5)
           << QPointF(center.x() + 5.5, center.y() + 4.5);
    p.setPen(QPen(QColor(255, 255, 255), 1.4));
    p.setBrush(QColor(0, 210, 255));
    p.drawPolygon(fixTri);

    // Top-left Sector Legend
    p.setFont(QFont("Segoe UI", 7, QFont::Bold));
    p.setPen(QColor(0, 255, 157));
    p.drawText(QRectF(10, 6, 95, 14), Qt::AlignLeft, "■ DIRECT (180°)");
    p.setPen(QColor(255, 170, 0));
    p.drawText(QRectF(10, 20, 105, 14), Qt::AlignLeft, "■ TEARDROP (70°)");
    p.setPen(QColor(255, 96, 128));
    p.drawText(QRectF(10, 34, 105, 14), Qt::AlignLeft, "■ PARALLEL (110°)");

    // Bottom Summary Pill
    const QString inStr = QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_result.inbound_course_deg));
    const QString outStr = QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_result.outbound_heading_deg));
    QString summary = QString("INB %1 | OUT %2 | %3")
        .arg(inStr)
        .arg(outStr)
        .arg(m_result.is_standard_right ? "RIGHT TURNS" : "LEFT TURNS");
    if (m_result.entry_type == AeroCore::HoldingEntryType::Teardrop) {
        summary += QString(" | TEAR %1").arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_result.teardrop_heading_deg)));
    }

    const QRectF barRect(10, height() - 30, width() - 20, 24);
    p.setPen(QPen(QColor(40, 52, 70), 1));
    p.setBrush(QColor(20, 26, 36, 235));
    p.drawRoundedRect(barRect, 4, 4);
    p.setPen(QColor(0, 220, 255));
    p.setFont(QFont("Segoe UI", 8, QFont::Bold));
    p.drawText(barRect, Qt::AlignCenter, summary);
}
