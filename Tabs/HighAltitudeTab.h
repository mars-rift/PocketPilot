#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QLabel>

#include "../AeroCore/AtmosphereModel.h"
#include "../AeroCore/CompressibilityModel.h"
#include "../AeroCore/FlightEnvelope.h"
#include "../Widgets/AtmosphereChartWidget.h"
#include "../Widgets/FlightEnvelopeWidget.h"

class HighAltitudeTab : public QWidget {
    Q_OBJECT

public:
    explicit HighAltitudeTab(QWidget* parent = nullptr);

    void setAircraftProfile(const AeroCore::AircraftProfile& profile, bool resetCruiseState = true);
    void setProbeRecovery(double recovery, bool notify = true);
    void resetDefaults(const AeroCore::AircraftProfile& profile);

    // State getters for briefing & persistence
    double altitudeFt() const;
    int speedModeIndex() const;
    double speedInputValue() const;
    double deltaIsaC() const;
    double probeRecovery() const;
    double loadFactorG() const;
    bool showTextbookOverlay() const;
    const AeroCore::HighAltitudeAirspeedState& lastAirspeedState() const { return m_lastAeroState; }
    const AeroCore::AircraftOperatingState& lastOperatingState() const { return m_lastOpState; }

    // Persistence restoration
    void restoreState(double altFt, int speedMode, double speedVal, double deltaIsa, double recovery, double loadFactorG, bool showTextbook);

signals:
    void stateChanged();
    void probeRecoveryChanged(double recovery);

public slots:
    void recalculate();

private:
    void setupUI();
    void onSpeedModeChanged(int newIdx);

    AeroCore::AircraftProfile m_profile;
    AeroCore::HighAltitudeAirspeedState m_lastAeroState;
    AeroCore::AircraftOperatingState m_lastOpState;

    QDoubleSpinBox* m_altSpin = nullptr;
    QSlider* m_altSlider = nullptr;
    QComboBox* m_speedModeCombo = nullptr;
    QDoubleSpinBox* m_speedSpin = nullptr;
    QDoubleSpinBox* m_deltaIsaSpin = nullptr;
    QDoubleSpinBox* m_probeRecoverySpin = nullptr;
    QComboBox* m_loadFactorCombo = nullptr;
    QCheckBox* m_textbookOverlayCheck = nullptr;
    int m_currentSpeedMode = 0;

    QLabel* m_casLabel = nullptr;
    QLabel* m_tasLabel = nullptr;
    QLabel* m_easLabel = nullptr;
    QLabel* m_machLabel = nullptr;
    QLabel* m_dynPressLabel = nullptr;
    QLabel* m_impactPressLabel = nullptr;
    QLabel* m_satLabel = nullptr;
    QLabel* m_tatLabel = nullptr;
    QLabel* m_ramRiseLabel = nullptr;
    QLabel* m_densityLabel = nullptr;
    QLabel* m_pressureLabel = nullptr;
    QLabel* m_thrustTitleLabel = nullptr;
    QLabel* m_thrustRatioLabel = nullptr;
    QLabel* m_speedOfSoundLabel = nullptr;
    QLabel* m_buffetMarginLabel = nullptr;
    QLabel* m_crossoverLabel = nullptr;
    QLabel* m_compErrorLabel = nullptr;
    QLabel* m_icingStatusLabel = nullptr;

    AtmosphereChartWidget* m_atmoChart = nullptr;
    FlightEnvelopeWidget* m_envelopeChart = nullptr;
};
