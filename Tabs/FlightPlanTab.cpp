#include "FlightPlanTab.h"
#include "UiHelpers.h"
#include "../AeroCore/AtmosphereModel.h"
#include "../AeroCore/UnitConverter.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

namespace {
double nominalCruiseTasKts(const AeroCore::AircraftProfile& profile)
{
    const auto atmo = AeroCore::AtmosphereModel::calculate(profile.typical_cruise_alt_ft, 0.0);
    return std::clamp(std::round(profile.typical_cruise_mach * atmo.speed_of_sound_kts), 40.0, 2000.0);
}
} // namespace

FlightPlanTab::FlightPlanTab(QWidget* parent)
    : QWidget(parent)
{
    const auto presets = AeroCore::FlightEnvelope::getPresets();
    if (presets.size() > 3) {
        m_profile = presets[3];
    } else if (!presets.empty()) {
        m_profile = presets.front();
    }
    setupUI();
    setAircraftProfile(m_profile, true);
}

void FlightPlanTab::setWindGsProvider(std::function<double()> provider)
{
    m_windGsProvider = std::move(provider);
}

void FlightPlanTab::setupUI()
{
    QVBoxLayout* vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(10, 10, 10, 10);
    vLayout->setSpacing(10);

    QGroupBox* inGroup = new QGroupBox("Flight Route & Fuel Planning", this);
    QGridLayout* gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Leg Distance:"), 0, 0);
    m_distSpin = new QDoubleSpinBox(inGroup);
    m_distSpin->setRange(1.0, 20000.0);
    m_distSpin->setDecimals(1);
    m_distSpin->setValue(450.0);
    m_distSpin->setSuffix(" NM");
    gIn->addWidget(m_distSpin, 0, 1);

    gIn->addWidget(new QLabel("Ground Speed:"), 0, 2);
    QHBoxLayout* gsRow = new QHBoxLayout();
    gsRow->setSpacing(4);
    m_gsSpin = new QDoubleSpinBox(inGroup);
    m_gsSpin->setRange(10.0, 2000.0);
    m_gsSpin->setDecimals(1);
    m_gsSpin->setValue(420.0);
    m_gsSpin->setSuffix(" kt");
    gsRow->addWidget(m_gsSpin, 1);

    QPushButton* syncGsBtn = new QPushButton("⇄ Wind GS", inGroup);
    syncGsBtn->setToolTip("Sync Ground Speed from Wind & Navigation tab");
    connect(syncGsBtn, &QPushButton::clicked, this, [this]() {
        if (m_gsSpin && m_windGsProvider) {
            const double gs = m_windGsProvider();
            if (gs >= 10.0) {
                m_gsSpin->setValue(gs);
            }
        }
    });
    gsRow->addWidget(syncGsBtn);
    gIn->addLayout(gsRow, 0, 3);

    gIn->addWidget(new QLabel("Fuel Flow Rate:"), 1, 0);
    m_fuelFlowSpin = new QDoubleSpinBox(inGroup);
    m_fuelFlowSpin->setRange(1.0, 99999.0);
    m_fuelFlowSpin->setDecimals(1);
    m_fuelFlowSpin->setValue(m_profile.fuel_flow_cruise);
    m_fuelFlowSpin->setSuffix(m_profile.is_pph ? " PPH (lbs/h)" : " GPH (gal/h)");
    gIn->addWidget(m_fuelFlowSpin, 1, 1);

    gIn->addWidget(new QLabel("Reserve Rule:"), 1, 2);
    QHBoxLayout* resRow = new QHBoxLayout();
    resRow->setSpacing(4);
    m_reserveCombo = new QComboBox(inGroup);
    m_reserveCombo->addItem("IFR Reserve (45 min)", 45);
    m_reserveCombo->addItem("VFR Night (45 min)", 45);
    m_reserveCombo->addItem("VFR Day (30 min)", 30);
    m_reserveCombo->addItem("Extended Reserve (60 min)", 60);
    m_reserveCombo->addItem("Custom Reserve...", -1);
    resRow->addWidget(m_reserveCombo, 1);

    m_reserveMinSpin = new QDoubleSpinBox(inGroup);
    m_reserveMinSpin->setRange(0.0, 300.0);
    m_reserveMinSpin->setDecimals(0);
    m_reserveMinSpin->setSingleStep(5.0);
    m_reserveMinSpin->setValue(45.0);
    m_reserveMinSpin->setSuffix(" min");
    m_reserveMinSpin->setEnabled(false);
    m_reserveMinSpin->setMinimumWidth(84);
    resRow->addWidget(m_reserveMinSpin);
    gIn->addLayout(resRow, 1, 3);

    gIn->addWidget(new QLabel("Total Fuel Onboard:"), 2, 0);
    m_fuelOnboardSpin = new QDoubleSpinBox(inGroup);
    m_fuelOnboardSpin->setRange(0.0, 999999.0);
    m_fuelOnboardSpin->setDecimals(1);
    m_fuelOnboardSpin->setValue(m_profile.fuel_capacity);
    m_fuelOnboardSpin->setSuffix(m_profile.is_pph ? " lbs" : " gal");
    gIn->addWidget(m_fuelOnboardSpin, 2, 1);

    QLabel* noteLbl = new QLabel("Note: Cruise-burn estimate only; add taxi, climb, and alternate fuel per AFM/FCOM.", inGroup);
    noteLbl->setObjectName("mutedNoteLabel");
    noteLbl->setWordWrap(true);
    gIn->addWidget(noteLbl, 2, 2, 1, 2);

    connect(m_distSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FlightPlanTab::recalculate);
    connect(m_gsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FlightPlanTab::recalculate);
    connect(m_fuelFlowSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FlightPlanTab::recalculate);
    connect(m_reserveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &FlightPlanTab::updateReserveControls);
    connect(m_reserveMinSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FlightPlanTab::recalculate);
    connect(m_fuelOnboardSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &FlightPlanTab::recalculate);

    vLayout->addWidget(inGroup);

    QGroupBox* resGroup = new QGroupBox("Time, Fuel Burn & Range Computations", this);
    QGridLayout* gRes = new QGridLayout(resGroup);
    gRes->setSpacing(6);

    m_eteLabel = UiHelpers::createTelemetryCard("ESTIMATED TIME ENROUTE (ETE)", "--", CardRole::Primary, gRes, 0, 0).value;
    m_legFuelLabel = UiHelpers::createTelemetryCard("TRIP FUEL BURN", "--", CardRole::Accent, gRes, 0, 1).value;
    m_reserveFuelLabel = UiHelpers::createTelemetryCard("RESERVE FUEL", "--", CardRole::Secondary, gRes, 0, 2).value;

    m_totalFuelReqLabel = UiHelpers::createTelemetryCard("TOTAL FUEL REQUIRED", "--", CardRole::Rose, gRes, 1, 0).value;
    m_remainingFuelLabel = UiHelpers::createTelemetryCard("REMAINING AT DESTINATION", "--", CardRole::Positive, gRes, 1, 1).value;
    m_enduranceLabel = UiHelpers::createTelemetryCard("TOTAL FLIGHT ENDURANCE", "--", CardRole::Tertiary, gRes, 1, 2).value;

    m_specificRangeLabel = UiHelpers::createTelemetryCard("SPECIFIC RANGE (ECONOMY)", "--", CardRole::Neutral, gRes, 2, 0).value;
    m_maxRangeLabel = UiHelpers::createTelemetryCard("MAX RANGE (ZERO RESERVE)", "-- NM", CardRole::Primary, gRes, 2, 1).value;
    m_safeRangeLabel = UiHelpers::createTelemetryCard("SAFE RANGE (WITH RESERVE)", "-- NM", CardRole::Positive, gRes, 2, 2).value;

    vLayout->addWidget(resGroup);
    vLayout->addStretch();
}

void FlightPlanTab::updateReserveControls()
{
    if (!m_reserveCombo || !m_reserveMinSpin) return;
    const int presetMin = m_reserveCombo->currentData().toInt();
    if (presetMin < 0) {
        m_reserveMinSpin->setEnabled(true);
    } else {
        m_reserveMinSpin->setEnabled(false);
        QSignalBlocker b(m_reserveMinSpin);
        m_reserveMinSpin->setValue(static_cast<double>(presetMin));
    }
    recalculate();
}

void FlightPlanTab::setAircraftProfile(const AeroCore::AircraftProfile& profile, bool resetCruiseGs)
{
    m_profile = profile;
    {
        QSignalBlocker bFlow(m_fuelFlowSpin), bCap(m_fuelOnboardSpin), bGs(m_gsSpin);
        if (m_fuelFlowSpin) {
            m_fuelFlowSpin->setSuffix(m_profile.is_pph ? " PPH (lbs/h)" : " GPH (gal/h)");
            m_fuelFlowSpin->setValue(m_profile.fuel_flow_cruise);
        }
        if (m_fuelOnboardSpin) {
            m_fuelOnboardSpin->setSuffix(m_profile.is_pph ? " lbs" : " gal");
            m_fuelOnboardSpin->setValue(m_profile.fuel_capacity);
        }
        if (resetCruiseGs && m_gsSpin) {
            m_gsSpin->setValue(nominalCruiseTasKts(m_profile));
        }
    }
    recalculate();
}

void FlightPlanTab::resetDefaults(const AeroCore::AircraftProfile& profile)
{
    {
        QSignalBlocker bDist(m_distSpin), bRes(m_reserveCombo), bMin(m_reserveMinSpin);
        m_distSpin->setValue(profile.is_piston ? 150.0 : 450.0);
        m_reserveCombo->setCurrentIndex(0);
        m_reserveMinSpin->setValue(45.0);
        m_reserveMinSpin->setEnabled(false);
    }
    setAircraftProfile(profile, true);
}

void FlightPlanTab::restoreState(double distNm, double gsKts, double fuelFlow, double fuelOnboard, int reserveIdx, double customReserveMin)
{
    {
        QSignalBlocker b1(m_distSpin), b2(m_gsSpin), b3(m_fuelFlowSpin), b4(m_fuelOnboardSpin), b5(m_reserveCombo), b6(m_reserveMinSpin);
        m_distSpin->setValue(std::clamp(distNm, 1.0, 20000.0));
        m_gsSpin->setValue(std::clamp(gsKts, 10.0, 2000.0));
        m_fuelFlowSpin->setValue(std::clamp(fuelFlow, 1.0, 99999.0));
        m_fuelOnboardSpin->setValue(std::clamp(fuelOnboard, 0.0, 999999.0));
        const int idx = std::clamp(reserveIdx, 0, m_reserveCombo->count() - 1);
        m_reserveCombo->setCurrentIndex(idx);
        const int presetMin = m_reserveCombo->itemData(idx).toInt();
        if (presetMin < 0) {
            m_reserveMinSpin->setEnabled(true);
            m_reserveMinSpin->setValue(std::clamp(customReserveMin, 0.0, 300.0));
        } else {
            m_reserveMinSpin->setEnabled(false);
            m_reserveMinSpin->setValue(static_cast<double>(presetMin));
        }
    }
    recalculate();
}

AeroCore::FuelPlanResult FlightPlanTab::currentFuelPlan() const
{
    const double dist = legDistanceNm();
    const double gs = groundSpeedKts();
    const double flow = fuelFlowRate();
    const double resMins = reserveMinutes();
    const double onboard = fuelOnboard();
    const double density = m_profile.is_pph ? AeroCore::JETA_LB_PER_GAL : AeroCore::AVGAS_LB_PER_GAL;
    const auto ete = AeroCore::NavigationCore::calculateETE(dist, gs);
    return AeroCore::NavigationCore::calculateFuelPlan(
        ete.time_minutes, flow, resMins, onboard, dist, density, m_profile.is_pph);
}

void FlightPlanTab::recalculate()
{
    if (!m_distSpin || !m_eteLabel) return;

    const auto plan = currentFuelPlan();
    const double resMins = reserveMinutes();
    const double density = m_profile.is_pph ? AeroCore::JETA_LB_PER_GAL : AeroCore::AVGAS_LB_PER_GAL;
    const QString unit = m_profile.is_pph ? "lbs" : "gal";
    const QString altUnit = m_profile.is_pph ? "gal" : "lbs";
    auto toAlt = [&](double val) {
        return m_profile.is_pph ? (val / density) : (val * density);
    };

    m_eteLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatTime(plan.leg_time_minutes)));
    m_legFuelLabel->setText(QString("%1 %2 (%3 %4)").arg(plan.leg_fuel_used, 0, 'f', 1).arg(unit).arg(toAlt(plan.leg_fuel_used), 0, 'f', 0).arg(altUnit));
    m_reserveFuelLabel->setText(QString("%1 %2 (%3 min)").arg(plan.reserve_fuel, 0, 'f', 1).arg(unit).arg(static_cast<int>(std::round(resMins))));
    m_totalFuelReqLabel->setText(QString("%1 %2 (%3 %4)").arg(plan.total_fuel_required, 0, 'f', 1).arg(unit).arg(toAlt(plan.total_fuel_required), 0, 'f', 0).arg(altUnit));

    QString remText = QString("%1 %2").arg(plan.remaining_fuel, 0, 'f', 1).arg(unit);
    if (!plan.is_fuel_sufficient) {
        remText += " (EXHAUSTED!)";
        UiHelpers::setCardValueRole(m_remainingFuelLabel, CardRole::Danger);
    } else if (plan.is_reserve_violated) {
        remText += " (BELOW RES!)";
        UiHelpers::setCardValueRole(m_remainingFuelLabel, CardRole::Caution);
    } else {
        remText += " (OK)";
        UiHelpers::setCardValueRole(m_remainingFuelLabel, CardRole::Positive);
    }
    m_remainingFuelLabel->setText(remText);

    m_enduranceLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatTime(plan.endurance_minutes)));

    if (m_profile.is_pph) {
        m_specificRangeLabel->setText(QString("%1 NM / 100 lbs").arg(plan.specific_range_nm_lb * 100.0, 0, 'f', 2));
    } else {
        m_specificRangeLabel->setText(QString("%1 NM / Gal").arg(plan.specific_range_nm_gal, 0, 'f', 2));
    }

    m_maxRangeLabel->setText(QString("%1 NM").arg(plan.max_range_nm, 0, 'f', 0));
    m_safeRangeLabel->setText(QString("%1 NM").arg(plan.safe_range_nm, 0, 'f', 0));

    emit stateChanged();
}

double FlightPlanTab::legDistanceNm() const { return m_distSpin ? m_distSpin->value() : 450.0; }
double FlightPlanTab::groundSpeedKts() const { return m_gsSpin ? m_gsSpin->value() : 420.0; }
double FlightPlanTab::fuelFlowRate() const { return m_fuelFlowSpin ? m_fuelFlowSpin->value() : m_profile.fuel_flow_cruise; }
double FlightPlanTab::reserveMinutes() const { return m_reserveMinSpin ? m_reserveMinSpin->value() : 45.0; }
int FlightPlanTab::reserveComboIndex() const { return m_reserveCombo ? m_reserveCombo->currentIndex() : 0; }
double FlightPlanTab::fuelOnboard() const { return m_fuelOnboardSpin ? m_fuelOnboardSpin->value() : m_profile.fuel_capacity; }
