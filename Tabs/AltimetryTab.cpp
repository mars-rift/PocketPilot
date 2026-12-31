#include "AltimetryTab.h"
#include "UiHelpers.h"
#include "../AeroCore/UnitConverter.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

namespace {
constexpr double MIN_ALT_INHG = 25.00;
constexpr double MAX_ALT_INHG = 32.00;
constexpr double MIN_ALT_HPA = MIN_ALT_INHG * AeroCore::HPA_PER_INHG; // 846.60 hPa
constexpr double MAX_ALT_HPA = MAX_ALT_INHG * AeroCore::HPA_PER_INHG; // 1083.64 hPa
} // namespace

AltimetryTab::AltimetryTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]() { updateGuideHtml(); });
    recalculate();
}

void AltimetryTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget* leftPanel = new QWidget();
    QVBoxLayout* vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 0, 0);

    QGroupBox* inGroup = new QGroupBox("Altimeter & Environmental Inputs", leftPanel);
    QGridLayout* gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Indicated Flight / Field Altitude:"), 0, 0);
    m_indAltSpin = new QDoubleSpinBox(inGroup);
    m_indAltSpin->setRange(-1500.0, 65000.0);
    m_indAltSpin->setDecimals(0);
    m_indAltSpin->setSingleStep(500.0);
    m_indAltSpin->setValue(5000.0);
    m_indAltSpin->setSuffix(" ft");
    gIn->addWidget(m_indAltSpin, 0, 1);

    gIn->addWidget(new QLabel("QNH Station / Field Elevation:"), 1, 0);
    QHBoxLayout* elevRow = new QHBoxLayout();
    elevRow->setSpacing(6);
    m_stationElevSpin = new QDoubleSpinBox(inGroup);
    m_stationElevSpin->setRange(-1500.0, 16000.0);
    m_stationElevSpin->setDecimals(0);
    m_stationElevSpin->setSingleStep(100.0);
    m_stationElevSpin->setValue(0.0);
    m_stationElevSpin->setSuffix(" ft MSL");
    m_stationElevSpin->setToolTip("Elevation of the QNH reporting station / aerodrome (temperature error is zero at station elevation)");
    elevRow->addWidget(m_stationElevSpin, 1);

    QPushButton* matchFieldBtn = new QPushButton("On Field", inGroup);
    matchFieldBtn->setToolTip("Set Station Elevation equal to Indicated Altitude (parked at field)");
    connect(matchFieldBtn, &QPushButton::clicked, this, [this]() {
        m_stationElevSpin->setValue(std::clamp(m_indAltSpin->value(), m_stationElevSpin->minimum(), m_stationElevSpin->maximum()));
    });
    elevRow->addWidget(matchFieldBtn);
    gIn->addLayout(elevRow, 1, 1);

    gIn->addWidget(new QLabel("Altimeter Setting (inHg):"), 2, 0);
    m_settingInHgSpin = new QDoubleSpinBox(inGroup);
    m_settingInHgSpin->setRange(MIN_ALT_INHG, MAX_ALT_INHG);
    m_settingInHgSpin->setSingleStep(0.01);
    m_settingInHgSpin->setDecimals(2);
    m_settingInHgSpin->setValue(29.92);
    m_settingInHgSpin->setSuffix(" inHg");
    gIn->addWidget(m_settingInHgSpin, 2, 1);

    gIn->addWidget(new QLabel("Altimeter Setting (QNH hPa):"), 3, 0);
    m_settingHpaSpin = new QDoubleSpinBox(inGroup);
    m_settingHpaSpin->setRange(MIN_ALT_HPA, MAX_ALT_HPA);
    m_settingHpaSpin->setSingleStep(0.25);
    m_settingHpaSpin->setDecimals(2);
    m_settingHpaSpin->setValue(1013.25);
    m_settingHpaSpin->setSuffix(" hPa");
    gIn->addWidget(m_settingHpaSpin, 3, 1);

    connect(m_settingInHgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val) {
        m_altPressurePa = val * AeroCore::PA_PER_INHG;
        {
            QSignalBlocker b(m_settingHpaSpin);
            m_settingHpaSpin->setValue(AeroCore::UnitConverter::inHgToHpa(val));
        }
        recalculate();
    });
    connect(m_settingHpaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val) {
        m_altPressurePa = val * 100.0;
        {
            QSignalBlocker b(m_settingInHgSpin);
            m_settingInHgSpin->setValue(AeroCore::UnitConverter::hpaToInHg(val));
        }
        recalculate();
    });

    gIn->addWidget(new QLabel("Outside Air Temperature (OAT):"), 4, 0);
    QHBoxLayout* oatRow = new QHBoxLayout();
    oatRow->setSpacing(6);
    m_oatSpin = new QDoubleSpinBox(inGroup);
    m_oatSpin->setRange(-95.0, 60.0);
    m_oatSpin->setDecimals(1);
    m_oatSpin->setValue(25.0);
    m_oatSpin->setSuffix(" °C");
    oatRow->addWidget(m_oatSpin, 1);

    QPushButton* setIsaBtn = new QPushButton("Set ISA OAT", inGroup);
    setIsaBtn->setToolTip("Set Outside Air Temperature to standard ISA temperature for current Pressure Altitude");
    connect(setIsaBtn, &QPushButton::clicked, this, [this]() {
        if (m_oatSpin) {
            m_oatSpin->setValue(AeroCore::AtmosphereModel::isaTemperatureC(pressureAltFt()));
        }
    });
    oatRow->addWidget(setIsaBtn);
    gIn->addLayout(oatRow, 4, 1);

    connect(m_indAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AltimetryTab::recalculate);
    connect(m_stationElevSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AltimetryTab::recalculate);
    connect(m_oatSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AltimetryTab::recalculate);

    vLeft->addWidget(inGroup);

    QGroupBox* resGroup = new QGroupBox("Calculated Altimetry & Atmospheric Density", leftPanel);
    QGridLayout* gRes = new QGridLayout(resGroup);
    gRes->setSpacing(6);

    m_paLabel = UiHelpers::createTelemetryCard("PRESSURE ALTITUDE (PA)", "-- ft", CardRole::Primary, gRes, 0, 0).value;
    m_daLabel = UiHelpers::createTelemetryCard("DENSITY ALTITUDE (DA)", "-- ft", CardRole::Accent, gRes, 0, 1).value;
    m_trueAltIcaoLabel = UiHelpers::createTelemetryCard("ICAO TRUE ALTITUDE (PANS-OPS)", "-- ft", CardRole::Positive, gRes, 1, 0).value;
    m_trueAltE6BLabel = UiHelpers::createTelemetryCard("E6-B TRUE ALT (APPROX REF)", "-- ft", CardRole::Neutral, gRes, 1, 1).value;
    m_isaDevLabel = UiHelpers::createTelemetryCard("ISA DEV (ΔISA)", "-- °C", CardRole::Secondary, gRes, 2, 0).value;
    m_stdTempLabel = UiHelpers::createTelemetryCard("STANDARD TEMP AT PA", "-- °C", CardRole::Neutral, gRes, 2, 1).value;
    m_densityRatioLabel = UiHelpers::createTelemetryCard("DENSITY RATIO (σ)", "--", CardRole::Tertiary, gRes, 3, 0).value;
    m_geomAltLabel = UiHelpers::createTelemetryCard("GEOMETRIC ALT (GNSS REF)", "-- ft", CardRole::SoftPrimary, gRes, 3, 1).value;

    vLeft->addWidget(resGroup);
    vLeft->addStretch();

    hLayout->addWidget(UiHelpers::wrapInScrollArea(leftPanel), 1);

    m_infoBox = new QTextEdit(this);
    m_infoBox->setReadOnly(true);
    updateGuideHtml();
    hLayout->addWidget(m_infoBox, 1);
}

void AltimetryTab::updateGuideHtml()
{
    if (!m_infoBox) return;
    const auto& pal = ThemeManager::currentPalette();
    m_infoBox->setHtml(QStringLiteral(R"(
        <h3 style='color: %1;'>Altimetry &amp; Density Altitude Guide</h3>
        <p><b>Pressure Altitude (PA):</b> Geopotential height in the ISA standard atmosphere corresponding to local static pressure via the exact AS8009 Kollsman law (29.921 inHg / 1013.25 hPa standard).</p>
        <p><b>Density Altitude (DA):</b> Pressure altitude corrected for non-standard temperature across all three ICAO ISA layers (0–32 km / 0–104,987 ft).</p>
        <p><b>ICAO True Altitude (PANS-OPS Doc 8168 — Primary):</b> Integrates hydrostatic column error <i>dH<sub>true</sub> = (1 + ΔISA / T<sub>ISA</sub>(z)) dz</i> from the <b>QNH Station Elevation</b> up to aircraft altitude. At station elevation, QNH temperature error is zero.</p>
        <p><b>E6-B True Altitude (Secondary Ref):</b> Classic mechanical slide-rule single-point ratio <i>H<sub>st</sub> + (H<sub>ind</sub> − H<sub>st</sub>)·(T<sub>act</sub>/T<sub>ISA</sub>)</i>, shown for cross-check against physical E6-B wheels.</p>
        <p><b>Geopotential vs. Geometric Altitude:</b> Barometric ISA altitude is geopotential (<i>H</i>); GPS/GNSS measures geometric height (<i>Z</i>), which reads ~173 ft higher at FL600.</p>
        <hr style='border: 1px solid %2;'/>
        <h4 style='color: %3;'>Standard Atmospheric Reference (ISA Sea Level)</h4>
        <ul>
            <li>Standard Temperature: <b>15.0°C (59.0°F)</b></li>
            <li>Standard Pressure: <b>29.921 inHg (1013.25 hPa)</b></li>
            <li>Troposphere Lapse Rate: <b>-1.98°C per 1,000 ft (-6.5°C/km)</b></li>
            <li>Tropopause Altitude: <b>36,089 ft (-56.5°C isothermal to 65,617 ft)</b></li>
        </ul>
        <p style='color: %4;'><b>Cold-Weather Caution:</b> <i>"High to Low, Look Out Below"</i> — in sub-ISA temperatures, True Altitude is lower than Indicated Altitude above the QNH station.</p>
    )").arg(pal.primary, pal.border, pal.secondary, pal.caution));
}

void AltimetryTab::recalculate()
{
    if (!m_indAltSpin || !m_paLabel) return;

    const double indAlt = m_indAltSpin->value();
    const double stationElev = m_stationElevSpin->value();
    const double qnhHpa = m_altPressurePa / 100.0;
    const double oat = m_oatSpin->value();

    const double pa = AeroCore::AtmosphereModel::calculatePressureAltitudeQNH(indAlt, qnhHpa);
    const double da = AeroCore::AtmosphereModel::calculateDensityAltitude(pa, oat);
    const double trueIcao = AeroCore::AtmosphereModel::calculateTrueAltitude(indAlt, pa, oat, stationElev);
    const double trueE6B = AeroCore::AtmosphereModel::calculateTrueAltitudeE6B(indAlt, pa, oat, stationElev);
    const double geomFt = AeroCore::AtmosphereModel::geopotentialToGeometricFt(trueIcao);
    const double stdTemp = AeroCore::AtmosphereModel::isaTemperatureC(pa);
    const double deltaIsa = oat - stdTemp;
    const AeroCore::AtmosphereState atmo = AeroCore::AtmosphereModel::calculate(pa, deltaIsa);

    m_paLabel->setText(QString("%1 FT").arg(static_cast<int>(std::round(pa))));
    m_daLabel->setText(QString("%1 FT").arg(static_cast<int>(std::round(da))));
    if (da - pa > 3000.0) {
        UiHelpers::setCardValueRole(m_daLabel, CardRole::Danger);
    } else if (da - pa > 1500.0) {
        UiHelpers::setCardValueRole(m_daLabel, CardRole::Caution);
    } else {
        UiHelpers::setCardValueRole(m_daLabel, CardRole::Secondary);
    }

    const double icaoDiff = trueIcao - indAlt;
    m_trueAltIcaoLabel->setText(QString("%1 FT (%2 ft)")
        .arg(static_cast<int>(std::round(trueIcao)))
        .arg(UiHelpers::formatSigned(icaoDiff, 0)));
    UiHelpers::setCardValueRole(m_trueAltIcaoLabel, (icaoDiff < -100.0) ? CardRole::Caution : CardRole::Positive);

    const double e6bDiff = trueE6B - indAlt;
    m_trueAltE6BLabel->setText(QString("%1 FT (%2 ft)")
        .arg(static_cast<int>(std::round(trueE6B)))
        .arg(UiHelpers::formatSigned(e6bDiff, 0)));

    m_isaDevLabel->setText(QString("ISA %1 °C").arg(UiHelpers::formatSigned(deltaIsa, 1)));
    m_stdTempLabel->setText(QString("%1 °C (%2 °F)")
        .arg(stdTemp, 0, 'f', 1)
        .arg(AeroCore::UnitConverter::cToF(stdTemp), 0, 'f', 1));
    m_densityRatioLabel->setText(QString("%1 (ρ=%2 kg/m³)")
        .arg(atmo.density_ratio_sigma, 0, 'f', 4)
        .arg(atmo.density_kgm3, 0, 'f', 3));
    m_geomAltLabel->setText(QString("%1 FT (%2 ft)")
        .arg(static_cast<int>(std::round(geomFt)))
        .arg(UiHelpers::formatSigned(geomFt - trueIcao, 0)));

    emit stateChanged();
}

void AltimetryTab::resetDefaults()
{
    restoreState(5000.0, 0.0, AeroCore::AtmosphereModel::P0_PA, 25.0);
}

void AltimetryTab::restoreState(double indAltFt, double stationElevFt, double pressurePa, double oatC)
{
    m_altPressurePa = std::clamp(pressurePa, MIN_ALT_HPA * 100.0, MAX_ALT_HPA * 100.0);
    {
        QSignalBlocker b1(m_indAltSpin), b2(m_stationElevSpin), b3(m_settingInHgSpin), b4(m_settingHpaSpin), b5(m_oatSpin);
        m_indAltSpin->setValue(std::clamp(indAltFt, -1500.0, 65000.0));
        m_stationElevSpin->setValue(std::clamp(stationElevFt, -1500.0, 16000.0));
        m_settingHpaSpin->setValue(m_altPressurePa / 100.0);
        m_settingInHgSpin->setValue(m_altPressurePa / AeroCore::PA_PER_INHG);
        m_oatSpin->setValue(std::clamp(oatC, -95.0, 60.0));
    }
    recalculate();
}

double AltimetryTab::indicatedAltFt() const { return m_indAltSpin ? m_indAltSpin->value() : 5000.0; }
double AltimetryTab::stationElevFt() const { return m_stationElevSpin ? m_stationElevSpin->value() : 0.0; }
double AltimetryTab::oatC() const { return m_oatSpin ? m_oatSpin->value() : 25.0; }
double AltimetryTab::pressureAltFt() const
{
    return AeroCore::AtmosphereModel::calculatePressureAltitudeQNH(indicatedAltFt(), m_altPressurePa / 100.0);
}
double AltimetryTab::densityAltFt() const
{
    return AeroCore::AtmosphereModel::calculateDensityAltitude(pressureAltFt(), oatC());
}
double AltimetryTab::trueAltIcaoFt() const
{
    return AeroCore::AtmosphereModel::calculateTrueAltitude(indicatedAltFt(), pressureAltFt(), oatC(), stationElevFt());
}
double AltimetryTab::trueAltE6BFt() const
{
    return AeroCore::AtmosphereModel::calculateTrueAltitudeE6B(indicatedAltFt(), pressureAltFt(), oatC(), stationElevFt());
}
