#pragma once

#include <QWidget>
#include "../AeroCore/NavigationCore.h"

class HoldingPatternWidget : public QWidget {
    Q_OBJECT

public:
    explicit HoldingPatternWidget(QWidget *parent = nullptr);

    void setHoldingState(const AeroCore::HoldingPatternResult& result);

signals:
    void aircraftHeadingChanged(double heading_deg);
    void inboundCourseChanged(double course_deg);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    double headingFromCursor(const QPointF& pos) const;

    AeroCore::HoldingPatternResult m_result;
    bool m_dragging_heading = false;
    bool m_dragging_inbound = false;
};
