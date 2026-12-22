#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <vector>

#include "AeroCore/FlightEnvelope.h"
#include "Widgets/AviationIcons.h"

class HighAltitudeTab;
class WindNavTab;
class AltimetryTab;
class AirspeedLabTab;
class FlightPlanTab;
class ClimbDescentTab;
class E6BWheelTab;
class RunwayHoldTab;
class ConverterLogTab;

class PocketPilot : public QMainWindow
{
    Q_OBJECT

public:
    explicit PocketPilot(QWidget* parent = nullptr);
    ~PocketPilot() override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onProfileSelected(int index);
    void onGenerateFlightBriefing();
    void onResetDefaults();
    void onShowDisclaimerDialog();

private:
    void setupUI();
    void setupStyling();
    void populateProfiles();
    void updateTabIcons();
    void updateAircraftBadge();
    void generateFlightBriefing(bool switchToTab);
    void loadSettings();
    void saveSettings() const;

    QTabWidget* m_tabs = nullptr;
    std::vector<AviationIcons::TabIconSet> m_tabIcons;
    int m_hoveredTabIndex = -1;
    QComboBox* m_profileCombo = nullptr;
    QLabel* m_aircraftInfoBadge = nullptr;

    // Modular Tab Controllers
    HighAltitudeTab* m_highAltTab = nullptr;
    WindNavTab* m_windNavTab = nullptr;
    AltimetryTab* m_altimetryTab = nullptr;
    AirspeedLabTab* m_airspeedLabTab = nullptr;
    FlightPlanTab* m_flightPlanTab = nullptr;
    ClimbDescentTab* m_climbDescentTab = nullptr;
    E6BWheelTab* m_e6bWheelTab = nullptr;
    RunwayHoldTab* m_runwayHoldTab = nullptr;
    ConverterLogTab* m_converterLogTab = nullptr;

    std::vector<AeroCore::AircraftProfile> m_presets;
    AeroCore::AircraftProfile m_activeProfile;
};
