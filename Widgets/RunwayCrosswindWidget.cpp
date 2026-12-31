#include "RunwayCrosswindWidget.h"
#include "ThemeManager.h"
#include "../AeroCore/UnitConverter.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>

using AeroCore::PI;
using AeroCore::DEG2RAD;
using AeroCore::RAD2DEG;

RunwayCrosswindWidget::RunwayCrosswindWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(320, 320);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, QOverload<>::of(&QWidget::update));
    m_result = AeroCore::NavigationCore::calculateRunwayWind(m_runway_number, m_wind_dir_deg, m_wind_speed_kts, m_wind_gust_kts);
}

void RunwayCrosswindWidget::setRunwayAndWind(int runway_number, double wind_dir_deg, double wind_speed_kts, double wind_gust_kts, double max_crosswind_limit)
{
    const int normalized = ((runway_number - 1) % 36 + 36) % 36 + 1;
    setRunwayExactAndWind(normalized, normalized * 10.0, wind_dir_deg, wind_speed_kts, wind_gust_kts, max_crosswind_limit);
}

void RunwayCrosswindWidget::setRunwayExactAndWind(
    int runway_number,
    double runway_heading_deg,
    double wind_dir_deg,
    double wind_speed_kts,
    double wind_gust_kts,
    double max_crosswind_limit)
{
    m_runway_number = runway_number;
    m_runway_heading_deg = runway_heading_deg;
    m_wind_dir_deg = wind_dir_deg;
    m_wind_speed_kts = wind_speed_kts;
    m_wind_gust_kts = wind_gust_kts;
    m_max_crosswind_limit = max_crosswind_limit;
    m_result = AeroCore::NavigationCore::calculateRunwayWindExact(
        m_runway_number, m_runway_heading_deg, m_wind_dir_deg, m_wind_speed_kts, m_wind_gust_kts);
    update();
}

void RunwayCrosswindWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto& pal = ThemeManager::currentPalette();

    p.fillRect(rect(), ThemePalette::color(pal.plotOuterBg));

    const QPointF center(width() / 2.0, height() / 2.0);
    const int size = std::min(width(), height());
    const double radius = std::max(80.0, (size / 2.0) - 34.0);

    // Compass circle ring
    p.setPen(QPen(ThemePalette::color(pal.plotFrame), 2));
    p.setBrush(ThemePalette::color(pal.plotCanvasBg));
    p.drawEllipse(center, radius, radius);

    // Crosshairs
    p.setPen(QPen(ThemePalette::color(pal.plotGrid, 140), 1, Qt::DashLine));
    p.drawLine(QPointF(center.x() - radius, center.y()), QPointF(center.x() + radius, center.y()));
    p.drawLine(QPointF(center.x(), center.y() - radius), QPointF(center.x(), center.y() + radius));

    // Compass degree labels N, E, S, W
    p.setFont(QFont("Segoe UI", 8, QFont::Bold));
    p.setPen(ThemePalette::color(pal.primary));
    p.drawText(QRectF(center.x() - 10, center.y() - radius - 18, 20, 16), Qt::AlignCenter, "N");
    p.drawText(QRectF(center.x() + radius + 4, center.y() - 8, 20, 16), Qt::AlignCenter, "E");
    p.drawText(QRectF(center.x() - 10, center.y() + radius + 4, 20, 16), Qt::AlignCenter, "S");
    p.drawText(QRectF(center.x() - radius - 24, center.y() - 8, 20, 16), Qt::AlignCenter, "W");

    // Draw Runway oriented at its magnetic heading
    p.save();
    p.translate(center);
    p.rotate(m_result.runway_heading_deg);

    const double rwyLen = radius * 1.44;
    const double rwyWid = 44.0;
    const QRectF rwyRect(-rwyWid / 2.0, -rwyLen / 2.0, rwyWid, rwyLen);

    p.setPen(QPen(ThemePalette::color(pal.runwayStroke), 2));
    p.setBrush(ThemePalette::color(pal.runwayFill));
    p.drawRoundedRect(rwyRect, 4, 4);

    // Centerline dashed stripes
    QVector<qreal> dashes;
    dashes << 6 << 6;
    QPen dashPen(ThemePalette::color(pal.runwayMarking, 225), 2.5);
    dashPen.setDashPattern(dashes);
    p.setPen(dashPen);
    p.drawLine(QPointF(0, -rwyLen / 2.0 + 36), QPointF(0, rwyLen / 2.0 - 36));

    // Threshold piano key stripes
    p.setPen(Qt::NoPen);
    p.setBrush(ThemePalette::color(pal.runwayMarking, 225));
    for (int i = -3; i <= 3; ++i) {
        p.drawRect(QRectF(i * 5 - 1.5, rwyLen / 2.0 - 16, 3, 10));
        p.drawRect(QRectF(i * 5 - 1.5, -rwyLen / 2.0 + 6, 3, 10));
    }

    // Runway Number at landing threshold
    p.setPen(ThemePalette::color(pal.runwayMarking));
    p.setFont(QFont("Segoe UI", 11, QFont::Bold));
    const QString rwyStr = QString("%1").arg(m_result.runway_number, 2, 10, QChar('0'));
    p.drawText(QRectF(-rwyWid / 2.0, rwyLen / 2.0 - 40, rwyWid, 22), Qt::AlignCenter, rwyStr);

    // Reciprocal Runway Number at opposite end
    int recip = (m_result.runway_number + 18) % 36;
    if (recip == 0) recip = 36;
    const QString recipStr = QString("%1").arg(recip, 2, 10, QChar('0'));
    p.save();
    p.rotate(180);
    p.drawText(QRectF(-rwyWid / 2.0, rwyLen / 2.0 - 40, rwyWid, 22), Qt::AlignCenter, recipStr);
    p.restore();

    // Aircraft silhouette centered safely away from threshold numbers
    p.setPen(QPen(ThemePalette::color(pal.primary), 1.8));
    p.setBrush(ThemePalette::color(pal.primary, 110));
    QPolygonF plane;
    plane << QPointF(0, -14) << QPointF(-15, 2) << QPointF(-4, -1) << QPointF(-4, 12)
          << QPointF(-8, 16) << QPointF(0, 14) << QPointF(8, 16) << QPointF(4, 12)
          << QPointF(4, -1) << QPointF(15, 2);
    p.drawPolygon(plane);

    p.restore();

    // Wind Arrow & Clamped Wind Badge
    const QString windDirStr = QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_result.wind_dir_deg));
    QString windLabel;
    if (m_result.wind_speed_kts < 0.05) {
        windLabel = "WIND CALM";
    } else {
        windLabel = QString("WIND %1 @ %2 KT").arg(windDirStr).arg(static_cast<int>(std::round(m_result.wind_speed_kts)));
        if (m_result.wind_gust_kts > m_result.wind_speed_kts) {
            windLabel += QString(" G%1").arg(static_cast<int>(std::round(m_result.wind_gust_kts)));
        }

        const double windRad = (m_result.wind_dir_deg - 90.0) * DEG2RAD;
        const QPointF windSource(center.x() + radius * 0.94 * std::cos(windRad),
                                 center.y() + radius * 0.94 * std::sin(windRad));

        const double arrowLen = std::clamp(m_result.wind_speed_kts * 3.0, 24.0, radius * 0.68);
        const QPointF windTip(windSource.x() - arrowLen * std::cos(windRad),
                              windSource.y() - arrowLen * std::sin(windRad));

        const QColor windCol = ThemePalette::color(pal.vecWind);
        p.setPen(QPen(windCol, 3.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(windSource, windTip);

        const double arrowAngle = windRad + PI;
        const QPointF w1 = windTip - QPointF(11.0 * std::cos(arrowAngle - PI / 6.0), 11.0 * std::sin(arrowAngle - PI / 6.0));
        const QPointF w2 = windTip - QPointF(11.0 * std::cos(arrowAngle + PI / 6.0), 11.0 * std::sin(arrowAngle + PI / 6.0));
        QPolygonF wHead;
        wHead << windTip << w1 << w2;
        p.setPen(Qt::NoPen);
        p.setBrush(windCol);
        p.drawPolygon(wHead);

        const QFont wFont("Segoe UI", 7, QFont::Bold);
        p.setFont(wFont);
        const int wLblW = QFontMetrics(wFont).horizontalAdvance(windLabel) + 14;
        QRectF wLabelRect(windSource.x() - wLblW / 2.0, windSource.y() - 11.0, wLblW, 20.0);

        if (wLabelRect.left() < 8.0) wLabelRect.moveLeft(8.0);
        if (wLabelRect.right() > width() - 8.0) wLabelRect.moveRight(width() - 8.0);
        if (wLabelRect.top() < 36.0) wLabelRect.moveTop(36.0);
        if (wLabelRect.bottom() > height() - 38.0) wLabelRect.moveBottom(height() - 38.0);

        p.setPen(QPen(ThemePalette::color(pal.vecWind, 150), 1));
        p.setBrush(ThemePalette::color(pal.plotOverlayBg, 238));
        p.drawRoundedRect(wLabelRect, 3, 3);
        p.setPen(windCol);
        p.drawText(wLabelRect, Qt::AlignCenter, windLabel);
    }

    // Evaluate BOTH steady AND peak gust crosswind against limit
    const bool hasGust = m_result.has_gust;
    const double peakXw = hasGust ? std::max(m_result.crosswind_kts, m_result.crosswind_gust_kts) : m_result.crosswind_kts;
    const bool isOverLimit = (peakXw > m_max_crosswind_limit);
    const bool isGustOnlyOver = (isOverLimit && m_result.crosswind_kts <= m_max_crosswind_limit);
    const bool isCaution = (!isOverLimit && peakXw > m_max_crosswind_limit * 0.75);

    const QColor statusColor = isOverLimit
        ? ThemePalette::color(pal.danger)
        : (isCaution ? ThemePalette::color(pal.caution) : ThemePalette::color(pal.safe));

    QString xwPart = QString("%1: %2").arg(m_result.is_left_crosswind ? "L-XW" : "R-XW").arg(m_result.crosswind_kts, 0, 'f', 1);
    if (hasGust) xwPart += QString(" (G%1)").arg(m_result.crosswind_gust_kts, 0, 'f', 1);
    xwPart += " kt";

    QString hwPart = QString("%1: %2").arg(m_result.is_tailwind ? "TAIL" : "HEAD").arg(std::abs(m_result.headwind_kts), 0, 'f', 1);
    if (hasGust) hwPart += QString(" (G%1)").arg(std::abs(m_result.headwind_gust_kts), 0, 'f', 1);
    hwPart += " kt";

    const QString rwySummary = QString("RWY %1 (%2) | %3 | %4")
        .arg(m_result.runway_number, 2, 10, QChar('0'))
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_result.runway_heading_deg)))
        .arg(xwPart)
        .arg(hwPart);

    const QRectF barRect(10, height() - 32, width() - 20, 26);
    p.setPen(QPen(ThemePalette::color(pal.plotFrame), 1));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 238));
    p.drawRoundedRect(barRect, 4, 4);

    p.setPen(statusColor);
    p.setFont(QFont("Segoe UI", 8, QFont::Bold));
    p.drawText(barRect, Qt::AlignCenter, rwySummary);

    // Top-left Crosswind / Gust Exceedance Banner
    if (isOverLimit) {
        const QString warnStr = isGustOnlyOver ? "⚠ GUST XW EXCEEDED" : "⚠ CROSSWIND EXCEEDED";
        const int warnW = QFontMetrics(p.font()).horizontalAdvance(warnStr) + 18;
        const QRectF warnRect(10, 8, warnW, 22);
        p.setPen(QPen(ThemePalette::color(pal.warnBannerBorder), 1));
        p.setBrush(ThemePalette::color(pal.warnBannerDangerBg, 232));
        p.drawRoundedRect(warnRect, 4, 4);
        p.setPen(ThemePalette::color(pal.warnBannerText));
        p.setFont(QFont("Segoe UI", 7, QFont::Bold));
        p.drawText(warnRect, Qt::AlignCenter, warnStr);
    }

    // Top-right Tailwind Caution Banner
    if (m_result.is_tailwind && std::abs(m_result.headwind_kts) > 0.5) {
        const QString twStr = "⚠ TAILWIND COMPONENT";
        const QFont twFont("Segoe UI", 7, QFont::Bold);
        p.setFont(twFont);
        const int twW = QFontMetrics(twFont).horizontalAdvance(twStr) + 16;
        const QRectF twRect(width() - twW - 10, 8, twW, 22);
        p.setPen(QPen(ThemePalette::color(pal.caution), 1));
        p.setBrush(ThemePalette::color(pal.warnBannerCautionBg, 230));
        p.drawRoundedRect(twRect, 4, 4);
        p.setPen(ThemePalette::color(pal.warnBannerText));
        p.drawText(twRect, Qt::AlignCenter, twStr);
    }
}

void RunwayCrosswindWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging_wind = true;
        const QPointF center(width() / 2.0, height() / 2.0);
        const double dx = event->position().x() - center.x();
        const double dy = event->position().y() - center.y();
        const double deg = AeroCore::NavigationCore::normalizeHeading(
            std::round(AeroCore::NavigationCore::normalizeHeading((std::atan2(dy, dx) * RAD2DEG) + 90.0)));
        setRunwayExactAndWind(m_runway_number, m_runway_heading_deg, deg, m_wind_speed_kts, m_wind_gust_kts, m_max_crosswind_limit);
        emit windDirChanged(m_wind_dir_deg);
    }
}

void RunwayCrosswindWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging_wind) {
        const QPointF center(width() / 2.0, height() / 2.0);
        const double dx = event->position().x() - center.x();
        const double dy = event->position().y() - center.y();
        const double deg = AeroCore::NavigationCore::normalizeHeading(
            std::round(AeroCore::NavigationCore::normalizeHeading((std::atan2(dy, dx) * RAD2DEG) + 90.0)));
        setRunwayExactAndWind(m_runway_number, m_runway_heading_deg, deg, m_wind_speed_kts, m_wind_gust_kts, m_max_crosswind_limit);
        emit windDirChanged(m_wind_dir_deg);
    }
}

void RunwayCrosswindWidget::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    m_dragging_wind = false;
}
