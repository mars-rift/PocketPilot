#include "E6BCircularWidget.h"
#include "ThemeManager.h"
#include "../AeroCore/NavigationCore.h"
#include "../AeroCore/UnitConverter.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

using AeroCore::PI;
using AeroCore::DEG2RAD;
using AeroCore::RAD2DEG;

namespace {
constexpr double MIN_RATE_VALUE = 1.0;
constexpr double MAX_RATE_VALUE = 100000.0;
constexpr double MIN_TIME_MIN = 0.1;
constexpr double MAX_TIME_MIN = 6000.0;
} // namespace

E6BCircularWidget::E6BCircularWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(380, 380);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, QOverload<>::of(&QWidget::update));
    setSpeedRate(150.0); // Default 150 kts (rate arrow 60 aligned with 15)
    setCursorTimeMinutes(60.0);
}

double E6BCircularWidget::normalizeToDecade(double val)
{
    if (!std::isfinite(val) || val <= 0.0) return 10.0;
    while (val >= 100.0) val /= 10.0;
    while (val < 10.0) val *= 10.0;
    return val;
}

double E6BCircularWidget::valueToAngle(double val) const
{
    // Logarithmic scale: 10 to 100 maps to -90 deg (12 o'clock) through 270 deg clockwise
    if (val < 10.0) val = 10.0;
    if (val > 100.0) val = 100.0;
    const double logFrac = std::log10(val / 10.0);
    return logFrac * 360.0 - 90.0;
}

double E6BCircularWidget::angleToValue(double angle_deg) const
{
    double norm = std::fmod(angle_deg + 90.0, 360.0);
    if (norm < 0.0) norm += 360.0;
    const double logFrac = norm / 360.0;
    return 10.0 * std::pow(10.0, logFrac);
}

void E6BCircularWidget::syncRotationFromRate()
{
    const double baseVal = normalizeToDecade(m_rate_value);
    const double targetOuterAngle = valueToAngle(baseVal);
    const double rateArrowInnerAngle = valueToAngle(60.0);
    m_inner_rotation_deg = targetOuterAngle - rateArrowInnerAngle;
}

void E6BCircularWidget::syncCursorAngleFromTime()
{
    const double innerBase = normalizeToDecade(m_cursor_time_min);
    m_cursor_angle_deg = valueToAngle(innerBase) + m_inner_rotation_deg;
}

void E6BCircularWidget::rotateRateByDegrees(double delta_deg)
{
    if (!std::isfinite(delta_deg) || std::abs(delta_deg) < 1e-9) return;
    // On a circular logarithmic scale, 360° corresponds to exactly one decade (factor of 10)
    const double factor = std::pow(10.0, delta_deg / 360.0);
    m_rate_value = std::clamp(m_rate_value * factor, MIN_RATE_VALUE, MAX_RATE_VALUE);
    m_cursor_time_min = std::clamp(m_cursor_time_min / factor, MIN_TIME_MIN, MAX_TIME_MIN);
    syncRotationFromRate();
}

void E6BCircularWidget::rotateCursorByDegrees(double delta_deg)
{
    if (!std::isfinite(delta_deg) || std::abs(delta_deg) < 1e-9) return;
    const double factor = std::pow(10.0, delta_deg / 360.0);
    m_cursor_time_min = std::clamp(m_cursor_time_min * factor, MIN_TIME_MIN, MAX_TIME_MIN);
    syncCursorAngleFromTime();
}

double E6BCircularWidget::currentOuterValue() const
{
    return angleToValue(m_cursor_angle_deg);
}

double E6BCircularWidget::currentInnerMinutes() const
{
    return angleToValue(m_cursor_angle_deg - m_inner_rotation_deg);
}

double E6BCircularWidget::currentScaledOuterValue() const
{
    // Exact distance/fuel corresponding to m_rate_value (per 60 min) over continuous m_cursor_time_min
    return m_rate_value * (m_cursor_time_min / 60.0);
}

void E6BCircularWidget::emitCursorValues()
{
    emit cursorChanged(currentOuterValue(), m_cursor_time_min);
}

void E6BCircularWidget::setSpeedRate(double speed_kts)
{
    if (std::isfinite(speed_kts) && speed_kts > 0.0) {
        m_rate_value = std::clamp(speed_kts, MIN_RATE_VALUE, MAX_RATE_VALUE);
    } else {
        m_rate_value = 10.0;
    }
    syncRotationFromRate();
    syncCursorAngleFromTime();
    update();
    emit rateChanged(m_rate_value);
    emitCursorValues();
}

void E6BCircularWidget::setHairlineCursor(double outer_val)
{
    const double val = normalizeToDecade(outer_val);
    m_cursor_angle_deg = valueToAngle(val);
    m_cursor_time_min = std::clamp(currentInnerMinutes(), MIN_TIME_MIN, MAX_TIME_MIN);
    update();
    emitCursorValues();
}

void E6BCircularWidget::setCursorTimeMinutes(double minutes)
{
    if (!std::isfinite(minutes) || minutes <= 0.0) {
        minutes = 60.0;
    }
    m_cursor_time_min = std::clamp(minutes, MIN_TIME_MIN, MAX_TIME_MIN);
    syncCursorAngleFromTime();
    update();
    emitCursorValues();
}

void E6BCircularWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const auto& pal = ThemeManager::currentPalette();

    p.fillRect(rect(), ThemePalette::color(pal.plotOuterBg));

    const double bottomBarHeight = 32.0;
    const int availH = static_cast<int>(height() - bottomBarHeight);
    const int size = std::min(width(), availH);
    const double outerRadius = std::max(80.0, (size / 2.0) - 34.0);
    const double innerRadius = outerRadius * 0.74;
    const QPointF center(width() / 2.0, availH / 2.0);

    auto blendColor = [](const QColor& a, const QColor& b, double t) {
        return QColor(
            static_cast<int>(std::round(a.red()   + (b.red()   - a.red())   * t)),
            static_cast<int>(std::round(a.green() + (b.green() - a.green()) * t)),
            static_cast<int>(std::round(a.blue()  + (b.blue()  - a.blue())  * t)));
    };

    const QColor priCol = ThemePalette::color(pal.primary);
    const QColor outerBase = ThemePalette::color(pal.plotCanvasBg);
    const QColor outerEdge = ThemePalette::color(pal.plotInnerGradEdge);
    const bool isMono = (pal.id == ThemeId::BlackAndWhite);
    const double tintInner = isMono ? 0.04 : 0.14;
    const double tintBand  = isMono ? 0.08 : 0.22;

    // Outer Stator Disk (theme-tinted outer band + crisp primary bezel)
    QRadialGradient outerGrad(center, outerRadius);
    outerGrad.setColorAt(0.0, outerBase);
    outerGrad.setColorAt(0.74, blendColor(outerBase, priCol, tintInner));
    outerGrad.setColorAt(0.92, blendColor(outerEdge, priCol, tintBand));
    outerGrad.setColorAt(1.0, blendColor(outerEdge, priCol, tintInner));
    p.setBrush(outerGrad);
    p.setPen(QPen(ThemePalette::color(pal.primary, 215), 2.2));
    p.drawEllipse(center, outerRadius, outerRadius);

    // Outer Scale Ticks & Numbers (10..95 without duplicate 100)
    const QFont majorFont("Segoe UI", 8, QFont::Bold);
    const QFont minorLabelFont("Segoe UI", 6, QFont::Bold);
    p.setFont(majorFont);

    const int majorVals[] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95};
    for (int v : majorVals) {
        const double ang = valueToAngle(static_cast<double>(v)) * DEG2RAD;
        const double cosA = std::cos(ang);
        const double sinA = std::sin(ang);

        p.setPen(QPen(ThemePalette::color(pal.primary), 1.6));
        p.drawLine(QPointF(center.x() + outerRadius * cosA, center.y() + outerRadius * sinA),
                   QPointF(center.x() + (outerRadius - 12.0) * cosA, center.y() + (outerRadius - 12.0) * sinA));

        const QString txt = QString::number(v);
        const double textR = outerRadius - 23.0;
        p.setPen(ThemePalette::color(pal.textPrimary));
        p.drawText(QRectF(center.x() + textR * cosA - 14.0, center.y() + textR * sinA - 8.0, 28.0, 16.0),
                   Qt::AlignCenter, txt);
    }

    // Outer Minor Ticks (complete across 10..99, subtly tinted to active theme)
    QColor outerMinorCol = blendColor(ThemePalette::color(pal.textMuted), priCol, isMono ? 0.15 : 0.35);
    outerMinorCol.setAlpha(185);
    p.setPen(QPen(outerMinorCol, 1.0));
    for (int v = 10; v < 100; ++v) {
        if (v < 30) {
            for (int sub = 1; sub <= 9; ++sub) {
                const double val = v + sub * 0.1;
                const double ang = valueToAngle(val) * DEG2RAD;
                const double tickLen = (sub == 5) ? 8.0 : 4.0;
                p.drawLine(QPointF(center.x() + outerRadius * std::cos(ang), center.y() + outerRadius * std::sin(ang)),
                           QPointF(center.x() + (outerRadius - tickLen) * std::cos(ang), center.y() + (outerRadius - tickLen) * std::sin(ang)));
            }
        } else if (v < 60) {
            const double ang = valueToAngle(v + 0.5) * DEG2RAD;
            p.drawLine(QPointF(center.x() + outerRadius * std::cos(ang), center.y() + outerRadius * std::sin(ang)),
                       QPointF(center.x() + (outerRadius - 6.0) * std::cos(ang), center.y() + (outerRadius - 6.0) * std::sin(ang)));
        } else if (v % 5 != 0) {
            const double ang = valueToAngle(static_cast<double>(v)) * DEG2RAD;
            p.drawLine(QPointF(center.x() + outerRadius * std::cos(ang), center.y() + outerRadius * std::sin(ang)),
                       QPointF(center.x() + (outerRadius - 6.0) * std::cos(ang), center.y() + (outerRadius - 6.0) * std::sin(ang)));
        }
    }

    // Bezel Unit Conversion Index Marks (drawn outside outerRadius so they never collide with scale numbers)
    auto drawOuterIndex = [&](double val, const QString& label, const QColor& col) {
        const double ang = valueToAngle(val) * DEG2RAD;
        const double cosA = std::cos(ang);
        const double sinA = std::sin(ang);

        p.setPen(QPen(col, 2.0));
        p.drawLine(QPointF(center.x() + outerRadius * cosA, center.y() + outerRadius * sinA),
                   QPointF(center.x() + (outerRadius + 9.0) * cosA, center.y() + (outerRadius + 9.0) * sinA));

        p.setFont(minorLabelFont);
        p.setPen(col);
        const double lblR = outerRadius + 20.0;
        p.drawText(QRectF(center.x() + lblR * cosA - 18.0, center.y() + lblR * sinA - 7.0, 36.0, 14.0),
                   Qt::AlignCenter, label);
    };

    drawOuterIndex(10.0, "NAUT", ThemePalette::color(pal.primary));
    drawOuterIndex(11.508, "STAT", ThemePalette::color(pal.secondary));
    drawOuterIndex(18.52, "KM", ThemePalette::color(pal.accent));

    // Inner Rotor Disk (Rotatable)
    p.save();
    p.translate(center);
    p.rotate(m_inner_rotation_deg);

    QRadialGradient innerGrad(QPointF(0, 0), innerRadius);
    innerGrad.setColorAt(0.0, ThemePalette::color(pal.plotInnerGradMid));
    innerGrad.setColorAt(0.9, ThemePalette::color(pal.plotInnerGradCenter));
    innerGrad.setColorAt(1.0, ThemePalette::color(pal.tabHoverBg));
    p.setBrush(innerGrad);
    p.setPen(QPen(ThemePalette::color(pal.primary, 185), 1.5));
    p.drawEllipse(QPointF(0, 0), innerRadius, innerRadius);

    // Inner Minor Ticks
    p.setPen(QPen(ThemePalette::color(pal.textMuted, 175), 1.0));
    for (int v = 10; v < 100; ++v) {
        if (v < 30) {
            for (int sub = 2; sub <= 8; sub += 2) {
                const double ang = valueToAngle(v + sub * 0.1) * DEG2RAD;
                p.drawLine(QPointF(innerRadius * std::cos(ang), innerRadius * std::sin(ang)),
                           QPointF((innerRadius - 4.0) * std::cos(ang), (innerRadius - 4.0) * std::sin(ang)));
            }
        } else if (v % 5 != 0) {
            const double ang = valueToAngle(static_cast<double>(v)) * DEG2RAD;
            p.drawLine(QPointF(innerRadius * std::cos(ang), innerRadius * std::sin(ang)),
                       QPointF((innerRadius - 5.0) * std::cos(ang), (innerRadius - 5.0) * std::sin(ang)));
        }
    }

    // Inner Scale Major Ticks, Minutes, and True Hours Ring
    for (int v : majorVals) {
        const double ang = valueToAngle(static_cast<double>(v)) * DEG2RAD;
        const double cosA = std::cos(ang);
        const double sinA = std::sin(ang);

        if (v == 60) {
            // Prominent Rate-60 Arrow
            p.setPen(Qt::NoPen);
            p.setBrush(ThemePalette::color(pal.accent));
            const QPointF tip(innerRadius * cosA, innerRadius * sinA);
            const double baseR = innerRadius - 14.0;
            const double perp = ang + PI / 2.0;
            QPolygonF arrow;
            arrow << tip
                  << QPointF(baseR * cosA - 6.5 * std::cos(perp), baseR * sinA - 6.5 * std::sin(perp))
                  << QPointF(baseR * cosA + 6.5 * std::cos(perp), baseR * sinA + 6.5 * std::sin(perp));
            p.drawPolygon(arrow);

            p.setFont(minorLabelFont);
            p.setPen(ThemePalette::color(pal.accent));
            const double lblR = innerRadius - 22.0;
            p.drawText(QRectF(lblR * cosA - 18.0, lblR * sinA - 7.0, 36.0, 14.0), Qt::AlignCenter, "RATE");
            const double hrR = innerRadius - 35.0;
            p.setPen(ThemePalette::color(pal.primary, 225));
            p.drawText(QRectF(hrR * cosA - 16.0, hrR * sinA - 6.0, 32.0, 12.0), Qt::AlignCenter, "1:00");
            continue;
        }

        p.setPen(QPen(ThemePalette::color(pal.textLabel), 1.3));
        p.drawLine(QPointF(innerRadius * cosA, innerRadius * sinA),
                   QPointF((innerRadius - 9.0) * cosA, (innerRadius - 9.0) * sinA));

        p.setFont(QFont("Segoe UI", 7, QFont::Bold));
        p.setPen(ThemePalette::color(pal.textPrimary));
        const double minR = innerRadius - 19.0;
        p.drawText(QRectF(minR * cosA - 14.0, minR * sinA - 6.0, 28.0, 12.0), Qt::AlignCenter, QString::number(v));

        // Inner Hours Scale: 60..90 -> 1:00..1:30; 10..50 -> 1:40..8:20 (v * 10 minutes)
        int totalMin = -1;
        if (v == 70 || v == 80 || v == 90) {
            totalMin = v;
        } else if (v == 10 || v == 12 || v == 15 || v == 18 || v == 20 || v == 25 || v == 30 || v == 35 || v == 40 || v == 45 || v == 50) {
            totalMin = v * 10;
        }
        if (totalMin > 0) {
            const int h = totalMin / 60;
            const int m = totalMin % 60;
            const QString hrTxt = QString("%1:%2").arg(h).arg(m, 2, 10, QChar('0'));
            const double hrR = innerRadius - 34.0;
            p.setFont(minorLabelFont);
            p.setPen(ThemePalette::color(pal.primary, 215));
            p.drawText(QRectF(hrR * cosA - 16.0, hrR * sinA - 6.0, 32.0, 12.0), Qt::AlignCenter, hrTxt);
        }
    }

    // Inner hub & instructions
    p.setPen(QPen(ThemePalette::color(pal.plotFrame), 1.2));
    p.setBrush(ThemePalette::color(pal.plotInnerGradMid));
    p.drawEllipse(QPointF(0, 0), innerRadius * 0.44, innerRadius * 0.44);

    p.setPen(ThemePalette::color(pal.primary));
    p.setFont(QFont("Segoe UI", 9, QFont::Bold));
    p.drawText(QRectF(-80, -28, 160, 20), Qt::AlignCenter, "E6-B COMPUTER");

    p.setFont(QFont("Segoe UI", 7));
    p.setPen(ThemePalette::color(pal.textMuted));
    p.drawText(QRectF(-85, -7, 170, 15), Qt::AlignCenter, "DRAG INNER WHEEL: SET RATE");
    p.drawText(QRectF(-85, 9, 170, 15), Qt::AlignCenter, "DRAG OUTER / SHIFT: CURSOR");

    p.restore();

    // Hairline Transparent Cursor aligned with +X axis in rotated polar coordinates
    p.save();
    p.translate(center);
    p.rotate(m_cursor_angle_deg);

    QRectF cursorGlass(0.0, -6.0, outerRadius + 8.0, 12.0);
    p.setBrush(ThemePalette::color(pal.textPrimary, 24));
    p.setPen(QPen(ThemePalette::color(pal.textPrimary, 68), 1));
    p.drawRoundedRect(cursorGlass, 3, 3);

    p.setPen(QPen(ThemePalette::color(pal.hairlineCursor, 235), 1.8));
    p.drawLine(QPointF(0.0, 0.0), QPointF(outerRadius + 7.0, 0.0));

    QPolygonF tip;
    tip << QPointF(outerRadius + 2.0, 0.0)
        << QPointF(outerRadius + 10.0, -4.0)
        << QPointF(outerRadius + 10.0, 4.0);
    p.setPen(Qt::NoPen);
    p.setBrush(ThemePalette::color(pal.hairlineCursor));
    p.drawPolygon(tip);
    p.restore();

    // Center hub pivot cap
    p.setPen(QPen(ThemePalette::color(pal.primary), 1.5));
    p.setBrush(ThemePalette::color(pal.plotCanvasBg));
    p.drawEllipse(center, 5.0, 5.0);

    // Live Readout Display Panel (Bottom Overlay)
    const double outerScale = currentOuterValue();
    const double rateScale = normalizeToDecade(m_rate_value);
    const double exactOuter = currentScaledOuterValue();

    const int rateDecimals = (m_rate_value < 100.0) ? 1 : 0;
    const int outerDecimals = (exactOuter < 100.0) ? 1 : 0;

    const QString readout = QString("Rate [60]: %1 (Idx %2)   |   Outer: %3 (Idx %4)   |   Time: %5 min (%6)")
        .arg(m_rate_value, 0, 'f', rateDecimals)
        .arg(rateScale, 0, 'f', 1)
        .arg(exactOuter, 0, 'f', outerDecimals)
        .arg(outerScale, 0, 'f', 1)
        .arg(m_cursor_time_min, 0, 'f', 1)
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(m_cursor_time_min)));

    QRectF readoutRect(10, height() - 30, width() - 20, 24);
    p.setPen(QPen(ThemePalette::color(pal.primary, 150), 1));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 238));
    p.drawRoundedRect(readoutRect, 4, 4);

    p.setPen(ThemePalette::color(pal.secondary));
    p.setFont(QFont("Segoe UI", 8, QFont::Bold));
    p.drawText(readoutRect, Qt::AlignCenter, readout);
}

void E6BCircularWidget::mousePressEvent(QMouseEvent *event)
{
    const double bottomBarHeight = 32.0;
    const int availH = static_cast<int>(height() - bottomBarHeight);
    const QPointF center(width() / 2.0, availH / 2.0);
    const double dx = event->position().x() - center.x();
    const double dy = event->position().y() - center.y();
    const double dist = std::hypot(dx, dy);
    const double mouseAngle = std::atan2(dy, dx) * RAD2DEG;
    m_last_mouse_angle = mouseAngle;

    const int size = std::min(width(), availH);
    const double outerRadius = std::max(80.0, (size / 2.0) - 34.0);
    const double innerRadius = outerRadius * 0.74;

    if (event->button() == Qt::LeftButton) {
        if ((event->modifiers() & Qt::ShiftModifier) || dist > innerRadius) {
            m_dragging_cursor = true;
            const double prevDecade = std::pow(10.0, std::floor(std::log10(std::max(0.1, m_cursor_time_min))) - 1.0);
            m_cursor_angle_deg = mouseAngle;
            m_cursor_time_min = std::clamp(currentInnerMinutes() * prevDecade, MIN_TIME_MIN, MAX_TIME_MIN);
            syncCursorAngleFromTime();
            emitCursorValues();
        } else {
            m_dragging_inner = true;
        }
        update();
    }
}

void E6BCircularWidget::mouseMoveEvent(QMouseEvent *event)
{
    const double bottomBarHeight = 32.0;
    const int availH = static_cast<int>(height() - bottomBarHeight);
    const QPointF center(width() / 2.0, availH / 2.0);
    const double dx = event->position().x() - center.x();
    const double dy = event->position().y() - center.y();
    const double mouseAngle = std::atan2(dy, dx) * RAD2DEG;

    double deltaAngle = mouseAngle - m_last_mouse_angle;
    if (deltaAngle > 180.0) deltaAngle -= 360.0;
    if (deltaAngle < -180.0) deltaAngle += 360.0;

    if (m_dragging_inner) {
        rotateRateByDegrees(deltaAngle);
        m_last_mouse_angle = mouseAngle;
        update();

        emit rateChanged(m_rate_value);
        emitCursorValues();
    } else if (m_dragging_cursor) {
        rotateCursorByDegrees(deltaAngle);
        m_last_mouse_angle = mouseAngle;
        update();
        emitCursorValues();
    }
}

void E6BCircularWidget::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    m_dragging_inner = false;
    m_dragging_cursor = false;
}

void E6BCircularWidget::wheelEvent(QWheelEvent *event)
{
    const double numDegrees = event->angleDelta().y() / 8.0;
    const double numSteps = numDegrees / 15.0;

    if (event->modifiers() & Qt::ShiftModifier) {
        rotateCursorByDegrees(numSteps * 2.0);
        emitCursorValues();
    } else {
        rotateRateByDegrees(numSteps * 2.0);
        emit rateChanged(m_rate_value);
        emitCursorValues();
    }
    update();
}
