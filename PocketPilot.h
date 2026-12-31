#pragma once

#include <QtGui/QIcon>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTabWidget>
#include <vector>

#include "AeroCore/FlightEnvelope.h"
#include "Widgets/AviationIcons.h"
#include "Widgets/ThemeManager.h"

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
    void onThemeSelected(int index);
    void onViewFlightBriefing();
    void onResetDefaults();
    void onShowDisclaimerDialog();

private:
    static constexpr int BRIEFING_TAB_INDEX = 8;

    void setupUI();
    void applyTheme(const ThemePalette& pal);
    void populateProfiles();
    void updateTabIcons();
    void updateBriefingHeaderButton();
    void updateAircraftBadge();
    void generateFlightBriefing();
    void loadSettings();
    void saveSettings() const;

    QTabWidget* m_tabs = nullptr;
    std::vector<QString> m_tabIconPaths;
    std::vector<AviationIcons::TabIconSet> m_tabIcons;
    int m_hoveredTabIndex = -1;
    QComboBox* m_profileCombo = nullptr;
    QComboBox* m_themeCombo = nullptr;
    QLabel* m_aircraftInfoBadge = nullptr;
    QPushButton* m_briefingBtn = nullptr;
    QIcon m_briefingBtnIconNormal;
    QIcon m_briefingBtnIconActive;
    bool m_suppressLiveBriefing = false;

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
