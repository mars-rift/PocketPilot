#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>

#include "../AeroCore/NavigationCore.h"
#include "../Widgets/RunwayCrosswindWidget.h"
#include "../Widgets/HoldingPatternWidget.h"
#include "UiHelpers.h"

class RunwayHoldTab : public QWidget {
    Q_OBJECT

public:
    explicit RunwayHoldTab(QWidget* parent = nullptr);

    void resetDefaults();

    AeroCore::RunwayWindResult currentRunwayResult() const;
    double maxCrosswindLimit() const;
    AeroCore::HoldingPatternResult currentHoldingResult() const;

public slots:
    void onRunwayWindInputsChanged();
    void onHoldingPatternInputsChanged();

signals:
    void stateChanged();

private:
    void setupUI();

    QSpinBox* m_rwNumberSpin = nullptr;
    UiHelpers::HeadingSpinBox* m_rwMagHeadingSpin = nullptr;
    UiHelpers::HeadingSpinBox* m_rwWindDirSpin = nullptr;
    QDoubleSpinBox* m_rwWindSpeedSpin = nullptr;
    QDoubleSpinBox* m_rwWindGustSpin = nullptr;
    QDoubleSpinBox* m_rwMaxXwSpin = nullptr;
    RunwayCrosswindWidget* m_rwWidget = nullptr;

    UiHelpers::HeadingSpinBox* m_hpInboundCourseSpin = nullptr;
    QComboBox* m_hpTurnDirCombo = nullptr;
    UiHelpers::HeadingSpinBox* m_hpAircraftHeadingSpin = nullptr;
    QLabel* m_hpEntryTypeLabel = nullptr;
    QLabel* m_hpEntryDescLabel = nullptr;
    HoldingPatternWidget* m_hpWidget = nullptr;
};
