#include "E6BCircularWidget.h"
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
constexpr double MAX_RATE_VALUE = 10000.0;
} // namespace

E6BCircularWidget::E6BCircularWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(380, 380);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    setSpeedRate(150.0); // Default 150 kts (rate arrow 60 aligned with 15)
    m_cursor_angle_deg = valueToAngle(15.0);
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

void E6BCircularWidget::rotateRateByDegrees(double delta_deg)
{
    if (!std::isfinite(delta_deg) || std::abs(delta_deg) < 1e-9) return;
    // On a circular logarithmic scale, 360° corresponds to exactly one decade (factor of 10)
    const double factor = std::pow(10.0, delta_deg / 360.0);
    m_rate_value = std::clamp(m_rate_value * factor, MIN_RATE_VALUE, MAX_RATE_VALUE);
    syncRotationFromRate();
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
    // Exact distance/fuel corresponding to m_rate_value (per 60 min) over currentInnerMinutes():
    // Eliminates the 10x wrap-around jump when the hairline crosses the 10/100 index.
    return m_rate_value * (currentInnerMinutes() / 60.0);
}

void E6BCircularWidget::emitCursorValues()
{
    emit cursorChanged(currentOuterValue(), currentInnerMinutes());
}

void E6BCircularWidget::setSpeedRate(double speed_kts)
{
    if (std::isfinite(speed_kts) && speed_kts > 0.0) {
        m_rate_value = std::clamp(speed_kts, MIN_RATE_VALUE, MAX_RATE_VALUE);
    } else {
        m_rate_value = 10.0;
    }
    syncRotationFromRate();
    update();
    emit rateChanged(m_rate_value);
    emitCursorValues();
}

void E6BCircularWidget::setHairlineCursor(double outer_val)
{
    const double val = normalizeToDecade(outer_val);
    m_cursor_angle_deg = valueToAngle(val);
    update();
    emitCursorValues();
}

void E6BCircularWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.fillRect(rect(), QColor(16, 20, 26));

    const double bottomBarHeight = 32.0;
    const int availH = static_cast<int>(height() - bottomBarHeight);
    const int size = std::min(width(), availH);
    const double outerRadius = std::max(80.0, (size / 2.0) - 34.0);
    const double innerRadius = outerRadius * 0.74;
    const QPointF center(width() / 2.0, availH / 2.0);

    // Outer Stator Disk
    QRadialGradient outerGrad(center, outerRadius);
    outerGrad.setColorAt(0.0, QColor(32, 40, 52));
    outerGrad.setColorAt(0.85, QColor(22, 28, 38));
    outerGrad.setColorAt(1.0, QColor(14, 18, 24));
    p.setBrush(outerGrad);
    p.setPen(QPen(QColor(70, 90, 115), 2));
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

        p.setPen(QPen(QColor(0, 210, 255), 1.6));
        p.drawLine(QPointF(center.x() + outerRadius * cosA, center.y() + outerRadius * sinA),
                   QPointF(center.x() + (outerRadius - 12.0) * cosA, center.y() + (outerRadius - 12.0) * sinA));

        const QString txt = QString::number(v);
        const double textR = outerRadius - 23.0;
        p.setPen(QColor(220, 240, 255));
        p.drawText(QRectF(center.x() + textR * cosA - 14.0, center.y() + textR * sinA - 8.0, 28.0, 16.0),
                   Qt::AlignCenter, txt);
    }

    // Outer Minor Ticks (complete across 10..99)
    p.setPen(QPen(QColor(80, 105, 135), 1.0));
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

    drawOuterIndex(10.0, "NAUT", QColor(0, 255, 157));
    drawOuterIndex(11.508, "STAT", QColor(255, 180, 0));
    drawOuterIndex(18.52, "KM", QColor(255, 64, 160));

    // Inner Rotor Disk (Rotatable)
    p.save();
    p.translate(center);
    p.rotate(m_inner_rotation_deg);

    QRadialGradient innerGrad(QPointF(0, 0), innerRadius);
    innerGrad.setColorAt(0.0, QColor(20, 26, 36));
    innerGrad.setColorAt(0.9, QColor(28, 36, 48));
    innerGrad.setColorAt(1.0, QColor(36, 46, 62));
    p.setBrush(innerGrad);
    p.setPen(QPen(QColor(0, 210, 255, 180), 1.5));
    p.drawEllipse(QPointF(0, 0), innerRadius, innerRadius);

    // Inner Minor Ticks
    p.setPen(QPen(QColor(85, 110, 140), 1.0));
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
            // Prominent Amber Rate-60 Arrow
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 180, 0));
            const QPointF tip(innerRadius * cosA, innerRadius * sinA);
            const double baseR = innerRadius - 14.0;
            const double perp = ang + PI / 2.0;
            QPolygonF arrow;
            arrow << tip
                  << QPointF(baseR * cosA - 6.5 * std::cos(perp), baseR * sinA - 6.5 * std::sin(perp))
                  << QPointF(baseR * cosA + 6.5 * std::cos(perp), baseR * sinA + 6.5 * std::sin(perp));
            p.drawPolygon(arrow);

            p.setFont(minorLabelFont);
            p.setPen(QColor(255, 180, 0));
            const double lblR = innerRadius - 22.0;
            p.drawText(QRectF(lblR * cosA - 18.0, lblR * sinA - 7.0, 36.0, 14.0), Qt::AlignCenter, "RATE");
            const double hrR = innerRadius - 35.0;
            p.setPen(QColor(0, 210, 255, 220));
            p.drawText(QRectF(hrR * cosA - 16.0, hrR * sinA - 6.0, 32.0, 12.0), Qt::AlignCenter, "1:00");
            continue;
        }

        p.setPen(QPen(QColor(180, 205, 230), 1.3));
        p.drawLine(QPointF(innerRadius * cosA, innerRadius * sinA),
                   QPointF((innerRadius - 9.0) * cosA, (innerRadius - 9.0) * sinA));

        p.setFont(QFont("Segoe UI", 7, QFont::Bold));
        p.setPen(QColor(220, 240, 255));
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
            p.setPen(QColor(0, 210, 255, 210));
            p.drawText(QRectF(hrR * cosA - 16.0, hrR * sinA - 6.0, 32.0, 12.0), Qt::AlignCenter, hrTxt);
        }
    }

    // Inner hub & instructions
    p.setPen(QPen(QColor(45, 60, 78), 1.2));
    p.setBrush(QColor(14, 18, 24));
    p.drawEllipse(QPointF(0, 0), innerRadius * 0.44, innerRadius * 0.44);

    p.setPen(QColor(0, 210, 255));
    p.setFont(QFont("Segoe UI", 9, QFont::Bold));
    p.drawText(QRectF(-80, -28, 160, 20), Qt::AlignCenter, "E6-B COMPUTER");

    p.setFont(QFont("Segoe UI", 7));
    p.setPen(QColor(140, 165, 195));
    p.drawText(QRectF(-85, -7, 170, 15), Qt::AlignCenter, "DRAG INNER WHEEL: SET RATE");
    p.drawText(QRectF(-85, 9, 170, 15), Qt::AlignCenter, "DRAG OUTER / SHIFT: CURSOR");

    p.restore();

    // Hairline Transparent Cursor aligned with +X axis in rotated polar coordinates
    p.save();
    p.translate(center);
    p.rotate(m_cursor_angle_deg);

    QRectF cursorGlass(0.0, -6.0, outerRadius + 8.0, 12.0);
    p.setBrush(QColor(255, 255, 255, 24));
    p.setPen(QPen(QColor(255, 255, 255, 65), 1));
    p.drawRoundedRect(cursorGlass, 3, 3);

    p.setPen(QPen(QColor(255, 55, 55, 230), 1.8));
    p.drawLine(QPointF(0.0, 0.0), QPointF(outerRadius + 7.0, 0.0));

    QPolygonF tip;
    tip << QPointF(outerRadius + 2.0, 0.0)
        << QPointF(outerRadius + 10.0, -4.0)
        << QPointF(outerRadius + 10.0, 4.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 65, 65));
    p.drawPolygon(tip);
    p.restore();

    // Center hub pivot cap
    p.setPen(QPen(QColor(0, 210, 255), 1.5));
    p.setBrush(QColor(18, 24, 34));
    p.drawEllipse(center, 5.0, 5.0);

    // Live Readout Display Panel (Bottom Overlay)
    const double outerScale = currentOuterValue();
    const double innerTimeMin = currentInnerMinutes();
    const double rateScale = normalizeToDecade(m_rate_value);
    const double exactOuter = currentScaledOuterValue();

    const int rateDecimals = (m_rate_value < 100.0) ? 1 : 0;
    const int outerDecimals = (exactOuter < 100.0) ? 1 : 0;

    const QString readout = QString("Rate [60]: %1 (Idx %2)   |   Outer: %3 (Idx %4)   |   Time: %5 min (%6)")
        .arg(m_rate_value, 0, 'f', rateDecimals)
        .arg(rateScale, 0, 'f', 1)
        .arg(exactOuter, 0, 'f', outerDecimals)
        .arg(outerScale, 0, 'f', 1)
        .arg(innerTimeMin, 0, 'f', 1)
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(innerTimeMin)));

    QRectF readoutRect(10, height() - 30, width() - 20, 24);
    p.setPen(QPen(QColor(40, 54, 72), 1));
    p.setBrush(QColor(20, 26, 36, 235));
    p.drawRoundedRect(readoutRect, 4, 4);

    p.setPen(QColor(0, 255, 157));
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
            m_cursor_angle_deg = mouseAngle;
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

    if (m_dragging_inner) {
        double deltaAngle = mouseAngle - m_last_mouse_angle;
        if (deltaAngle > 180.0) deltaAngle -= 360.0;
        if (deltaAngle < -180.0) deltaAngle += 360.0;

        rotateRateByDegrees(deltaAngle);
        m_last_mouse_angle = mouseAngle;
        update();

        emit rateChanged(m_rate_value);
        emitCursorValues();
    } else if (m_dragging_cursor) {
        m_cursor_angle_deg = mouseAngle;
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
        m_cursor_angle_deg += numSteps * 2.0;
        emitCursorValues();
    } else {
        rotateRateByDegrees(numSteps * 2.0);
        emit rateChanged(m_rate_value);
        emitCursorValues();
    }
    update();
}
