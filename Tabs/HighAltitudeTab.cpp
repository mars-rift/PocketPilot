#include "HighAltitudeTab.h"
#include "UiHelpers.h"
#include "../AeroCore/UnitConverter.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

HighAltitudeTab::HighAltitudeTab(QWidget* parent)
    : QWidget(parent)
{
    const auto presets = AeroCore::FlightEnvelope::getPresets();
    if (presets.size() > 3) {
        m_profile = presets[3];
    } else if (!presets.empty()) {
        m_profile = presets.front();
    }
    setupUI();
    recalculate();
}

void HighAltitudeTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    // Left Panel: Controls & Telemetry Cards
    QWidget* leftPanel = new QWidget();
    QVBoxLayout* vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 4, 0);
    vLeft->setSpacing(10);

    QGroupBox* inputGroup = new QGroupBox("High-Altitude Flight Parameters", leftPanel);
    QGridLayout* gInputs = new QGridLayout(inputGroup);
    gInputs->setSpacing(8);

    // Row 0: Altitude (SpinBox + Slider, FL0 - FL650)
    gInputs->addWidget(new QLabel("Flight Altitude (ft / FL):"), 0, 0);
    m_altSpin = new QDoubleSpinBox(inputGroup);
    m_altSpin->setRange(0.0, 65000.0);
    m_altSpin->setDecimals(0);
    m_altSpin->setSingleStep(500.0);
    m_altSpin->setValue(37000.0);
    m_altSpin->setSuffix(" ft");
    gInputs->addWidget(m_altSpin, 0, 1);

    m_altSlider = new QSlider(Qt::Horizontal, inputGroup);
    m_altSlider->setRange(0, 650);
    m_altSlider->setValue(370);
    gInputs->addWidget(m_altSlider, 0, 2, 1, 2);

    connect(m_altSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val) {
        {
            QSignalBlocker b(m_altSlider);
            m_altSlider->setValue(static_cast<int>(std::round(val / 100.0)));
        }
        recalculate();
    });
    connect(m_altSlider, &QSlider::valueChanged, this, [this](int val) {
        {
            QSignalBlocker b(m_altSpin);
            m_altSpin->setValue(val * 100.0);
        }
        recalculate();
    });

    // Row 1: Speed Mode + Speed SpinBox
    gInputs->addWidget(new QLabel("Speed Input Mode:"), 1, 0);
    m_speedModeCombo = new QComboBox(inputGroup);
    m_speedModeCombo->addItem("Calibrated Airspeed (CAS)");
    m_speedModeCombo->addItem("Mach Number (M)");
    m_speedModeCombo->addItem("True Airspeed (TAS)");
    gInputs->addWidget(m_speedModeCombo, 1, 1);

    m_speedSpin = new QDoubleSpinBox(inputGroup);
    m_speedSpin->setRange(1.0, 1800.0);
    m_speedSpin->setDecimals(1);
    m_speedSpin->setSingleStep(5.0);
    m_speedSpin->setValue(280.0);
    m_speedSpin->setSuffix(" kt");
    gInputs->addWidget(m_speedSpin, 1, 2, 1, 2);

    connect(m_speedModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &HighAltitudeTab::onSpeedModeChanged);
    connect(m_speedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &HighAltitudeTab::recalculate);

    // Row 2: Delta ISA and Probe Recovery
    gInputs->addWidget(new QLabel("ISA Temp Deviation (ΔISA):"), 2, 0);
    m_deltaIsaSpin = new QDoubleSpinBox(inputGroup);
    m_deltaIsaSpin->setRange(-40.0, 40.0);
    m_deltaIsaSpin->setDecimals(1);
    m_deltaIsaSpin->setSingleStep(1.0);
    m_deltaIsaSpin->setValue(0.0);
    m_deltaIsaSpin->setSuffix(" °C");
    gInputs->addWidget(m_deltaIsaSpin, 2, 1);

    gInputs->addWidget(new QLabel("Probe Recovery (r):"), 2, 2);
    m_probeRecoverySpin = new QDoubleSpinBox(inputGroup);
    m_probeRecoverySpin->setRange(0.70, 1.00);
    m_probeRecoverySpin->setDecimals(2);
    m_probeRecoverySpin->setSingleStep(0.01);
    m_probeRecoverySpin->setValue(0.98);
    gInputs->addWidget(m_probeRecoverySpin, 2, 3);

    connect(m_deltaIsaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &HighAltitudeTab::recalculate);
    connect(m_probeRecoverySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val) {
        recalculate();
        emit probeRecoveryChanged(val);
    });

    // Row 3: Buffet Load Factor Selector + Optional Textbook Constant-C_L,max Reference Overlay
    gInputs->addWidget(new QLabel("Buffet Load Factor (n):"), 3, 0);
    m_loadFactorCombo = new QComboBox(inputGroup);
    m_loadFactorCombo->addItem("1.3g Maneuver Margin (ICAO)", 1.30);
    m_loadFactorCombo->addItem("1.0g Wings-Level Stall", 1.00);
    m_loadFactorCombo->addItem("1.15g (30° Bank)", 1.1547);
    m_loadFactorCombo->addItem("1.41g (45° Bank)", 1.4142);
    m_loadFactorCombo->setToolTip("Load factor applied to low-speed transonic C_L,max(M) buffet boundary");
    gInputs->addWidget(m_loadFactorCombo, 3, 1);

    m_textbookOverlayCheck = new QCheckBox("1.0g Const-CLmax Ref Overlay", inputGroup);
    m_textbookOverlayCheck->setChecked(false);
    m_textbookOverlayCheck->setToolTip("Optional dashed overlay showing textbook 1.0g constant-C_L,max stall curve (off by default)");
    gInputs->addWidget(m_textbookOverlayCheck, 3, 2, 1, 2);

    connect(m_loadFactorCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        if (m_envelopeChart) {
            m_envelopeChart->setLoadFactor(loadFactorG());
        }
        recalculate();
    });
    connect(m_textbookOverlayCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_envelopeChart) {
            m_envelopeChart->setShowTextbookOverlay(checked);
        }
        emit stateChanged();
    });

    vLeft->addWidget(inputGroup);

    // Telemetry Cards Grid (6 x 3)
    QGroupBox* telemetryGroup = new QGroupBox("High-Altitude Telemetry & Compressibility", leftPanel);
    QGridLayout* gCards = new QGridLayout(telemetryGroup);
    gCards->setSpacing(6);

    m_casLabel = UiHelpers::createTelemetryCard("CALIBRATED AIRSPEED (CAS)", "-- kt", CardRole::SoftPrimary, gCards, 0, 0).value;
    m_tasLabel = UiHelpers::createTelemetryCard("TRUE AIRSPEED (TAS)", "-- kt", CardRole::Primary, gCards, 0, 1).value;
    m_easLabel = UiHelpers::createTelemetryCard("EQUIVALENT AIRSPEED (EAS)", "-- kt", CardRole::Secondary, gCards, 0, 2).value;

    m_machLabel = UiHelpers::createTelemetryCard("MACH NUMBER (M)", "-- M", CardRole::Accent, gCards, 1, 0).value;
    m_speedOfSoundLabel = UiHelpers::createTelemetryCard("SPEED OF SOUND (a)", "-- kt", CardRole::Tertiary, gCards, 1, 1).value;
    m_compErrorLabel = UiHelpers::createTelemetryCard("COMP. DIVERGENCE / f", "-- kt", CardRole::Coral, gCards, 1, 2).value;

    m_satLabel = UiHelpers::createTelemetryCard("STATIC AIR TEMP (SAT)", "-- °C", CardRole::SoftPrimary, gCards, 2, 0).value;
    m_tatLabel = UiHelpers::createTelemetryCard("TOTAL AIR TEMP (TAT)", "-- °C", CardRole::Rose, gCards, 2, 1).value;
    m_ramRiseLabel = UiHelpers::createTelemetryCard("RAM TEMP RISE (ΔT)", "+-- °C", CardRole::Accent, gCards, 2, 2).value;

    m_pressureLabel = UiHelpers::createTelemetryCard("AMBIENT PRESSURE (P)", "-- hPa", CardRole::Neutral, gCards, 3, 0).value;
    m_densityLabel = UiHelpers::createTelemetryCard("DENSITY RATIO (σ)", "--", CardRole::Positive, gCards, 3, 1).value;
    auto propCard = UiHelpers::createTelemetryCard("TURBOFAN THRUST RATIO", "-- %", CardRole::Accent, gCards, 3, 2);
    m_thrustTitleLabel = propCard.title;
    m_thrustRatioLabel = propCard.value;

    m_dynPressLabel = UiHelpers::createTelemetryCard("DYNAMIC PRESSURE (q)", "-- PSF", CardRole::Primary, gCards, 4, 0).value;
    m_impactPressLabel = UiHelpers::createTelemetryCard("IMPACT PRESSURE (qc)", "-- inHg", CardRole::Secondary, gCards, 4, 1).value;
    m_crossoverLabel = UiHelpers::createTelemetryCard("CROSSOVER / COFFIN ALT", "--", CardRole::Neutral, gCards, 4, 2).value;

    m_buffetMarginLabel = UiHelpers::createTelemetryCard("BUFFET SPEED WINDOW", "-- kt", CardRole::Positive, gCards, 5, 0, 1, 2, true).value;
    m_icingStatusLabel = UiHelpers::createTelemetryCard("AIRFRAME ICING BAND", "CLEAR", CardRole::Positive, gCards, 5, 2, 1, 1, true).value;
    m_icingStatusLabel->setToolTip("Airframe structural icing temperature band (conditional on visible moisture; does not include engine inlet/carburetor icing up to +10°C/+25°C).");

    vLeft->addWidget(telemetryGroup);
    vLeft->addStretch();

    hLayout->addWidget(UiHelpers::wrapInScrollArea(leftPanel), 1);

    // Right Panel: Interactive Visual Charts
    QWidget* rightPanel = new QWidget();
    QVBoxLayout* vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);
    vRight->setSpacing(10);

    m_atmoChart = new AtmosphereChartWidget(rightPanel);
    m_envelopeChart = new FlightEnvelopeWidget(rightPanel);
    m_envelopeChart->setLoadFactor(loadFactorG());
    m_envelopeChart->setShowTextbookOverlay(false);

    vRight->addWidget(m_atmoChart, 1);
    vRight->addWidget(m_envelopeChart, 1);

    connect(m_atmoChart, &AtmosphereChartWidget::altitudeSelected, this, [this](double alt) {
        m_altSpin->setValue(alt);
    });

    connect(m_envelopeChart, &FlightEnvelopeWidget::pointSelected, this, [this](double alt, double cas, double tas) {
        {
            QSignalBlocker bAlt(m_altSpin), bSld(m_altSlider);
            m_altSpin->setValue(alt);
            m_altSlider->setValue(static_cast<int>(std::round(alt / 100.0)));
        }
        {
            QSignalBlocker bSpd(m_speedSpin);
            if (m_currentSpeedMode == 0) {
                m_speedSpin->setValue(std::clamp(cas, m_speedSpin->minimum(), m_speedSpin->maximum()));
            } else if (m_currentSpeedMode == 1) {
                const auto atmo = AeroCore::AtmosphereModel::calculate(alt, m_deltaIsaSpin->value());
                const double m = (atmo.speed_of_sound_kts > 0.0) ? (tas / atmo.speed_of_sound_kts) : 0.0;
                m_speedSpin->setValue(std::clamp(m, m_speedSpin->minimum(), m_speedSpin->maximum()));
            } else {
                m_speedSpin->setValue(std::clamp(tas, m_speedSpin->minimum(), m_speedSpin->maximum()));
            }
        }
        recalculate();
    });

    hLayout->addWidget(rightPanel, 1);
}

void HighAltitudeTab::onSpeedModeChanged(int newIdx)
{
    if (newIdx == m_currentSpeedMode || !m_speedSpin) return;
    const double alt = m_altSpin->value();
    const double deltaIsa = m_deltaIsaSpin->value();
    const double recovery = m_probeRecoverySpin->value();
    const double oldVal = m_speedSpin->value();

    AeroCore::HighAltitudeAirspeedState st;
    if (m_currentSpeedMode == 0) st = AeroCore::CompressibilityModel::fromCAS(oldVal, alt, deltaIsa, recovery);
    else if (m_currentSpeedMode == 1) st = AeroCore::CompressibilityModel::fromMach(oldVal, alt, deltaIsa, recovery);
    else st = AeroCore::CompressibilityModel::fromTAS(oldVal, alt, deltaIsa, recovery);

    m_currentSpeedMode = newIdx;
    {
        QSignalBlocker b(m_speedSpin);
        if (newIdx == 1) {
            m_speedSpin->setRange(0.01, 3.0);
            m_speedSpin->setSingleStep(0.01);
            m_speedSpin->setDecimals(3);
            m_speedSpin->setSuffix(" M");
            m_speedSpin->setValue(std::clamp(st.mach, 0.01, 3.0));
        } else {
            m_speedSpin->setRange(1.0, 1800.0);
            m_speedSpin->setSingleStep(5.0);
            m_speedSpin->setDecimals(1);
            m_speedSpin->setSuffix(" kt");
            m_speedSpin->setValue(std::clamp(newIdx == 0 ? st.cas_kts : st.tas_kts, 1.0, 1800.0));
        }
    }
    recalculate();
}

void HighAltitudeTab::setAircraftProfile(const AeroCore::AircraftProfile& profile, bool resetCruiseState)
{
    m_profile = profile;
    if (m_envelopeChart) {
        m_envelopeChart->setAircraftProfile(m_profile);
    }

    if (resetCruiseState && m_altSpin && m_altSlider && m_speedSpin) {
        const double targetAlt = std::clamp(m_profile.typical_cruise_alt_ft, m_altSpin->minimum(), m_altSpin->maximum());
        {
            QSignalBlocker b1(m_altSpin), b2(m_altSlider);
            m_altSpin->setValue(targetAlt);
            m_altSlider->setValue(static_cast<int>(std::round(targetAlt / 100.0)));
        }

        const double deltaIsa = m_deltaIsaSpin ? m_deltaIsaSpin->value() : 0.0;
        const double recovery = m_probeRecoverySpin ? m_probeRecoverySpin->value() : 0.98;
        AeroCore::HighAltitudeAirspeedState cruise = AeroCore::CompressibilityModel::fromMach(
            m_profile.typical_cruise_mach, targetAlt, deltaIsa, recovery);
        const auto op = AeroCore::FlightEnvelope::evaluateState(m_profile, targetAlt, cruise, deltaIsa, loadFactorG());
        if (op.is_overspeed || op.is_in_stall) {
            double safeTas = cruise.tas_kts;
            if (op.total_speed_window_kts > 15.0) {
                safeTas = std::clamp(cruise.tas_kts, op.stall_tas_kts + 10.0, op.limit_tas_kts - 5.0);
            } else if (op.total_speed_window_kts > 0.0) {
                safeTas = 0.5 * (op.stall_tas_kts + op.limit_tas_kts);
            } else {
                safeTas = std::max(20.0, op.limit_tas_kts);
            }
            cruise = AeroCore::CompressibilityModel::fromTAS(safeTas, targetAlt, deltaIsa, recovery);
        }

        QSignalBlocker bSpd(m_speedSpin);
        if (m_currentSpeedMode == 0) {
            m_speedSpin->setValue(std::clamp(cruise.cas_kts, m_speedSpin->minimum(), m_speedSpin->maximum()));
        } else if (m_currentSpeedMode == 1) {
            m_speedSpin->setValue(std::clamp(cruise.mach, m_speedSpin->minimum(), m_speedSpin->maximum()));
        } else {
            m_speedSpin->setValue(std::clamp(cruise.tas_kts, m_speedSpin->minimum(), m_speedSpin->maximum()));
        }
    }

    if (m_thrustTitleLabel) {
        switch (m_profile.propulsion) {
        case AeroCore::PropulsionType::Piston:
            m_thrustTitleLabel->setText("PISTON POWER RATIO");
            break;
        case AeroCore::PropulsionType::Turboprop:
            m_thrustTitleLabel->setText("TURBOPROP POWER RATIO");
            break;
        case AeroCore::PropulsionType::Turbofan:
            m_thrustTitleLabel->setText("TURBOFAN THRUST RATIO");
            break;
        }
    }

    recalculate();
}

void HighAltitudeTab::setProbeRecovery(double recovery, bool notify)
{
    if (!m_probeRecoverySpin) return;
    const double clamped = std::clamp(recovery, 0.70, 1.00);
    if (std::abs(m_probeRecoverySpin->value() - clamped) < 1e-4) return;
    {
        QSignalBlocker b(m_probeRecoverySpin);
        m_probeRecoverySpin->setValue(clamped);
    }
    recalculate();
    if (notify) {
        emit probeRecoveryChanged(clamped);
    }
}

void HighAltitudeTab::resetDefaults(const AeroCore::AircraftProfile& profile)
{
    m_profile = profile;
    if (m_envelopeChart) {
        m_envelopeChart->setAircraftProfile(profile);
        m_envelopeChart->setLoadFactor(AeroCore::FlightEnvelope::DEFAULT_LOAD_FACTOR_G);
        m_envelopeChart->setShowTextbookOverlay(false);
    }
    {
        QSignalBlocker bAlt(m_altSpin), bSld(m_altSlider), bMode(m_speedModeCombo),
            bSpd(m_speedSpin), bIsa(m_deltaIsaSpin), bRec(m_probeRecoverySpin),
            bLf(m_loadFactorCombo), bChk(m_textbookOverlayCheck);
        m_altSpin->setValue(profile.typical_cruise_alt_ft);
        m_altSlider->setValue(static_cast<int>(std::round(profile.typical_cruise_alt_ft / 100.0)));
        m_currentSpeedMode = 0;
        m_speedModeCombo->setCurrentIndex(0);
        m_speedSpin->setRange(1.0, 1800.0);
        m_speedSpin->setDecimals(1);
        m_speedSpin->setSingleStep(5.0);
        m_speedSpin->setSuffix(" kt");
        const auto cruise = AeroCore::CompressibilityModel::fromMach(profile.typical_cruise_mach, profile.typical_cruise_alt_ft, 0.0, 0.98);
        m_speedSpin->setValue(std::clamp(cruise.cas_kts, 1.0, profile.vmo_kts - 5.0));
        m_deltaIsaSpin->setValue(0.0);
        m_probeRecoverySpin->setValue(0.98);
        m_loadFactorCombo->setCurrentIndex(0);
        m_textbookOverlayCheck->setChecked(false);
    }
    if (m_thrustTitleLabel) {
        switch (m_profile.propulsion) {
        case AeroCore::PropulsionType::Piston:
            m_thrustTitleLabel->setText("PISTON POWER RATIO");
            break;
        case AeroCore::PropulsionType::Turboprop:
            m_thrustTitleLabel->setText("TURBOPROP POWER RATIO");
            break;
        case AeroCore::PropulsionType::Turbofan:
            m_thrustTitleLabel->setText("TURBOFAN THRUST RATIO");
            break;
        }
    }
    recalculate();
    emit probeRecoveryChanged(0.98);
}

void HighAltitudeTab::restoreState(double altFt, int speedMode, double speedVal, double deltaIsa, double recovery, double loadFactor, bool showTextbook)
{
    {
        QSignalBlocker bAlt(m_altSpin), bSld(m_altSlider), bMode(m_speedModeCombo),
            bSpd(m_speedSpin), bIsa(m_deltaIsaSpin), bRec(m_probeRecoverySpin),
            bLf(m_loadFactorCombo), bChk(m_textbookOverlayCheck);
        const double clampedAlt = std::clamp(altFt, 0.0, 65000.0);
        m_altSpin->setValue(clampedAlt);
        m_altSlider->setValue(static_cast<int>(std::round(clampedAlt / 100.0)));

        const int clampedMode = std::clamp(speedMode, 0, 2);
        m_currentSpeedMode = clampedMode;
        m_speedModeCombo->setCurrentIndex(clampedMode);
        if (clampedMode == 1) {
            m_speedSpin->setRange(0.01, 3.0);
            m_speedSpin->setSingleStep(0.01);
            m_speedSpin->setDecimals(3);
            m_speedSpin->setSuffix(" M");
            m_speedSpin->setValue(std::clamp(speedVal, 0.01, 3.0));
        } else {
            m_speedSpin->setRange(1.0, 1800.0);
            m_speedSpin->setSingleStep(5.0);
            m_speedSpin->setDecimals(1);
            m_speedSpin->setSuffix(" kt");
            m_speedSpin->setValue(std::clamp(speedVal, 1.0, 1800.0));
        }

        m_deltaIsaSpin->setValue(std::clamp(deltaIsa, -40.0, 40.0));
        m_probeRecoverySpin->setValue(std::clamp(recovery, 0.70, 1.00));

        int bestIdx = 0;
        double bestDiff = 1e9;
        for (int i = 0; i < m_loadFactorCombo->count(); ++i) {
            const double diff = std::abs(m_loadFactorCombo->itemData(i).toDouble() - loadFactor);
            if (diff < bestDiff) {
                bestDiff = diff;
                bestIdx = i;
            }
        }
        m_loadFactorCombo->setCurrentIndex(bestIdx);
        m_textbookOverlayCheck->setChecked(showTextbook);
    }

    if (m_envelopeChart) {
        m_envelopeChart->setLoadFactor(loadFactorG());
        m_envelopeChart->setShowTextbookOverlay(showTextbook);
    }
    recalculate();
}

void HighAltitudeTab::recalculate()
{
    if (!m_altSpin || !m_speedSpin) return;

    const double alt = m_altSpin->value();
    const double deltaIsa = m_deltaIsaSpin->value();
    const double recovery = m_probeRecoverySpin->value();
    const double speedVal = m_speedSpin->value();
    const int mode = m_speedModeCombo->currentIndex();
    const double n = loadFactorG();

    AeroCore::HighAltitudeAirspeedState state;
    if (mode == 0) {
        state = AeroCore::CompressibilityModel::fromCAS(speedVal, alt, deltaIsa, recovery);
    } else if (mode == 1) {
        state = AeroCore::CompressibilityModel::fromMach(speedVal, alt, deltaIsa, recovery);
    } else {
        state = AeroCore::CompressibilityModel::fromTAS(speedVal, alt, deltaIsa, recovery);
    }
    m_lastAeroState = state;

    const AeroCore::AtmosphereState atmo = AeroCore::AtmosphereModel::calculate(alt, deltaIsa);
    const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(m_profile, alt, state, deltaIsa, n);
    m_lastOpState = opState;

    m_casLabel->setText(QString("%1 KT").arg(state.cas_kts, 0, 'f', 1));
    m_tasLabel->setText(QString("%1 KT").arg(state.tas_kts, 0, 'f', 1));
    m_easLabel->setText(QString("%1 KT").arg(state.eas_kts, 0, 'f', 1));
    m_machLabel->setText(QString("M %1%2").arg(state.mach, 0, 'f', 3).arg(state.supersonic ? " (SUPERSONIC)" : ""));

    m_satLabel->setText(QString("%1 °C (%2 °F)").arg(state.sat_c, 0, 'f', 1).arg(AeroCore::UnitConverter::cToF(state.sat_c), 0, 'f', 1));
    m_tatLabel->setText(QString("%1 °C (%2 °F)").arg(state.tat_c, 0, 'f', 1).arg(AeroCore::UnitConverter::cToF(state.tat_c), 0, 'f', 1));
    m_ramRiseLabel->setText(QString("%1 °C").arg(UiHelpers::formatSigned(state.ram_rise_c, 1)));

    m_pressureLabel->setText(QString("%1 hPa (%2 inHg)").arg(atmo.pressure_hpa, 0, 'f', 1).arg(atmo.pressure_inhg, 0, 'f', 2));
    m_densityLabel->setText(QString("%1 (ρ=%2)").arg(atmo.density_ratio_sigma, 0, 'f', 4).arg(atmo.density_kgm3, 0, 'f', 3));
    m_speedOfSoundLabel->setText(QString("%1 KT").arg(state.speed_of_sound_kts, 0, 'f', 1));

    m_dynPressLabel->setText(QString("%1 PSF (%2 Pa)").arg(state.dynamic_pressure_psf, 0, 'f', 1).arg(state.dynamic_pressure_pa, 0, 'f', 0));
    m_impactPressLabel->setText(QString("%1 inHg (%2 Pa)").arg(state.impact_pressure_inhg, 0, 'f', 2).arg(state.impact_pressure_pa, 0, 'f', 0));

    switch (m_profile.propulsion) {
    case AeroCore::PropulsionType::Piston:
        m_thrustRatioLabel->setText(QString("%1 % BHP SL").arg(state.piston_power_ratio * 100.0, 0, 'f', 1));
        break;
    case AeroCore::PropulsionType::Turboprop:
        m_thrustRatioLabel->setText(QString("%1 % SHP SL").arg(state.turboprop_power_ratio * 100.0, 0, 'f', 1));
        break;
    case AeroCore::PropulsionType::Turbofan:
        m_thrustRatioLabel->setText(QString("%1 % THR SL").arg(state.thrust_ratio * 100.0, 0, 'f', 1));
        break;
    }

    m_compErrorLabel->setText(QString("%1 KT (f=%2)")
        .arg(UiHelpers::formatSigned(state.compressibility_error_kts, 1))
        .arg(state.compressibility_factor_fc, 0, 'f', 3));

    if (!opState.has_coffin_corner) {
        m_crossoverLabel->setText(QString("VNE %1 kt (No Mach Limit)").arg(static_cast<int>(m_profile.vmo_kts)));
    } else {
        m_crossoverLabel->setText(QString("XOver FL%1 | %2g Coffin FL%3")
            .arg(static_cast<int>(std::round(opState.crossover_alt_ft / 100.0)))
            .arg(n, 0, 'f', 1)
            .arg(static_cast<int>(std::round(opState.coffin_corner_alt_ft / 100.0))));
    }

    QString regimeTag = "NORMAL";
    CardRole marginRole = CardRole::Positive;
    if (opState.is_above_coffin_corner) {
        regimeTag = "ABOVE COFFIN";
        marginRole = CardRole::Danger;
    } else if (opState.is_in_stall) {
        regimeTag = (n > 1.05) ? "LOW BUFFET" : "STALL";
        marginRole = CardRole::Danger;
    } else if (opState.is_overspeed) {
        regimeTag = "OVERSPEED";
        marginRole = CardRole::Danger;
    } else if (opState.is_coffin_corner_warning) {
        regimeTag = "COFFIN WARN";
        marginRole = CardRole::Caution;
    } else if (opState.is_above_service_ceiling) {
        regimeTag = "ABOVE CEILING";
        marginRole = CardRole::Caution;
    }

    m_buffetMarginLabel->setText(QString("%1 (%2g, CLr=%3) | Win: %4 KT (Low %5 | High %6)")
        .arg(regimeTag)
        .arg(n, 0, 'f', 1)
        .arg(opState.cl_max_ratio, 0, 'f', 2)
        .arg(static_cast<int>(std::round(opState.total_speed_window_kts)))
        .arg(UiHelpers::formatSigned(opState.low_speed_margin_kts, 0))
        .arg(UiHelpers::formatSigned(opState.high_speed_margin_kts, 0)));
    UiHelpers::setCardValueRole(m_buffetMarginLabel, marginRole);

    if (state.icing_risk) {
        m_icingStatusLabel->setText("⚠ IN BAND (-40≤SAT<0, TAT≤2°C; if wet)");
        UiHelpers::setCardValueRole(m_icingStatusLabel, CardRole::Caution);
    } else if (state.sat_c >= 0.0) {
        m_icingStatusLabel->setText("✓ CLEAR AIRFRAME (SAT ≥ 0°C)");
        UiHelpers::setCardValueRole(m_icingStatusLabel, CardRole::Positive);
    } else if (state.sat_c < -40.0) {
        m_icingStatusLabel->setText("✓ CLEAR AIRFRAME (SAT < -40°C)");
        UiHelpers::setCardValueRole(m_icingStatusLabel, CardRole::Positive);
    } else {
        m_icingStatusLabel->setText("✓ CLEAR AIRFRAME (TAT > 2°C)");
        UiHelpers::setCardValueRole(m_icingStatusLabel, CardRole::Positive);
    }

    if (m_atmoChart) {
        m_atmoChart->setFlightState(alt, deltaIsa);
    }
    if (m_envelopeChart) {
        m_envelopeChart->setLoadFactor(n);
        m_envelopeChart->setOperatingState(alt, state, deltaIsa);
    }

    emit stateChanged();
}

double HighAltitudeTab::altitudeFt() const { return m_altSpin ? m_altSpin->value() : 35000.0; }
int HighAltitudeTab::speedModeIndex() const { return m_speedModeCombo ? m_speedModeCombo->currentIndex() : 0; }
double HighAltitudeTab::speedInputValue() const { return m_speedSpin ? m_speedSpin->value() : 280.0; }
double HighAltitudeTab::deltaIsaC() const { return m_deltaIsaSpin ? m_deltaIsaSpin->value() : 0.0; }
double HighAltitudeTab::probeRecovery() const { return m_probeRecoverySpin ? m_probeRecoverySpin->value() : 0.98; }
double HighAltitudeTab::loadFactorG() const
{
    return (m_loadFactorCombo && m_loadFactorCombo->currentData().isValid())
        ? m_loadFactorCombo->currentData().toDouble()
        : AeroCore::FlightEnvelope::DEFAULT_LOAD_FACTOR_G;
}
bool HighAltitudeTab::showTextbookOverlay() const
{
    return m_textbookOverlayCheck && m_textbookOverlayCheck->isChecked();
}
