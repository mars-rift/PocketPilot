#include "AtmosphereChartWidget.h"
#include "ThemeManager.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>

namespace {
constexpr double MAX_CHART_ALT_FT = 65000.0;
} // namespace

AtmosphereChartWidget::AtmosphereChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(360, 290);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, QOverload<>::of(&QWidget::update));
}

void AtmosphereChartWidget::setFlightState(double altitude_ft, double delta_isa_c)
{
    m_current_alt_ft = std::clamp(altitude_ft, 0.0, MAX_CHART_ALT_FT);
    m_delta_isa_c = delta_isa_c;
    update();
}

QRectF AtmosphereChartWidget::computePlotRect() const
{
    const double leftMargin = 54.0;
    const double rightMargin = 24.0;
    const double topMargin = 48.0;
    const double bottomMargin = 42.0;
    return QRectF(leftMargin, topMargin,
                  std::max(10.0, width() - leftMargin - rightMargin),
                  std::max(10.0, height() - topMargin - bottomMargin));
}

double AtmosphereChartWidget::altToY(double alt_ft, double plot_top, double plot_bottom) const
{
    const double norm = alt_ft / MAX_CHART_ALT_FT;
    return plot_bottom - norm * (plot_bottom - plot_top);
}

double AtmosphereChartWidget::yToAlt(double y, double plot_top, double plot_bottom) const
{
    const double norm = (plot_bottom - y) / (plot_bottom - plot_top);
    const double raw = std::clamp(norm * MAX_CHART_ALT_FT, 0.0, MAX_CHART_ALT_FT);
    return std::round(raw / 100.0) * 100.0;
}

void AtmosphereChartWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const auto& pal = ThemeManager::currentPalette();
    const QRectF plotRect = computePlotRect();
    const double leftMargin = plotRect.left();
    const double plotWidth = plotRect.width();
    const double plotHeight = plotRect.height();
    const double plotTop = plotRect.top();
    const double plotBottom = plotRect.bottom();

    if (plotWidth < 50.0 || plotHeight < 50.0) return;

    p.fillRect(rect(), ThemePalette::color(pal.plotOuterBg));
    p.fillRect(plotRect, ThemePalette::color(pal.plotCanvasBg));

    // Horizontal Altitude Grid Lines (every 10,000 ft + top FL650)
    p.setFont(QFont("Segoe UI", 8));
    for (int alt = 0; alt <= 60000; alt += 10000) {
        const double y = altToY(alt, plotTop, plotBottom);
        p.setPen(QPen(ThemePalette::color(pal.plotGrid), 1, Qt::DashLine));
        p.drawLine(QPointF(leftMargin, y), QPointF(leftMargin + plotWidth, y));

        p.setPen(ThemePalette::color(pal.textMuted));
        const QString altText = (alt == 0) ? "SL" : QString("FL%1").arg(alt / 100);
        p.drawText(QRectF(4.0, y - 8.0, leftMargin - 10.0, 16.0), Qt::AlignRight | Qt::AlignVCenter, altText);
    }

    // Temperature Axis (-100°C to +60°C)
    constexpr double minT = -100.0;
    constexpr double maxT = 60.0;
    auto tToX = [&](double t) {
        const double norm = (t - minT) / (maxT - minT);
        return leftMargin + norm * plotWidth;
    };

    // Vertical Temperature Grid & Bottom Axis Ticks
    for (int t = -100; t <= 60; t += 20) {
        const double x = tToX(t);
        p.setPen(QPen(ThemePalette::color(pal.plotGridSubtle), 1, Qt::DotLine));
        p.drawLine(QPointF(x, plotTop), QPointF(x, plotBottom));

        p.setPen(QPen(ThemePalette::color(pal.plotFrame), 1));
        p.drawLine(QPointF(x, plotBottom), QPointF(x, plotBottom + 5.0));

        p.setPen(ThemePalette::color(pal.textMuted));
        p.drawText(QRectF(x - 20.0, plotBottom + 5.0, 40.0, 14.0), Qt::AlignCenter, QString("%1°").arg(t));
    }
    p.setFont(QFont("Segoe UI", 7, QFont::Bold));
    p.setPen(ThemePalette::color(pal.primary, 205));
    p.drawText(QRectF(leftMargin, height() - 18.0, plotWidth, 16.0), Qt::AlignCenter, "TEMPERATURE (°C)");

    // Top Axis: Density Ratio sigma (0.00 to 1.00)
    p.setFont(QFont("Segoe UI", 7));
    for (int step = 0; step <= 4; ++step) {
        const double sigma = step * 0.25;
        const double x = leftMargin + sigma * plotWidth;
        p.setPen(QPen(ThemePalette::color(pal.densityCurve, 155), 1));
        p.drawLine(QPointF(x, plotTop - 4.0), QPointF(x, plotTop));
        p.setPen(ThemePalette::color(pal.densityCurve, 210));
        p.drawText(QRectF(x - 20.0, plotTop - 19.0, 40.0, 14.0), Qt::AlignCenter, QString::number(sigma, 'f', 2));
    }

    // Clip plotted curves and markers inside plotRect
    p.save();
    p.setClipRect(plotRect);

    // Tropopause line (36,089 ft)
    const double tropoY = altToY(AeroCore::AtmosphereModel::H_TROPO_FT, plotTop, plotBottom);
    p.setPen(QPen(ThemePalette::color(pal.primary, 125), 1, Qt::DotLine));
    p.drawLine(QPointF(leftMargin, tropoY), QPointF(leftMargin + plotWidth, tropoY));
    p.setFont(QFont("Segoe UI", 8));
    p.setPen(ThemePalette::color(pal.primary, 190));
    p.drawText(QRectF(leftMargin + 8.0, tropoY - 16.0, 210.0, 14.0), Qt::AlignLeft, "TROPOPAUSE (FL361 / 36,089 ft)");

    QPainterPath isaPath;
    QPainterPath actualPath;
    QPainterPath sigmaPath;

    for (int alt = 0; alt <= static_cast<int>(MAX_CHART_ALT_FT); alt += 500) {
        const AeroCore::AtmosphereState st = AeroCore::AtmosphereModel::calculate(alt, m_delta_isa_c);
        const double y = altToY(alt, plotTop, plotBottom);
        const double xIsa = tToX(st.isa_temp_c);
        const double xAct = tToX(st.actual_temp_c);
        const double xSigma = leftMargin + std::clamp(st.density_ratio_sigma, 0.0, 1.0) * plotWidth;

        if (alt == 0) {
            isaPath.moveTo(xIsa, y);
            actualPath.moveTo(xAct, y);
            sigmaPath.moveTo(xSigma, y);
        } else {
            isaPath.lineTo(xIsa, y);
            actualPath.lineTo(xAct, y);
            sigmaPath.lineTo(xSigma, y);
        }
    }

    p.setPen(QPen(ThemePalette::color(pal.densityCurve, 165), 1.6, Qt::DashLine));
    p.drawPath(sigmaPath);

    p.setPen(QPen(ThemePalette::color(pal.isaRefLine, 140), 1.5, Qt::DashLine));
    p.drawPath(isaPath);

    p.setPen(QPen(ThemePalette::color(pal.primary), 2.5));
    p.drawPath(actualPath);

    // Current Aircraft Altitude Marker
    const double curY = altToY(m_current_alt_ft, plotTop, plotBottom);
    p.setPen(QPen(ThemePalette::color(pal.vecHeading), 1.5));
    p.drawLine(QPointF(leftMargin, curY), QPointF(leftMargin + plotWidth, curY));

    const AeroCore::AtmosphereState curSt = AeroCore::AtmosphereModel::calculate(m_current_alt_ft, m_delta_isa_c);
    const double curX = std::clamp(tToX(curSt.actual_temp_c), leftMargin + 4.0, leftMargin + plotWidth - 4.0);

    p.setPen(QPen(ThemePalette::color(pal.textPrimary), 2));
    p.setBrush(ThemePalette::color(pal.vecHeading));
    p.drawEllipse(QPointF(curX, curY), 6.0, 6.0);

    // Floating telemetry tag dynamically sized and clamped inside plotRect
    const QString tag = QString("FL%1 | OAT %2°C (ISA%3%4) | P: %5 hPa | a: %6 kt")
        .arg(static_cast<int>(std::round(m_current_alt_ft / 100.0)))
        .arg(curSt.actual_temp_c, 0, 'f', 1)
        .arg(curSt.delta_isa_c >= 0.0 ? "+" : "")
        .arg(curSt.delta_isa_c, 0, 'f', 1)
        .arg(curSt.pressure_hpa, 0, 'f', 0)
        .arg(curSt.speed_of_sound_kts, 0, 'f', 0);

    const QFont tagFont("Segoe UI", 8, QFont::Bold);
    p.setFont(tagFont);
    const int tagW = std::min(static_cast<int>(plotWidth - 16.0), QFontMetrics(tagFont).horizontalAdvance(tag) + 18);
    const double tagY = (curY - 28.0 >= plotTop + 4.0) ? (curY - 28.0) : std::min(curY + 8.0, plotBottom - 26.0);
    const QRectF tagRect(leftMargin + 8.0, tagY, tagW, 22.0);

    p.setPen(QPen(ThemePalette::color(pal.primary, 100), 1));
    p.setBrush(ThemePalette::color(pal.plotOverlayBg, 238));
    p.drawRoundedRect(tagRect, 4, 4);
    p.setPen(ThemePalette::color(pal.secondary));
    p.drawText(tagRect, Qt::AlignCenter, tag);

    p.restore();

    // Plot Border
    p.setPen(QPen(ThemePalette::color(pal.plotFrame), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(plotRect);

    // Header Title & Non-overlapping Legend
    p.setFont(QFont("Segoe UI", 9, QFont::Bold));
    p.setPen(ThemePalette::color(pal.textPrimary));
    p.drawText(QRectF(leftMargin, 4.0, std::max(100.0, plotWidth - 190.0), 18.0),
               Qt::AlignLeft | Qt::AlignVCenter, "ATMOSPHERIC PROFILE (FL0 - FL650)");

    p.setFont(QFont("Segoe UI", 8));
    p.setPen(ThemePalette::color(pal.primary));
    p.drawText(QRectF(width() - 215.0, 4.0, 95.0, 18.0), Qt::AlignRight | Qt::AlignVCenter, "— Temp (°C)");
    p.setPen(ThemePalette::color(pal.densityCurve));
    p.drawText(QRectF(width() - 115.0, 4.0, 92.0, 18.0), Qt::AlignRight | Qt::AlignVCenter, "-- Density σ");
}

void AtmosphereChartWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const QRectF plotRect = computePlotRect();
        if (!plotRect.contains(event->position())) return;
        m_dragging = true;
        const double alt = yToAlt(event->position().y(), plotRect.top(), plotRect.bottom());
        setFlightState(alt, m_delta_isa_c);
        emit altitudeSelected(m_current_alt_ft);
    }
}

void AtmosphereChartWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging) {
        const QRectF plotRect = computePlotRect();
        const double alt = yToAlt(event->position().y(), plotRect.top(), plotRect.bottom());
        setFlightState(alt, m_delta_isa_c);
        emit altitudeSelected(m_current_alt_ft);
    }
}

void AtmosphereChartWidget::mouseReleaseEvent(QMouseEvent * /*event*/)
{
    m_dragging = false;
}
