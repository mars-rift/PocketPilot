#include "WindTriangleWidget.h"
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

WindTriangleWidget::WindTriangleWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(340, 340);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, QOverload<>::of(&QWidget::update));
    m_result = AeroCore::NavigationCore::solveWindTriangle(m_true_course_deg, m_tas_kts, m_wind_dir_deg, m_wind_speed_kts);
}

void WindTriangleWidget::setParameters(double true_course_deg, double tas_kts, double wind_dir_deg, double wind_speed_kts)
{
    m_true_course_deg = true_course_deg;
    m_tas_kts = tas_kts;
    m_wind_dir_deg = wind_dir_deg;
    m_wind_speed_kts = wind_speed_kts;
    m_result = AeroCore::NavigationCore::solveWindTriangle(
        m_true_course_deg, m_tas_kts, m_wind_dir_deg, m_wind_speed_kts, m_result.magnetic_variation_deg);
    update();
}

void WindTriangleWidget::setResult(const AeroCore::WindTriangleResult& result)
{
    m_result = result;
    m_true_course_deg = result.true_course_deg;
    m_tas_kts = result.true_airspeed_kts;
    m_wind_dir_deg = result.wind_dir_deg;
    m_wind_speed_kts = result.wind_speed_kts;
    update();
}

void WindTriangleWidget::drawCompassRose(QPainter& p, const QPointF& center, double radius)
{
    p.save();
    const auto& pal = ThemeManager::currentPalette();

    QRadialGradient bgGrad(center, radius);
    bgGrad.setColorAt(0.0, ThemePalette::color(pal.plotInnerGradCenter));
    bgGrad.setColorAt(0.75, ThemePalette::color(pal.plotInnerGradMid));
    bgGrad.setColorAt(1.0, ThemePalette::color(pal.plotInnerGradEdge));
    p.setBrush(bgGrad);
    p.setPen(QPen(ThemePalette::color(pal.plotFrame), 2));
    p.drawEllipse(center, radius, radius);

    p.setPen(QPen(ThemePalette::color(pal.primary, 42), 4));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(center, radius - 1.0, radius - 1.0);

    p.setPen(QPen(ThemePalette::color(pal.plotGrid, 130), 1, Qt::DashLine));
    p.drawLine(QPointF(center.x() - radius, center.y()), QPointF(center.x() + radius, center.y()));
    p.drawLine(QPointF(center.x(), center.y() - radius), QPointF(center.x(), center.y() + radius));

    const QFont labelFont("Segoe UI", 8, QFont::Bold);
    p.setFont(labelFont);

    for (int deg = 0; deg < 360; deg += 5) {
        const double rad = (deg - 90.0) * DEG2RAD;
        const double cosA = std::cos(rad);
        const double sinA = std::sin(rad);

        const bool isMajor = (deg % 30 == 0);
        const bool isCardinal = (deg % 90 == 0);
        const bool isTen = (deg % 10 == 0);

        const double tickLen = isCardinal ? 12.0 : (isMajor ? 9.0 : (isTen ? 6.0 : 3.0));
        const QColor tickColor = isCardinal
            ? ThemePalette::color(pal.primary)
            : (isMajor ? ThemePalette::color(pal.textLabel) : ThemePalette::color(pal.plotFrame));

        p.setPen(QPen(tickColor, isCardinal ? 2.0 : 1.0));
        p.drawLine(QPointF(center.x() + radius * cosA, center.y() + radius * sinA),
                   QPointF(center.x() + (radius - tickLen) * cosA, center.y() + (radius - tickLen) * sinA));

        if (isMajor) {
            QString txt;
            if (deg == 0) txt = "N";
            else if (deg == 90) txt = "E";
            else if (deg == 180) txt = "S";
            else if (deg == 270) txt = "W";
            else txt = QString::number(deg / 10);

            const double labelRadius = radius - 21.0;
            p.setPen(isCardinal ? ThemePalette::color(pal.primary) : ThemePalette::color(pal.textMuted));
            p.drawText(QRectF(center.x() + labelRadius * cosA - 12.0,
                              center.y() + labelRadius * sinA - 8.0, 24.0, 16.0),
                       Qt::AlignCenter, txt);
        }
    }

    p.restore();
}

void WindTriangleWidget::drawSpeedRings(QPainter& p, const QPointF& center, double radius, double maxSpeed, double scale)
{
    p.save();
    const auto& pal = ThemeManager::currentPalette();

    double step = 50.0;
    if (maxSpeed <= 30.0) step = 5.0;
    else if (maxSpeed <= 60.0) step = 10.0;
    else if (maxSpeed <= 120.0) step = 20.0;
    else if (maxSpeed <= 260.0) step = 50.0;
    else if (maxSpeed <= 550.0) step = 100.0;
    else step = 150.0;

    p.setFont(QFont("Segoe UI", 7, QFont::Bold));

    for (double spd = step; spd < maxSpeed * 0.95; spd += step) {
        const double r = spd * scale;
        if (r >= radius - 26.0) break;

        p.setPen(QPen(ThemePalette::color(pal.plotGrid, 150), 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(center, r, r);

        p.setPen(ThemePalette::color(pal.textMuted, 210));
        p.drawText(QRectF(center.x() - 30.0, center.y() - r - 8.0, 60.0, 16.0),
                   Qt::AlignCenter, QString("%1 KT").arg(static_cast<int>(spd)));
    }

    p.restore();
}

void WindTriangleWidget::drawVector(QPainter& p, const QPointF& start, const QPointF& end, const QColor& color, double width)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto& pal = ThemeManager::currentPalette();

    const double len = std::hypot(end.x() - start.x(), end.y() - start.y());
    if (len < 1.0) {
        p.restore();
        return;
    }

    p.setPen(QPen(QColor(color.red(), color.green(), color.blue(), 45), width + 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(start, end);

    p.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(start, end);

    const double angle = std::atan2(end.y() - start.y(), end.x() - start.x());
    const double arrowSize = std::min(std::max(width * 3.6, 10.0), len * 0.6);

    const QPointF p1 = end - QPointF(arrowSize * std::cos(angle - PI / 6.0), arrowSize * std::sin(angle - PI / 6.0));
    const QPointF p2 = end - QPointF(arrowSize * std::cos(angle + PI / 6.0), arrowSize * std::sin(angle + PI / 6.0));

    QPolygonF arrowHead;
    arrowHead << end << p1 << p2;
    p.setBrush(color);
    p.drawPolygon(arrowHead);

    p.setPen(QPen(ThemePalette::color(pal.plotOuterBg), 1.5));
    p.setBrush(color);
    p.drawEllipse(end, 3.5, 3.5);

    p.restore();
}

void WindTriangleWidget::drawAvionicsBadge(
    QPainter& p,
    const QPointF& anchor,
    const QPointF& outwardDir,
    double offsetDist,
    const QString& line1,
    const QString& line2,
    const QColor& color)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto& pal = ThemeManager::currentPalette();

    const QFont fontTitle("Segoe UI", 8, QFont::Bold);
    const QFont fontSub("Segoe UI", 8, QFont::DemiBold);
    const QFontMetrics fmTitle(fontTitle);
    const QFontMetrics fmSub(fontSub);

    const int w1 = fmTitle.horizontalAdvance(line1);
    const int w2 = line2.isEmpty() ? 0 : fmSub.horizontalAdvance(line2);
    const int badgeWidth = std::max(w1, w2) + 18;
    const int badgeHeight = line2.isEmpty() ? 22 : 36;

    QPointF badgeCenter = anchor + outwardDir * offsetDist;
    QRectF badgeRect(badgeCenter.x() - badgeWidth / 2.0, badgeCenter.y() - badgeHeight / 2.0, badgeWidth, badgeHeight);

    if (badgeRect.left() < 8.0) badgeRect.moveLeft(8.0);
    if (badgeRect.right() > width() - 8.0) badgeRect.moveRight(width() - 8.0);
    if (badgeRect.top() < 38.0) badgeRect.moveTop(38.0);
    if (badgeRect.bottom() > height() - 34.0) badgeRect.moveBottom(height() - 34.0);

    badgeCenter = badgeRect.center();

    p.setPen(QPen(QColor(color.red(), color.green(), color.blue(), 140), 1.0, Qt::DashLine));
    p.drawLine(anchor, badgeCenter);

    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(anchor, 2.5, 2.5);

    p.setPen(QPen(QColor(color.red(), color.green(), color.blue(), 210), 1.2));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 245));
    p.drawRoundedRect(badgeRect, 4.0, 4.0);

    QRectF accentBar(badgeRect.left() + 2, badgeRect.top() + 4, 3, badgeRect.height() - 8);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawRoundedRect(accentBar, 1.5, 1.5);

    if (line2.isEmpty()) {
        p.setFont(fontTitle);
        p.setPen(color);
        p.drawText(badgeRect, Qt::AlignCenter, line1);
    } else {
        QRectF r1(badgeRect.left() + 6, badgeRect.top() + 3, badgeRect.width() - 8, 15);
        QRectF r2(badgeRect.left() + 6, badgeRect.top() + 17, badgeRect.width() - 8, 15);

        p.setFont(fontTitle);
        p.setPen(color);
        p.drawText(r1, Qt::AlignCenter, line1);

        p.setFont(fontSub);
        p.setPen(ThemePalette::color(pal.textPrimary));
        p.drawText(r2, Qt::AlignCenter, line2);
    }

    p.restore();
}

void WindTriangleWidget::drawAircraftSymbol(QPainter& p, const QPointF& center, double heading_deg)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto& pal = ThemeManager::currentPalette();
    p.translate(center);
    p.rotate(heading_deg);

    p.setPen(QPen(ThemePalette::color(pal.primary, 185), 1.5));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 225));
    p.drawEllipse(QPointF(0, 0), 7.0, 7.0);

    QPainterPath acPath;
    acPath.moveTo(0, -11.0);
    acPath.lineTo(1.5, -3.0);
    acPath.lineTo(8.5, 2.0);
    acPath.lineTo(8.5, 3.5);
    acPath.lineTo(1.5, 2.0);
    acPath.lineTo(1.5, 7.0);
    acPath.lineTo(4.5, 9.5);
    acPath.lineTo(4.5, 10.5);
    acPath.lineTo(0.0, 9.0);
    acPath.lineTo(-4.5, 10.5);
    acPath.lineTo(-4.5, 9.5);
    acPath.lineTo(-1.5, 7.0);
    acPath.lineTo(-1.5, 2.0);
    acPath.lineTo(-8.5, 3.5);
    acPath.lineTo(-8.5, 2.0);
    acPath.lineTo(-1.5, -3.0);
    acPath.closeSubpath();

    p.setPen(QPen(ThemePalette::color(pal.primary), 1.0));
    p.setBrush(ThemePalette::color(pal.aircraftFill));
    p.drawPath(acPath);

    p.setPen(Qt::NoPen);
    p.setBrush(ThemePalette::color(pal.primary));
    p.drawEllipse(QPointF(0, 0), 2.5, 2.5);

    p.restore();
}

void WindTriangleWidget::drawBottomLegend(QPainter& p, const QRect& widgetRect)
{
    p.save();
    const auto& pal = ThemeManager::currentPalette();
    const int legWidth = std::min(widgetRect.width() - 20, 390);
    const QRectF legRect((widgetRect.width() - legWidth) / 2.0, widgetRect.height() - 28, legWidth, 22);
    p.setPen(QPen(ThemePalette::color(pal.plotFrame, 195), 1.0));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 232));
    p.drawRoundedRect(legRect, 4, 4);

    p.setFont(QFont("Segoe UI", 7, QFont::Bold));
    const double segW = legWidth / 4.0;
    p.setPen(ThemePalette::color(pal.vecHeading));
    p.drawText(QRectF(legRect.left(), legRect.top(), segW, 22), Qt::AlignCenter, "■ HDG/TAS");
    p.setPen(ThemePalette::color(pal.vecTrack));
    p.drawText(QRectF(legRect.left() + segW, legRect.top(), segW, 22), Qt::AlignCenter, "■ TRK/GS");
    p.setPen(ThemePalette::color(pal.vecWind));
    p.drawText(QRectF(legRect.left() + 2 * segW, legRect.top(), segW, 22), Qt::AlignCenter, "■ WIND");
    p.setPen(ThemePalette::color(pal.textMuted));
    p.drawText(QRectF(legRect.left() + 3 * segW, legRect.top(), segW, 22), Qt::AlignCenter, "Drag: TC | ⇧: Wnd");
    p.restore();
}

void WindTriangleWidget::drawHUDOverlays(QPainter& p, const QRect& widgetRect)
{
    p.save();
    const auto& pal = ThemeManager::currentPalette();
    p.setFont(QFont("Segoe UI", 8, QFont::Bold));
    const QFontMetrics fm(p.font());

    // Top-Left Badge: WCA
    const QString wcaDir = (m_result.wind_correction_angle_deg < -0.05) ? "LEFT"
        : ((m_result.wind_correction_angle_deg > 0.05) ? "RIGHT" : "ZERO");
    const QString wcaStr = QString("WCA: %1%2° (%3)")
        .arg(m_result.wind_correction_angle_deg >= 0.0 ? "+" : "")
        .arg(m_result.wind_correction_angle_deg, 0, 'f', 1)
        .arg(wcaDir);

    const int wcaWidth = fm.horizontalAdvance(wcaStr) + 18;
    const QRectF wcaRect(10, 10, wcaWidth, 24);
    p.setPen(QPen(ThemePalette::color(pal.vecHeading, 175), 1.0));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 232));
    p.drawRoundedRect(wcaRect, 4, 4);
    p.setPen(ThemePalette::color(pal.vecHeading));
    p.drawText(wcaRect, Qt::AlignCenter, wcaStr);

    // Top-Right Badge: Wind Components or CALM
    QString windCompStr;
    if (m_wind_speed_kts < 0.05) {
        windCompStr = "CALM WIND (0 kt)";
    } else {
        windCompStr = QString("%1 %2 kt | %3 %4 kt")
            .arg(m_result.headwind_kts >= 0.0 ? "HW" : "TW")
            .arg(std::abs(m_result.headwind_kts), 0, 'f', 1)
            .arg(m_result.crosswind_kts >= 0.0 ? "R-XW" : "L-XW")
            .arg(std::abs(m_result.crosswind_kts), 0, 'f', 1);
    }

    const int windCompWidth = fm.horizontalAdvance(windCompStr) + 18;
    const QRectF windCompRect(widgetRect.width() - windCompWidth - 10, 10, windCompWidth, 24);
    p.setPen(QPen(ThemePalette::color(pal.vecWind, 175), 1.0));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 232));
    p.drawRoundedRect(windCompRect, 4, 4);
    p.setPen(ThemePalette::color(pal.vecWind));
    p.drawText(windCompRect, Qt::AlignCenter, windCompStr);

    p.restore();
    drawBottomLegend(p, widgetRect);
}

void WindTriangleWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto& pal = ThemeManager::currentPalette();

    p.fillRect(rect(), ThemePalette::color(pal.plotOuterBg));

    const int size = std::min(width(), height());
    const double radius = std::max(80.0, (size / 2.0) - 28.0);
    const QPointF center(width() / 2.0, height() / 2.0);

    drawCompassRose(p, center, radius);

    if (!m_result.valid) {
        const QString err = QString::fromStdString(m_result.error_message);
        const QFont errFont("Segoe UI", 9, QFont::Bold);
        p.setFont(errFont);
        const int errW = std::min(width() - 32, QFontMetrics(errFont).horizontalAdvance(err) + 28);
        const QRectF errRect(center.x() - errW / 2.0, center.y() - 22.0, errW, 44.0);
        p.setPen(QPen(ThemePalette::color(pal.warnBannerBorder, 215), 1.5));
        p.setBrush(ThemePalette::color(pal.warnBannerDangerBg, 235));
        p.drawRoundedRect(errRect, 6, 6);
        p.setPen(ThemePalette::color(pal.warnBannerText));
        p.drawText(errRect, Qt::AlignCenter | Qt::TextWordWrap, err);
        drawBottomLegend(p, rect());
        return;
    }

    const double maxSpeed = std::max({m_tas_kts, m_result.ground_speed_kts, 20.0}) * 1.15 + m_wind_speed_kts * 0.25;
    const double scale = (radius * 0.82) / maxSpeed;

    drawSpeedRings(p, center, radius, maxSpeed, scale);

    // Vector 1: Aircraft Heading & TAS
    const double th_rad = (m_result.true_heading_deg - 90.0) * DEG2RAD;
    const QPointF p_air(center.x() + m_tas_kts * scale * std::cos(th_rad),
                        center.y() + m_tas_kts * scale * std::sin(th_rad));

    // Vector 2: Wind Vector (blowing TO wind_dir + 180°)
    const double wind_to_rad = (m_wind_dir_deg + 180.0 - 90.0) * DEG2RAD;
    const QPointF p_ground(p_air.x() + m_wind_speed_kts * scale * std::cos(wind_to_rad),
                           p_air.y() + m_wind_speed_kts * scale * std::sin(wind_to_rad));

    p.setPen(QPen(ThemePalette::color(pal.plotFrame, 100), 1.0, Qt::DotLine));
    p.drawLine(center, p_air);
    if (m_wind_speed_kts >= 0.05) {
        p.drawLine(p_air, p_ground);
        p.drawLine(center, p_ground);
    }

    const QColor hdgColor = ThemePalette::color(pal.vecHeading);
    const QColor trkColor = ThemePalette::color(pal.vecTrack);
    const QColor wndColor = ThemePalette::color(pal.vecWind);

    drawVector(p, center, p_air, hdgColor, 2.8);
    if (m_wind_speed_kts >= 0.05) {
        drawVector(p, p_air, p_ground, wndColor, 2.4);
    }
    drawVector(p, center, p_ground, trkColor, 3.2);

    // Outward Badge Positioning
    const QPointF v_air = p_air - center;
    const double len_air = std::hypot(v_air.x(), v_air.y());
    const QPointF u_air = (len_air > 0.001) ? (v_air / len_air) : QPointF(0, -1);
    const QPointF n_air(-u_air.y(), u_air.x());

    const QPointF v_ground = p_ground - center;
    const double len_ground = std::hypot(v_ground.x(), v_ground.y());
    const QPointF u_ground = (len_ground > 0.001) ? (v_ground / len_ground) : QPointF(0, -1);
    const QPointF n_ground(-u_ground.y(), u_ground.x());

    QPointF outward_air = n_air;
    QPointF outward_ground = -n_ground;
    if (std::abs(m_result.wind_correction_angle_deg) >= 2.0) {
        const double dot_air = n_air.x() * v_ground.x() + n_air.y() * v_ground.y();
        outward_air = (dot_air > 0.0) ? (-n_air) : n_air;

        const double dot_ground = n_ground.x() * v_air.x() + n_ground.y() * v_air.y();
        outward_ground = (dot_ground > 0.0) ? (-n_ground) : n_ground;
    }

    const QString hdgStr = QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_result.true_heading_deg));
    const QString trkStr = QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_true_course_deg));

    drawAvionicsBadge(p, center + v_air * 0.42, outward_air, 28.0,
                      QString("HDG %1").arg(hdgStr),
                      QString("TAS %1 kt").arg(static_cast<int>(std::round(m_tas_kts))),
                      hdgColor);

    drawAvionicsBadge(p, center + v_ground * 0.72, outward_ground, 28.0,
                      QString("TRK %1").arg(trkStr),
                      QString("GS %1 kt").arg(static_cast<int>(std::round(m_result.ground_speed_kts))),
                      trkColor);

    if (m_wind_speed_kts >= 0.05) {
        const QPointF v_wind = p_ground - p_air;
        const double len_wind = std::hypot(v_wind.x(), v_wind.y());
        const QPointF u_wind = (len_wind > 0.001) ? (v_wind / len_wind) : QPointF(1, 0);
        const QPointF n_wind(-u_wind.y(), u_wind.x());
        const QPointF mid_wind = (p_air + p_ground) * 0.5;
        const QPointF from_center = mid_wind - center;
        const double dot_wind = n_wind.x() * from_center.x() + n_wind.y() * from_center.y();
        const QPointF outward_wind = (dot_wind < 0.0) ? (-n_wind) : n_wind;

        const QString wndStr = QString::fromStdString(AeroCore::NavigationCore::formatHeading(m_wind_dir_deg));
        drawAvionicsBadge(p, mid_wind, outward_wind, 26.0,
                          QString("WIND %1 / %2 kt").arg(wndStr).arg(static_cast<int>(std::round(m_wind_speed_kts))),
                          QString(),
                          wndColor);
    }

    drawAircraftSymbol(p, center, m_result.true_heading_deg);
    drawHUDOverlays(p, rect());
}

void WindTriangleWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const QPointF center(width() / 2.0, height() / 2.0);
        const double dx = event->position().x() - center.x();
        const double dy = event->position().y() - center.y();
        const double angleDeg = AeroCore::NavigationCore::normalizeHeading(
            std::round(AeroCore::NavigationCore::normalizeHeading((std::atan2(dy, dx) * RAD2DEG) + 90.0)));

        if (event->modifiers() & Qt::ShiftModifier) {
            m_dragging_wind = true;
            m_wind_dir_deg = angleDeg;
            setParameters(m_true_course_deg, m_tas_kts, m_wind_dir_deg, m_wind_speed_kts);
            emit windDirChanged(m_wind_dir_deg);
        } else {
            m_dragging_course = true;
            m_true_course_deg = angleDeg;
            setParameters(m_true_course_deg, m_tas_kts, m_wind_dir_deg, m_wind_speed_kts);
            emit courseChanged(m_true_course_deg);
        }
    }
}

void WindTriangleWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging_course || m_dragging_wind) {
        const QPointF center(width() / 2.0, height() / 2.0);
        const double dx = event->position().x() - center.x();
        const double dy = event->position().y() - center.y();
        const double angleDeg = AeroCore::NavigationCore::normalizeHeading(
            std::round(AeroCore::NavigationCore::normalizeHeading((std::atan2(dy, dx) * RAD2DEG) + 90.0)));

        if (m_dragging_course) {
            m_true_course_deg = angleDeg;
            setParameters(m_true_course_deg, m_tas_kts, m_wind_dir_deg, m_wind_speed_kts);
            emit courseChanged(m_true_course_deg);
        } else if (m_dragging_wind) {
            m_wind_dir_deg = angleDeg;
            setParameters(m_true_course_deg, m_tas_kts, m_wind_dir_deg, m_wind_speed_kts);
            emit windDirChanged(m_wind_dir_deg);
        }
    }
}

void WindTriangleWidget::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    m_dragging_course = false;
    m_dragging_wind = false;
}
