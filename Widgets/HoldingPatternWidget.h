#pragma once

#include <QWidget>
#include "../AeroCore/NavigationCore.h"

class HoldingPatternWidget : public QWidget {
    Q_OBJECT

public:
    explicit HoldingPatternWidget(QWidget *parent = nullptr);

    void setHoldingState(const AeroCore::HoldingPatternResult& result);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    AeroCore::HoldingPatternResult m_result;
};
