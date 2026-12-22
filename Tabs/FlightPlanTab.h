#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <functional>

#include "../AeroCore/FlightEnvelope.h"
#include "../AeroCore/NavigationCore.h"

class FlightPlanTab : public QWidget {
    Q_OBJECT

public:
    explicit FlightPlanTab(QWidget* parent = nullptr);

    void setAircraftProfile(const AeroCore::AircraftProfile& profile, bool resetCruiseGs = true);
    void setWindGsProvider(std::function<double()> provider);
    void resetDefaults(const AeroCore::AircraftProfile& profile);
    void restoreState(double distNm, double gsKts, double fuelFlow, double fuelOnboard, int reserveIdx, double customReserveMin);

    double legDistanceNm() const;
    double groundSpeedKts() const;
    double fuelFlowRate() const;
    double reserveMinutes() const;
    int reserveComboIndex() const;
    double fuelOnboard() const;
    AeroCore::FuelPlanResult currentFuelPlan() const;

public slots:
    void recalculate();

signals:
    void stateChanged();

private:
    void setupUI();
    void updateReserveControls();

    AeroCore::AircraftProfile m_profile;
    std::function<double()> m_windGsProvider;

    QDoubleSpinBox* m_distSpin = nullptr;
    QDoubleSpinBox* m_gsSpin = nullptr;
    QDoubleSpinBox* m_fuelFlowSpin = nullptr;
    QComboBox* m_reserveCombo = nullptr;
    QDoubleSpinBox* m_reserveMinSpin = nullptr;
    QDoubleSpinBox* m_fuelOnboardSpin = nullptr;

    QLabel* m_eteLabel = nullptr;
    QLabel* m_legFuelLabel = nullptr;
    QLabel* m_reserveFuelLabel = nullptr;
    QLabel* m_totalFuelReqLabel = nullptr;
    QLabel* m_remainingFuelLabel = nullptr;
    QLabel* m_enduranceLabel = nullptr;
    QLabel* m_specificRangeLabel = nullptr;
    QLabel* m_maxRangeLabel = nullptr;
    QLabel* m_safeRangeLabel = nullptr;
};
