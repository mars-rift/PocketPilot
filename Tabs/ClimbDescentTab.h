#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QTextEdit>
#include <functional>

#include "../AeroCore/FlightEnvelope.h"
#include "../AeroCore/NavigationCore.h"

class ClimbDescentTab : public QWidget {
    Q_OBJECT

public:
    explicit ClimbDescentTab(QWidget* parent = nullptr);

    void setAircraftProfile(const AeroCore::AircraftProfile& profile, bool resetProfileBounds = true);
    void setWindGsProvider(std::function<double()> provider);
    void resetDefaults(const AeroCore::AircraftProfile& profile);
    void restoreState(double initialAltFt, double targetAltFt, double verticalSpeedFpm, double gsKts);

    double initialAltFt() const;
    double targetAltFt() const;
    double verticalSpeedFpm() const;
    double groundSpeedKts() const;
    AeroCore::ClimbDescentResult currentResult() const;

public slots:
    void recalculate();

signals:
    void stateChanged();

private:
    void setupUI();
    void applyClimbPreset();
    void applyDescentPreset();
    void swapAltitudes();
    void updateGuideHtml();

    AeroCore::AircraftProfile m_profile;
    std::function<double()> m_windGsProvider;

    QDoubleSpinBox* m_initialAltSpin = nullptr;
    QDoubleSpinBox* m_targetAltSpin = nullptr;
    QDoubleSpinBox* m_verticalSpeedSpin = nullptr;
    QDoubleSpinBox* m_gsSpin = nullptr;
    QTextEdit* m_guideText = nullptr;

    QLabel* m_timeLabel = nullptr;
    QLabel* m_distTitleLabel = nullptr;
    QLabel* m_distLabel = nullptr;
    QLabel* m_gradTitleLabel = nullptr;
    QLabel* m_gradientLabel = nullptr;
    QLabel* m_angleLabel = nullptr;
    QLabel* m_ruleTitleLabel = nullptr;
    QLabel* m_ruleOfThumbLabel = nullptr;
    QLabel* m_target3DegLabel = nullptr;
};
