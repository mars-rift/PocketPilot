#pragma once

#include <QWidget>

class E6BCircularWidget : public QWidget {
    Q_OBJECT

public:
    explicit E6BCircularWidget(QWidget *parent = nullptr);

    void setSpeedRate(double speed_kts);
    void setHairlineCursor(double outer_val);
    void setCursorTimeMinutes(double minutes);

    double currentRateValue() const { return m_rate_value; }
    double currentOuterValue() const;
    double currentInnerMinutes() const;
    double currentTimeMinutes() const { return m_cursor_time_min; }
    double currentScaledOuterValue() const;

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
    double m_rate_value = 150.0;       // Continuous positive rate (units per 60 min, e.g. KT, GPH, PPH)
    double m_cursor_time_min = 60.0;   // Continuous time in minutes across decades [0.1, 6000.0]
    double m_inner_rotation_deg = 0.0; // Derived visual rotation angle of the inner rotor disk
    double m_cursor_angle_deg = -90.0; // Polar angle of hairline cursor (-90 = 12 o'clock / index 10)
    bool m_dragging_inner = false;
    bool m_dragging_cursor = false;
    double m_last_mouse_angle = 0.0;

    static double normalizeToDecade(double val);
    double valueToAngle(double val) const;
    double angleToValue(double angle_deg) const;
    void syncRotationFromRate();
    void syncCursorAngleFromTime();
    void rotateRateByDegrees(double delta_deg);
    void rotateCursorByDegrees(double delta_deg);
    void emitCursorValues();
};
