#pragma once

#include <QWidget>
#include "../AeroCore/AtmosphereModel.h"

class AtmosphereChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit AtmosphereChartWidget(QWidget *parent = nullptr);

    void setFlightState(double altitude_ft, double delta_isa_c = 0.0);

signals:
    void altitudeSelected(double altitude_ft);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    double m_current_alt_ft = 35000.0;
    double m_delta_isa_c = 0.0;
    bool m_dragging = false;

    QRectF computePlotRect() const;
    double altToY(double alt_ft, double plot_top, double plot_bottom) const;
    double yToAlt(double y, double plot_top, double plot_bottom) const;
};
