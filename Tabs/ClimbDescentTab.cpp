#include "ClimbDescentTab.h"
#include "UiHelpers.h"
#include "../AeroCore/AtmosphereModel.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

ClimbDescentTab::ClimbDescentTab(QWidget* parent)
    : QWidget(parent)
{
    const auto presets = AeroCore::FlightEnvelope::getPresets();
    if (presets.size() > 3) {
        m_profile = presets[3];
    } else if (!presets.empty()) {
        m_profile = presets.front();
    }
    setupUI();
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]() { updateGuideHtml(); });
    recalculate();
}

void ClimbDescentTab::setWindGsProvider(std::function<double()> provider)
{
    m_windGsProvider = std::move(provider);
}

void ClimbDescentTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget* leftPanel = new QWidget();
    QVBoxLayout* vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 0, 0);

    QGroupBox* inGroup = new QGroupBox("Climb & Descent Parameters", leftPanel);
    QGridLayout* gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Initial Altitude:"), 0, 0);
    m_initialAltSpin = new QDoubleSpinBox(inGroup);
    m_initialAltSpin->setRange(-1500.0, 65000.0);
    m_initialAltSpin->setDecimals(0);
    m_initialAltSpin->setSingleStep(1000.0);
    m_initialAltSpin->setValue(37000.0);
    m_initialAltSpin->setSuffix(" ft");
    gIn->addWidget(m_initialAltSpin, 0, 1);

    gIn->addWidget(new QLabel("Target Altitude:"), 0, 2);
    m_targetAltSpin = new QDoubleSpinBox(inGroup);
    m_targetAltSpin->setRange(-1500.0, 65000.0);
    m_targetAltSpin->setDecimals(0);
    m_targetAltSpin->setSingleStep(1000.0);
    m_targetAltSpin->setValue(3000.0);
    m_targetAltSpin->setSuffix(" ft");
    gIn->addWidget(m_targetAltSpin, 0, 3);

    gIn->addWidget(new QLabel("Vertical Speed (FPM):"), 1, 0);
    m_verticalSpeedSpin = new QDoubleSpinBox(inGroup);
    m_verticalSpeedSpin->setRange(100.0, 15000.0);
    m_verticalSpeedSpin->setDecimals(0);
    m_verticalSpeedSpin->setSingleStep(100.0);
    m_verticalSpeedSpin->setValue(1800.0);
    m_verticalSpeedSpin->setSuffix(" FPM");
    gIn->addWidget(m_verticalSpeedSpin, 1, 1);

    QLabel* gsLbl = new QLabel("Avg Ground Speed:", inGroup);
    gsLbl->setToolTip("Mean Ground Speed across the climb/descent altitude band (note: TAS decreases during constant-CAS descents)");
    gIn->addWidget(gsLbl, 1, 2);
    QHBoxLayout* gsRow = new QHBoxLayout();
    gsRow->setSpacing(4);
    m_gsSpin = new QDoubleSpinBox(inGroup);
    m_gsSpin->setRange(30.0, 2000.0);
    m_gsSpin->setDecimals(1);
    m_gsSpin->setValue(380.0);
    m_gsSpin->setSuffix(" kt");
    m_gsSpin->setToolTip("Mean Ground Speed across the climb/descent altitude band");
    gsRow->addWidget(m_gsSpin, 1);

    QPushButton* syncGsBtn = new QPushButton("⇄ Wind GS", inGroup);
    syncGsBtn->setToolTip("Sync Ground Speed from Wind & Navigation tab");
    connect(syncGsBtn, &QPushButton::clicked, this, [this]() {
        if (m_gsSpin && m_windGsProvider) {
            const double gs = m_windGsProvider();
            if (gs >= 30.0) {
                m_gsSpin->setValue(gs);
            }
        }
    });
    gsRow->addWidget(syncGsBtn);
    gIn->addLayout(gsRow, 1, 3);

    QHBoxLayout* presetRow = new QHBoxLayout();
    presetRow->setSpacing(6);

    QPushButton* climbPresetBtn = new QPushButton("↗ Preset Climb (TOC)", inGroup);
    climbPresetBtn->setToolTip("Load active aircraft climb profile using profile climb rate (FPM)");
    connect(climbPresetBtn, &QPushButton::clicked, this, &ClimbDescentTab::applyClimbPreset);
    presetRow->addWidget(climbPresetBtn);

    QPushButton* descentPresetBtn = new QPushButton("↘ Preset Descent (TOD)", inGroup);
    descentPresetBtn->setToolTip("Load active aircraft descent profile using profile descent rate (FPM)");
    connect(descentPresetBtn, &QPushButton::clicked, this, &ClimbDescentTab::applyDescentPreset);
    presetRow->addWidget(descentPresetBtn);

    QPushButton* swapAltBtn = new QPushButton("⇅ Swap Altitudes", inGroup);
    swapAltBtn->setToolTip("Swap initial and target altitudes and apply matching profile climb/descent FPM");
    connect(swapAltBtn, &QPushButton::clicked, this, &ClimbDescentTab::swapAltitudes);
    presetRow->addWidget(swapAltBtn);

    gIn->addLayout(presetRow, 2, 0, 1, 4);

    connect(m_initialAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ClimbDescentTab::recalculate);
    connect(m_targetAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ClimbDescentTab::recalculate);
    connect(m_verticalSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ClimbDescentTab::recalculate);
    connect(m_gsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ClimbDescentTab::recalculate);

    vLeft->addWidget(inGroup);

    QGroupBox* resGroup = new QGroupBox("Vertical Navigation Profile (TOD / TOC)", leftPanel);
    QGridLayout* gRes = new QGridLayout(resGroup);
    gRes->setSpacing(6);

    m_timeLabel = UiHelpers::createTelemetryCard("TIME TO CLIMB / DESCEND", "--", CardRole::Primary, gRes, 0, 0).value;
    auto distCard = UiHelpers::createTelemetryCard("DISTANCE REQUIRED (TOD)", "-- NM", CardRole::Accent, gRes, 0, 1);
    m_distTitleLabel = distCard.title;
    m_distLabel = distCard.value;

    auto gradCard = UiHelpers::createTelemetryCard("DESCENT GRADIENT", "-- ft/NM", CardRole::Secondary, gRes, 1, 0);
    m_gradTitleLabel = gradCard.title;
    m_gradientLabel = gradCard.value;

    m_angleLabel = UiHelpers::createTelemetryCard("FLIGHT PATH ANGLE (γ)", "--°", CardRole::Rose, gRes, 1, 1).value;

    auto ruleCard = UiHelpers::createTelemetryCard("3:1 RULE OF THUMB", "-- NM", CardRole::Neutral, gRes, 2, 0);
    m_ruleTitleLabel = ruleCard.title;
    m_ruleOfThumbLabel = ruleCard.value;

    m_target3DegLabel = UiHelpers::createTelemetryCard("3.0° GLIDESLOPE TARGET VS", "-- FPM", CardRole::Tertiary, gRes, 2, 1).value;

    vLeft->addWidget(resGroup);
    vLeft->addStretch();
    hLayout->addWidget(leftPanel, 1);

    m_guideText = new QTextEdit(this);
    m_guideText->setReadOnly(true);
    updateGuideHtml();
    hLayout->addWidget(m_guideText, 1);
}

void ClimbDescentTab::updateGuideHtml()
{
    if (!m_guideText) return;
    const auto& pal = ThemeManager::currentPalette();
    m_guideText->setHtml(QStringLiteral(R"(
        <h3 style='color: %1;'>Vertical Navigation &amp; Top of Descent (TOD)</h3>
        <p><b>Exact Vertical Profile:</b> Computes time from altitude delta ÷ vertical speed, then ground track distance from <b>Average Ground Speed × time</b>. Gradient uses exact nautical mile conversion (<b>6,076.12 ft/NM</b>).</p>
        <p><b>Mean Ground Speed Note:</b> During high-altitude constant-CAS climbs or descents (e.g., FL370 → 3,000 ft), TAS shifts ~30–40% as air density changes. Use the <b>average GS</b> over the altitude band rather than peak cruise GS to avoid misplacing TOD/TOC.</p>
        <p><b>Profile Climb / Descent Presets:</b> Use <b>Preset Climb (TOC)</b> or <b>Preset Descent (TOD)</b> to apply the active aircraft's nominal climb rate (<i>FPM</i>) or descent rate (<i>FPM</i>).</p>
        <p><b>3:1 Descent Rule of Thumb:</b> Standard rule for a ~3° descent path: <b>3 NM per 1,000 ft</b> to lose (equivalent to ~318 ft/NM or 5.24% gradient).</p>
        <p><b>3.0° Target Vertical Speed:</b> Exact FPM required to fly a 3.0° descent or climb path at your current Ground Speed: <b>VS = GS × 101.27 × tan(3°) ≈ 5.31 × GS</b>.</p>
    )").arg(pal.primary));
}

void ClimbDescentTab::applyClimbPreset()
{
    const double lowAlt = std::min(m_profile.is_piston ? 1000.0 : 3000.0,
                                   std::max(0.0, m_profile.typical_cruise_alt_ft - 1000.0));
    const auto atmo = AeroCore::AtmosphereModel::calculate(m_profile.typical_cruise_alt_ft, 0.0);
    const double cruiseTas = m_profile.typical_cruise_mach * atmo.speed_of_sound_kts;
    const double meanFactor = m_profile.is_piston ? 0.85 : 0.80;
    {
        QSignalBlocker b1(m_initialAltSpin), b2(m_targetAltSpin), b3(m_verticalSpeedSpin), b4(m_gsSpin);
        m_initialAltSpin->setValue(lowAlt);
        m_targetAltSpin->setValue(std::clamp(m_profile.typical_cruise_alt_ft, -1500.0, 65000.0));
        m_verticalSpeedSpin->setValue(std::clamp(m_profile.climb_rate_fpm, 100.0, 15000.0));
        m_gsSpin->setValue(std::clamp(std::round(cruiseTas * meanFactor), 30.0, 2000.0));
    }
    recalculate();
}

void ClimbDescentTab::applyDescentPreset()
{
    const double targetAlt = std::min(m_profile.is_piston ? 1000.0 : 3000.0,
                                      std::max(0.0, m_profile.typical_cruise_alt_ft - 1000.0));
    const auto atmo = AeroCore::AtmosphereModel::calculate(m_profile.typical_cruise_alt_ft, 0.0);
    const double cruiseTas = m_profile.typical_cruise_mach * atmo.speed_of_sound_kts;
    const double meanFactor = m_profile.is_piston ? 0.92 : 0.85;
    {
        QSignalBlocker b1(m_initialAltSpin), b2(m_targetAltSpin), b3(m_verticalSpeedSpin), b4(m_gsSpin);
        m_initialAltSpin->setValue(std::clamp(m_profile.typical_cruise_alt_ft, -1500.0, 65000.0));
        m_targetAltSpin->setValue(targetAlt);
        m_verticalSpeedSpin->setValue(std::clamp(m_profile.descent_rate_fpm, 100.0, 15000.0));
        m_gsSpin->setValue(std::clamp(std::round(cruiseTas * meanFactor), 30.0, 2000.0));
    }
    recalculate();
}

void ClimbDescentTab::swapAltitudes()
{
    if (!m_initialAltSpin || !m_targetAltSpin || !m_verticalSpeedSpin) return;
    const double newInitial = m_targetAltSpin->value();
    const double newTarget = m_initialAltSpin->value();
    {
        QSignalBlocker b1(m_initialAltSpin), b2(m_targetAltSpin), b3(m_verticalSpeedSpin);
        m_initialAltSpin->setValue(newInitial);
        m_targetAltSpin->setValue(newTarget);
        if (newTarget > newInitial && m_profile.climb_rate_fpm > 0.0) {
            m_verticalSpeedSpin->setValue(std::clamp(m_profile.climb_rate_fpm, 100.0, 15000.0));
        } else if (newTarget < newInitial && m_profile.descent_rate_fpm > 0.0) {
            m_verticalSpeedSpin->setValue(std::clamp(m_profile.descent_rate_fpm, 100.0, 15000.0));
        }
    }
    recalculate();
}

void ClimbDescentTab::setAircraftProfile(const AeroCore::AircraftProfile& profile, bool resetProfileBounds)
{
    m_profile = profile;
    if (resetProfileBounds) {
        applyDescentPreset();
        return;
    }
    {
        QSignalBlocker b3(m_verticalSpeedSpin);
        const bool isClimb = (m_targetAltSpin && m_initialAltSpin && m_targetAltSpin->value() > m_initialAltSpin->value());
        const double vs = isClimb ? m_profile.climb_rate_fpm : m_profile.descent_rate_fpm;
        if (vs > 0.0 && m_verticalSpeedSpin) {
            m_verticalSpeedSpin->setValue(std::clamp(vs, 100.0, 15000.0));
        }
    }
    recalculate();
}

void ClimbDescentTab::resetDefaults(const AeroCore::AircraftProfile& profile)
{
    setAircraftProfile(profile, true);
}

void ClimbDescentTab::restoreState(double initialAltFt, double targetAltFt, double verticalSpeedFpm, double gsKts)
{
    {
        QSignalBlocker b1(m_initialAltSpin), b2(m_targetAltSpin), b3(m_verticalSpeedSpin), b4(m_gsSpin);
        m_initialAltSpin->setValue(std::clamp(initialAltFt, -1500.0, 65000.0));
        m_targetAltSpin->setValue(std::clamp(targetAltFt, -1500.0, 65000.0));
        m_verticalSpeedSpin->setValue(std::clamp(verticalSpeedFpm, 100.0, 15000.0));
        m_gsSpin->setValue(std::clamp(gsKts, 30.0, 2000.0));
    }
    recalculate();
}

double ClimbDescentTab::initialAltFt() const { return m_initialAltSpin ? m_initialAltSpin->value() : 37000.0; }
double ClimbDescentTab::targetAltFt() const { return m_targetAltSpin ? m_targetAltSpin->value() : 3000.0; }
double ClimbDescentTab::verticalSpeedFpm() const { return m_verticalSpeedSpin ? m_verticalSpeedSpin->value() : 1800.0; }
double ClimbDescentTab::groundSpeedKts() const { return m_gsSpin ? m_gsSpin->value() : 380.0; }

AeroCore::ClimbDescentResult ClimbDescentTab::currentResult() const
{
    return AeroCore::NavigationCore::calculateClimbDescent(
        m_initialAltSpin ? m_initialAltSpin->value() : 37000.0,
        m_targetAltSpin ? m_targetAltSpin->value() : 3000.0,
        m_verticalSpeedSpin ? m_verticalSpeedSpin->value() : 1800.0,
        m_gsSpin ? m_gsSpin->value() : 380.0);
}

void ClimbDescentTab::recalculate()
{
    if (!m_initialAltSpin || !m_distLabel) return;

    const auto res = currentResult();
    m_timeLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatTime(res.time_minutes)));

    if (res.is_level) {
        m_distTitleLabel->setText("HORIZONTAL DISTANCE");
        m_gradTitleLabel->setText("VERTICAL GRADIENT");
        m_ruleTitleLabel->setText("3:1 RULE OF THUMB");
        m_distLabel->setText("0.0 NM (Level Flight)");
        m_gradientLabel->setText("0.0 ft/NM (0.00%)");
        m_angleLabel->setText("0.00°");
        m_ruleOfThumbLabel->setText("N/A (0 ft ΔAlt)");
    } else if (res.is_climb) {
        m_distTitleLabel->setText("DISTANCE TO TOC");
        m_gradTitleLabel->setText("CLIMB GRADIENT");
        m_ruleTitleLabel->setText("ALTITUDE TO GAIN");
        m_distLabel->setText(QString("%1 NM to TOC").arg(res.distance_nm, 0, 'f', 1));
        m_gradientLabel->setText(QString("%1 ft/NM (%2%)").arg(res.descent_gradient_ft_per_nm, 0, 'f', 1).arg(res.gradient_percent, 0, 'f', 2));
        m_angleLabel->setText(QString("+%1° (Climb)").arg(res.flight_path_angle_deg, 0, 'f', 2));
        m_ruleOfThumbLabel->setText(QString("+%1 ft").arg(static_cast<int>(std::round(res.altitude_change_ft))));
    } else {
        m_distTitleLabel->setText("DISTANCE REQUIRED (TOD)");
        m_gradTitleLabel->setText("DESCENT GRADIENT");
        m_ruleTitleLabel->setText("3:1 RULE OF THUMB");
        m_distLabel->setText(QString("%1 NM before fix").arg(res.distance_nm, 0, 'f', 1));
        m_gradientLabel->setText(QString("%1 ft/NM (%2%)").arg(res.descent_gradient_ft_per_nm, 0, 'f', 1).arg(res.gradient_percent, 0, 'f', 2));
        m_angleLabel->setText(QString("-%1° (Descent)").arg(res.flight_path_angle_deg, 0, 'f', 2));
        m_ruleOfThumbLabel->setText(QString("%1 NM (3x alt to lose)").arg(res.descent_rule_of_thumb_nm, 0, 'f', 1));
    }

    m_target3DegLabel->setText(QString("%1 FPM").arg(static_cast<int>(std::round(res.target_3deg_fpm))));
    emit stateChanged();
}
