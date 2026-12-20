#pragma once

#include <QWidget>

class E6BCircularWidget : public QWidget {
    Q_OBJECT

public:
    explicit E6BCircularWidget(QWidget *parent = nullptr);

    void setSpeedRate(double speed_kts);
    void setHairlineCursor(double outer_val);

signals:
    void rateChanged(double rate_val);
    void cursorChanged(double outer_val, double inner_time_min);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    double m_inner_rotation_deg = 0.0; // Rotation angle of the inner rotor disk
    double m_cursor_angle_deg = -90.0; // Polar angle of hairline cursor (-90 = 12 o'clock / index 10)
    double m_rate_decade = 10.0;       // Active decade multiplier for rate presets (1, 10, ...)
    bool m_dragging_inner = false;
    bool m_dragging_cursor = false;
    double m_last_mouse_angle = 0.0;

    double valueToAngle(double val) const;
    double angleToValue(double angle_deg) const;
    double currentRateBaseValue() const;
    void emitCursorValues();
};
