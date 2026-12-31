#pragma once

#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QWidget>
#include <functional>
#include "../Widgets/E6BCircularWidget.h"

class E6BWheelTab : public QWidget {
    Q_OBJECT

public:
    explicit E6BWheelTab(QWidget* parent = nullptr);

    void setFlightPlanProviders(std::function<double()> gsProvider, std::function<double()> ffProvider);
    void resetDefaults();
    void restoreState(double rateVal, double hairlineOuterVal);

    double speedRate() const;
    double hairlineOuterValue() const;

private:
    void setupUI();
    void syncSpinBoxesFromWheel();
    void updateGuideHtml();

    std::function<double()> m_gsProvider;
    std::function<double()> m_ffProvider;

    E6BCircularWidget* m_e6bWidget = nullptr;
    QDoubleSpinBox* m_rateSpin = nullptr;
    QDoubleSpinBox* m_timeSpin = nullptr;
    QDoubleSpinBox* m_qtySpin = nullptr;
    QTextEdit* m_wheelGuide = nullptr;
};
