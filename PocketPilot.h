#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <vector>

#include "AeroCore/AtmosphereModel.h"
#include "AeroCore/CompressibilityModel.h"
#include "AeroCore/NavigationCore.h"
#include "AeroCore/FlightEnvelope.h"
#include "AeroCore/UnitConverter.h"

#include "Widgets/AviationIcons.h"
#include "Widgets/WindTriangleWidget.h"
#include "Widgets/AtmosphereChartWidget.h"
#include "Widgets/FlightEnvelopeWidget.h"
#include "Widgets/E6BCircularWidget.h"
#include "Widgets/RunwayCrosswindWidget.h"
#include "Widgets/HoldingPatternWidget.h"

class PocketPilot : public QMainWindow
{
    Q_OBJECT

public:
    PocketPilot(QWidget *parent = nullptr);
    ~PocketPilot();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onProfileSelected(int index);
    void onHighAltInputsChanged();
    void onWindTriangleInputsChanged();
    void onInverseWindInputsChanged();
    void onOffCourseInputsChanged();
    void onAltimetryInputsChanged();
    void onAirspeedLabInputsChanged();
    void onFuelPlanningInputsChanged();
    void onClimbDescentInputsChanged();
    void onRunwayWindInputsChanged();
    void onHoldingPatternInputsChanged();
    void onConvertSpeed(double kts);
    void onConvertDist(double nm);
    void onConvertPress(double inHg);
    void onConvertTemp(double c);
    void onConvertFuel(double gal);
    void onGenerateFlightBriefing();
    void onViewDeviationCard();

private:
    void setupUI();
    void setupStyling();
    void populateProfiles();
    void updateTabIcons();
    void generateFlightBriefing(bool switchToTab);

    // Tab Builders
    QWidget* createHighAltitudeTab();
    QWidget* createWindNavTab();
    QWidget* createAltimetryTab();
    QWidget* createAirspeedLabTab();
    QWidget* createFlightPlanTab();
    QWidget* createClimbDescentTab();
    QWidget* createE6BWheelTab();
    QWidget* createRunwayHoldTab();
    QWidget* createConverterTab();

    // Converter synchronization helpers
    void updateSpeedFromKts(double kts, QDoubleSpinBox* skipSpin = nullptr);
    void updateDistFromNm(double nm, QDoubleSpinBox* skipSpin = nullptr);
    void updatePressFromInHg(double inHg, QDoubleSpinBox* skipSpin = nullptr);
    void updateFuelFromGal(double gal, QDoubleSpinBox* skipSpin = nullptr);

    // UI Widgets
    QTabWidget *m_tabs = nullptr;
    std::vector<AviationIcons::TabIconSet> m_tabIcons;
    int m_hoveredTabIndex = -1;
    QComboBox *m_profileCombo = nullptr;
    QLabel *m_aircraftInfoBadge = nullptr;

    // High Alt Tab Widgets
    QDoubleSpinBox *m_haAltSpin = nullptr;
    QSlider *m_haAltSlider = nullptr;
    QComboBox *m_haSpeedModeCombo = nullptr;
    QDoubleSpinBox *m_haSpeedSpin = nullptr;
    QDoubleSpinBox *m_haDeltaIsaSpin = nullptr;
    QDoubleSpinBox *m_haProbeRecoverySpin = nullptr;
    int m_haCurrentSpeedMode = 0;
    AeroCore::HighAltitudeAirspeedState m_lastHaState;

    QLabel *m_haCasLabel = nullptr;
    QLabel *m_haTasLabel = nullptr;
    QLabel *m_haEasLabel = nullptr;
    QLabel *m_haMachLabel = nullptr;
    QLabel *m_haDynPressLabel = nullptr;
    QLabel *m_haImpactPressLabel = nullptr;
    QLabel *m_haSatLabel = nullptr;
    QLabel *m_haTatLabel = nullptr;
    QLabel *m_haRamRiseLabel = nullptr;
    QLabel *m_haDensityLabel = nullptr;
    QLabel *m_haPressureLabel = nullptr;
    QLabel *m_haThrustTitleLabel = nullptr;
    QLabel *m_haThrustRatioLabel = nullptr;
    QLabel *m_haSpeedOfSoundLabel = nullptr;
    QLabel *m_haBuffetMarginLabel = nullptr;
    QLabel *m_haCrossoverLabel = nullptr;
    QLabel *m_haCompErrorLabel = nullptr;
    QLabel *m_haIcingStatusLabel = nullptr;

    AtmosphereChartWidget *m_atmoChart = nullptr;
    FlightEnvelopeWidget *m_envelopeChart = nullptr;

    // Wind & Navigation Tab Widgets
    QDoubleSpinBox *m_wtCourseSpin = nullptr;
    QDoubleSpinBox *m_wtTasSpin = nullptr;
    QDoubleSpinBox *m_wtWindDirSpin = nullptr;
    QDoubleSpinBox *m_wtWindSpeedSpin = nullptr;
    QDoubleSpinBox *m_wtMagVarSpin = nullptr;
    QCheckBox *m_wtUseDevCheck = nullptr;
    QLabel *m_wtHdgLabel = nullptr;
    QLabel *m_wtMagHdgLabel = nullptr;
    QLabel *m_wtDevLabel = nullptr;
    QLabel *m_wtCompassHdgLabel = nullptr;
    QLabel *m_wtGsLabel = nullptr;
    QLabel *m_wtWcaLabel = nullptr;
    QLabel *m_wtXwLabel = nullptr;
    QLabel *m_wtHwLabel = nullptr;
    WindTriangleWidget *m_windWidget = nullptr;

    // Inverse Wind Widgets
    QDoubleSpinBox *m_invCourseSpin = nullptr;
    QDoubleSpinBox *m_invHdgSpin = nullptr;
    QDoubleSpinBox *m_invTasSpin = nullptr;
    QDoubleSpinBox *m_invGsSpin = nullptr;
    QLabel *m_invWindDirLabel = nullptr;
    QLabel *m_invWindSpeedLabel = nullptr;
    QLabel *m_invWindXwLabel = nullptr;
    QLabel *m_invWindHwLabel = nullptr;

    // 1-in-60 Off-Course Correction Widgets
    QDoubleSpinBox *m_ocDistFlownSpin = nullptr;
    QDoubleSpinBox *m_ocDistOffSpin = nullptr;
    QDoubleSpinBox *m_ocDistRemSpin = nullptr;
    QDoubleSpinBox *m_ocCurHdgSpin = nullptr;
    QComboBox *m_ocSideCombo = nullptr;
    QLabel *m_ocTeLabel = nullptr;
    QLabel *m_ocCaLabel = nullptr;
    QLabel *m_ocTotalCorrLabel = nullptr;
    QLabel *m_ocNewHdgLabel = nullptr;

    // Altimetry Widgets
    QDoubleSpinBox *m_altIndAltSpin = nullptr;
    QDoubleSpinBox *m_altSettingInHgSpin = nullptr;
    QDoubleSpinBox *m_altSettingHpaSpin = nullptr;
    QDoubleSpinBox *m_altOatSpin = nullptr;
    double m_altPressurePa = AeroCore::AtmosphereModel::P0_PA;
    QLabel *m_altPaLabel = nullptr;
    QLabel *m_altDaLabel = nullptr;
    QLabel *m_altTrueAltLabel = nullptr;
    QLabel *m_altIsaDevLabel = nullptr;
    QLabel *m_altStdTempLabel = nullptr;
    QLabel *m_altDensityRatioLabel = nullptr;

    // Airspeed Lab Widgets
    QDoubleSpinBox *m_asIasSpin = nullptr;
    QDoubleSpinBox *m_asAltSpin = nullptr;
    QDoubleSpinBox *m_asOatSpin = nullptr;
    QLabel *m_asCasLabel = nullptr;
    QLabel *m_asEasLabel = nullptr;
    QLabel *m_asTasLabel = nullptr;
    QLabel *m_asMachLabel = nullptr;
    QLabel *m_asDynPressLabel = nullptr;
    QLabel *m_asCompCorrLabel = nullptr;
    QLabel *m_asIsaDevLabel = nullptr;
    QLabel *m_asTatLabel = nullptr;
    QLabel *m_asFcLabel = nullptr;

    // Flight Planning Widgets
    QDoubleSpinBox *m_fpDistSpin = nullptr;
    QDoubleSpinBox *m_fpGsSpin = nullptr;
    QDoubleSpinBox *m_fpFuelFlowSpin = nullptr;
    QComboBox *m_fpReserveCombo = nullptr;
    QDoubleSpinBox *m_fpFuelOnboardSpin = nullptr;
    QLabel *m_fpEteLabel = nullptr;
    QLabel *m_fpLegFuelLabel = nullptr;
    QLabel *m_fpReserveFuelLabel = nullptr;
    QLabel *m_fpTotalFuelReqLabel = nullptr;
    QLabel *m_fpRemainingFuelLabel = nullptr;
    QLabel *m_fpEnduranceLabel = nullptr;
    QLabel *m_fpSpecificRangeLabel = nullptr;
    QLabel *m_fpMaxRangeLabel = nullptr;
    QLabel *m_fpSafeRangeLabel = nullptr;

    // Climb & Descent Widgets
    QDoubleSpinBox *m_cdInitialAltSpin = nullptr;
    QDoubleSpinBox *m_cdTargetAltSpin = nullptr;
    QDoubleSpinBox *m_cdVerticalSpeedSpin = nullptr;
    QDoubleSpinBox *m_cdGsSpin = nullptr;
    QLabel *m_cdTimeLabel = nullptr;
    QLabel *m_cdDistTitleLabel = nullptr;
    QLabel *m_cdDistLabel = nullptr;
    QLabel *m_cdGradTitleLabel = nullptr;
    QLabel *m_cdGradientLabel = nullptr;
    QLabel *m_cdAngleLabel = nullptr;
    QLabel *m_cdRuleTitleLabel = nullptr;
    QLabel *m_cdRuleOfThumbLabel = nullptr;
    QLabel *m_cdTarget3DegLabel = nullptr;

    // E6B Wheel Widget
    E6BCircularWidget *m_e6bWidget = nullptr;

    // Runway & Hold Widgets
    QSpinBox *m_rwNumberSpin = nullptr;
    QDoubleSpinBox *m_rwWindDirSpin = nullptr;
    QDoubleSpinBox *m_rwWindSpeedSpin = nullptr;
    QDoubleSpinBox *m_rwWindGustSpin = nullptr;
    QDoubleSpinBox *m_rwMaxXwSpin = nullptr;
    RunwayCrosswindWidget *m_rwWidget = nullptr;

    QDoubleSpinBox *m_hpInboundCourseSpin = nullptr;
    QComboBox *m_hpTurnDirCombo = nullptr;
    QDoubleSpinBox *m_hpAircraftHeadingSpin = nullptr;
    QLabel *m_hpEntryTypeLabel = nullptr;
    QLabel *m_hpEntryDescLabel = nullptr;
    HoldingPatternWidget *m_hpWidget = nullptr;

    // Converter Widgets
    QDoubleSpinBox *m_cvKtsSpin = nullptr;
    QDoubleSpinBox *m_cvMphSpin = nullptr;
    QDoubleSpinBox *m_cvKmhSpin = nullptr;
    QDoubleSpinBox *m_cvMsSpin = nullptr;

    QDoubleSpinBox *m_cvNmSpin = nullptr;
    QDoubleSpinBox *m_cvSmSpin = nullptr;
    QDoubleSpinBox *m_cvKmSpin = nullptr;
    QDoubleSpinBox *m_cvFtSpin = nullptr;

    QDoubleSpinBox *m_cvInHgSpin = nullptr;
    QDoubleSpinBox *m_cvHpaSpin = nullptr;
    QDoubleSpinBox *m_cvPsiSpin = nullptr;

    QDoubleSpinBox *m_cvCSpin = nullptr;
    QDoubleSpinBox *m_cvFSpin = nullptr;

    QDoubleSpinBox *m_cvGalSpin = nullptr;
    QDoubleSpinBox *m_cvLiterSpin = nullptr;
    QDoubleSpinBox *m_cvAvgasLbsSpin = nullptr;
    QDoubleSpinBox *m_cvJetALbsSpin = nullptr;

    QTextEdit *m_briefingText = nullptr;

    std::vector<AeroCore::AircraftProfile> m_presets;
    AeroCore::AircraftProfile m_activeProfile;
};
