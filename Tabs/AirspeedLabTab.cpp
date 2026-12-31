#include "AirspeedLabTab.h"
#include "UiHelpers.h"
#include "../AeroCore/AtmosphereModel.h"
#include "../AeroCore/CompressibilityModel.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

AirspeedLabTab::AirspeedLabTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]() { updateGuideHtml(); });
    recalculate();
}

void AirspeedLabTab::setHighAltStateProvider(std::function<HighAltSyncState()> provider)
{
    m_highAltProvider = std::move(provider);
}

void AirspeedLabTab::setupUI()
{
    QVBoxLayout* vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(10, 10, 10, 10);
    vLayout->setSpacing(10);

    QGroupBox* inGroup = new QGroupBox("Airspeed Calibration & Compressibility Analyzer", this);
    QGridLayout* gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Calibrated Airspeed (CAS):"), 0, 0);
    m_casSpin = new QDoubleSpinBox(inGroup);
    m_casSpin->setRange(1.0, 1200.0);
    m_casSpin->setDecimals(1);
    m_casSpin->setValue(280.0);
    m_casSpin->setSuffix(" kt");
    gIn->addWidget(m_casSpin, 0, 1);

    gIn->addWidget(new QLabel("Pressure Altitude:"), 0, 2);
    m_altSpin = new QDoubleSpinBox(inGroup);
    m_altSpin->setRange(0.0, 65000.0);
    m_altSpin->setDecimals(0);
    m_altSpin->setSingleStep(1000.0);
    m_altSpin->setValue(35000.0);
    m_altSpin->setSuffix(" ft");
    gIn->addWidget(m_altSpin, 0, 3);

    gIn->addWidget(new QLabel("Outside Air Temperature (OAT):"), 1, 0);
    m_oatSpin = new QDoubleSpinBox(inGroup);
    m_oatSpin->setRange(-95.0, 60.0);
    m_oatSpin->setDecimals(1);
    m_oatSpin->setValue(-54.3);
    m_oatSpin->setSuffix(" °C");
    gIn->addWidget(m_oatSpin, 1, 1);

    gIn->addWidget(new QLabel("Probe Recovery (r):"), 1, 2);
    m_recoverySpin = new QDoubleSpinBox(inGroup);
    m_recoverySpin->setRange(0.70, 1.00);
    m_recoverySpin->setDecimals(2);
    m_recoverySpin->setSingleStep(0.01);
    m_recoverySpin->setValue(0.98);
    m_recoverySpin->setToolTip("Synchronized with High-Altitude & Aero tab probe recovery factor");
    gIn->addWidget(m_recoverySpin, 1, 3);

    QPushButton* setIsaBtn = new QPushButton("Set ISA Std OAT for Altitude", inGroup);
    connect(setIsaBtn, &QPushButton::clicked, this, [this]() {
        if (m_oatSpin && m_altSpin) {
            m_oatSpin->setValue(AeroCore::AtmosphereModel::isaTemperatureC(m_altSpin->value()));
        }
    });
    gIn->addWidget(setIsaBtn, 2, 0, 1, 2);

    QPushButton* syncHighAltBtn = new QPushButton("⇄ Sync High-Alt State", inGroup);
    syncHighAltBtn->setToolTip("Sync CAS, Altitude, and SAT/OAT from High-Altitude & Aero tab");
    connect(syncHighAltBtn, &QPushButton::clicked, this, [this]() {
        if (!m_highAltProvider) return;
        const auto st = m_highAltProvider();
        {
            QSignalBlocker b1(m_casSpin), b2(m_altSpin), b3(m_oatSpin);
            m_casSpin->setValue(std::clamp(st.cas_kts, m_casSpin->minimum(), m_casSpin->maximum()));
            m_altSpin->setValue(std::clamp(st.alt_ft, m_altSpin->minimum(), m_altSpin->maximum()));
            m_oatSpin->setValue(std::clamp(st.oat_c, m_oatSpin->minimum(), m_oatSpin->maximum()));
        }
        recalculate();
    });
    gIn->addWidget(syncHighAltBtn, 2, 2, 1, 2);

    connect(m_casSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AirspeedLabTab::recalculate);
    connect(m_altSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AirspeedLabTab::recalculate);
    connect(m_oatSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AirspeedLabTab::recalculate);
    connect(m_recoverySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val) {
        recalculate();
        emit probeRecoveryChanged(val);
    });

    vLayout->addWidget(inGroup);

    QGroupBox* cardGroup = new QGroupBox("Airspeed Hierarchy & Aerodynamic Quantities", this);
    QGridLayout* gCards = new QGridLayout(cardGroup);
    gCards->setSpacing(6);

    m_casLabel = UiHelpers::createTelemetryCard("1. CALIBRATED AIRSPEED (CAS)", "-- kt", CardRole::Primary, gCards, 0, 0).value;
    m_easLabel = UiHelpers::createTelemetryCard("2. EQUIVALENT AIRSPEED (EAS)", "-- kt", CardRole::Secondary, gCards, 0, 1).value;
    m_tasLabel = UiHelpers::createTelemetryCard("3. TRUE AIRSPEED (TAS)", "-- kt", CardRole::Accent, gCards, 0, 2).value;

    m_machLabel = UiHelpers::createTelemetryCard("4. MACH NUMBER (M)", "-- M", CardRole::Rose, gCards, 1, 0).value;
    m_dynPressLabel = UiHelpers::createTelemetryCard("DYNAMIC PRESSURE (q)", "-- PSF", CardRole::Neutral, gCards, 1, 1).value;
    m_compCorrLabel = UiHelpers::createTelemetryCard("COMPRESSIBILITY ERROR", "-- kt", CardRole::Coral, gCards, 1, 2).value;

    m_isaDevLabel = UiHelpers::createTelemetryCard("ISA TEMP DEV (ΔISA)", "-- °C", CardRole::SoftPrimary, gCards, 2, 0).value;
    m_tatLabel = UiHelpers::createTelemetryCard("TOTAL AIR TEMP (TAT / ΔT)", "-- °C", CardRole::Rose, gCards, 2, 1).value;
    m_fcLabel = UiHelpers::createTelemetryCard("COMP. FACTOR (EAS / CAS)", "--", CardRole::Positive, gCards, 2, 2).value;

    vLayout->addWidget(cardGroup);

    m_explText = new QTextEdit(this);
    m_explText->setReadOnly(true);
    updateGuideHtml();
    vLayout->addWidget(m_explText);
}

void AirspeedLabTab::updateGuideHtml()
{
    if (!m_explText) return;
    const auto& pal = ThemeManager::currentPalette();
    m_explText->setHtml(QStringLiteral(R"(
        <h3 style='color: %1;'>Airspeed Hierarchy in Compressible &amp; Supersonic Flight</h3>
        <p><b>Indicated (IAS) → Calibrated (CAS):</b> Corrected for pitot-static installation and instrument position errors (input CAS directly above).</p>
        <p><b>Calibrated (CAS) → Equivalent (EAS):</b> Corrected for adiabatic air compressibility via subsonic isentropic flow (M ≤ 1.0) or the <b>Rayleigh Pitot normal-shock</b> equation (M &gt; 1.0). Dynamic compression makes CAS read higher than EAS at altitude (<i>f</i> = EAS / CAS ≤ 1.0).</p>
        <p><b>Equivalent (EAS) → True (TAS):</b> Corrected for ambient air density ratio <b>σ = ρ / ρ<sub>0</sub></b>: <b>TAS = EAS / √σ</b>.</p>
        <p><b>Mach Number (M):</b> Ratio of true airspeed to local speed of sound: <b>M = TAS / a(T)</b>, where <b>a(T) = √(γ · R · T)</b>.</p>
    )").arg(pal.primary));
}

void AirspeedLabTab::setProbeRecovery(double recovery, bool notify)
{
    if (!m_recoverySpin) return;
    const double clamped = std::clamp(recovery, 0.70, 1.00);
    if (std::abs(m_recoverySpin->value() - clamped) < 1e-4) return;
    {
        QSignalBlocker b(m_recoverySpin);
        m_recoverySpin->setValue(clamped);
    }
    recalculate();
    if (notify) {
        emit probeRecoveryChanged(clamped);
    }
}

void AirspeedLabTab::resetDefaults()
{
    restoreState(280.0, 35000.0, -54.3, 0.98);
}

void AirspeedLabTab::restoreState(double casKts, double altFt, double oatC, double recovery)
{
    {
        QSignalBlocker b1(m_casSpin), b2(m_altSpin), b3(m_oatSpin), b4(m_recoverySpin);
        m_casSpin->setValue(std::clamp(casKts, 1.0, 1200.0));
        m_altSpin->setValue(std::clamp(altFt, 0.0, 65000.0));
        m_oatSpin->setValue(std::clamp(oatC, -95.0, 60.0));
        m_recoverySpin->setValue(std::clamp(recovery, 0.70, 1.00));
    }
    recalculate();
}

double AirspeedLabTab::casKts() const { return m_casSpin ? m_casSpin->value() : 280.0; }
double AirspeedLabTab::altitudeFt() const { return m_altSpin ? m_altSpin->value() : 35000.0; }
double AirspeedLabTab::oatC() const { return m_oatSpin ? m_oatSpin->value() : -54.3; }
double AirspeedLabTab::probeRecovery() const
{
    return m_recoverySpin ? m_recoverySpin->value() : 0.98;
}

void AirspeedLabTab::recalculate()
{
    if (!m_casSpin || !m_tasLabel) return;

    const double cas = m_casSpin->value();
    const double alt = m_altSpin->value();
    const double oat = m_oatSpin->value();
    const double recovery = m_recoverySpin ? m_recoverySpin->value() : 0.98;
    const double stdTemp = AeroCore::AtmosphereModel::isaTemperatureC(alt);
    const double deltaIsa = oat - stdTemp;

    const auto state = AeroCore::CompressibilityModel::fromCAS(cas, alt, deltaIsa, recovery);

    m_casLabel->setText(QString("%1 KT").arg(state.cas_kts, 0, 'f', 1));
    m_easLabel->setText(QString("%1 KT (%2)").arg(state.eas_kts, 0, 'f', 1).arg(UiHelpers::formatSigned(state.eas_minus_cas_kts, 1)));
    m_tasLabel->setText(QString("%1 KT").arg(state.tas_kts, 0, 'f', 1));
    m_machLabel->setText(QString("M %1%2").arg(state.mach, 0, 'f', 3).arg(state.supersonic ? " (SUP)" : ""));
    m_dynPressLabel->setText(QString("%1 PSF (%2 Pa)").arg(state.dynamic_pressure_psf, 0, 'f', 1).arg(state.dynamic_pressure_pa, 0, 'f', 0));
    m_compCorrLabel->setText(QString("%1 KT vs Incomp").arg(UiHelpers::formatSigned(state.compressibility_error_kts, 1)));
    m_isaDevLabel->setText(QString("ISA %1 °C").arg(UiHelpers::formatSigned(deltaIsa, 1)));
    m_tatLabel->setText(QString("%1 °C (%2 °C)").arg(state.tat_c, 0, 'f', 1).arg(UiHelpers::formatSigned(state.ram_rise_c, 1)));
    m_fcLabel->setText(QString("%1").arg(state.compressibility_factor_fc, 0, 'f', 4));
}
