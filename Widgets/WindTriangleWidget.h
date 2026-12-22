#pragma once

#include <QWidget>
#include "../AeroCore/NavigationCore.h"

class WindTriangleWidget : public QWidget {
    Q_OBJECT

public:
    explicit WindTriangleWidget(QWidget *parent = nullptr);

    void setParameters(double true_course_deg, double tas_kts, double wind_dir_deg, double wind_speed_kts);
    void setResult(const AeroCore::WindTriangleResult& result);

signals:
    void courseChanged(double true_course_deg);
    void windDirChanged(double wind_dir_deg);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    double m_true_course_deg = 90.0;
    double m_tas_kts = 150.0;
    double m_wind_dir_deg = 45.0;
    double m_wind_speed_kts = 30.0;
    AeroCore::WindTriangleResult m_result;

    bool m_dragging_course = false;
    bool m_dragging_wind = false;

    void drawCompassRose(QPainter& p, const QPointF& center, double radius);
    void drawSpeedRings(QPainter& p, const QPointF& center, double radius, double maxSpeed, double scale);
    void drawVector(QPainter& p, const QPointF& start, const QPointF& end, const QColor& color, double width);
    void drawAvionicsBadge(QPainter& p, const QPointF& anchor, const QPointF& outwardDir, double offsetDist,
                           const QString& line1, const QString& line2, const QColor& color);
    void drawAircraftSymbol(QPainter& p, const QPointF& center, double heading_deg);
    void drawBottomLegend(QPainter& p, const QRect& widgetRect);
    void drawHUDOverlays(QPainter& p, const QRect& widgetRect);
};
