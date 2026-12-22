#pragma once

#include <QWidget>
#include "../AeroCore/NavigationCore.h"

class RunwayCrosswindWidget : public QWidget {
    Q_OBJECT

public:
    explicit RunwayCrosswindWidget(QWidget *parent = nullptr);

    void setRunwayAndWind(int runway_number, double wind_dir_deg, double wind_speed_kts, double wind_gust_kts = 0.0, double max_crosswind_limit = 20.0);
    void setRunwayExactAndWind(int runway_number, double runway_heading_deg, double wind_dir_deg, double wind_speed_kts, double wind_gust_kts = 0.0, double max_crosswind_limit = 20.0);

signals:
    void windDirChanged(double wind_dir_deg);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int m_runway_number = 27;
    double m_runway_heading_deg = 270.0;
    double m_wind_dir_deg = 300.0;
    double m_wind_speed_kts = 18.0;
    double m_wind_gust_kts = 24.0;
    double m_max_crosswind_limit = 20.0;
    bool m_dragging_wind = false;
    AeroCore::RunwayWindResult m_result;
};
