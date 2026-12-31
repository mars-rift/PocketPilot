#include "WindNavTab.h"

#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

WindNavTab::WindNavTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    onWindTriangleInputsChanged();
    onInverseWindInputsChanged();
    onOffCourseInputsChanged();
}

void WindNavTab::setHighAltTasProvider(std::function<double()> provider)
{
    m_highAltTasProvider = std::move(provider);
}

void WindNavTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget* leftPanel = new QWidget();
    QVBoxLayout* vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 6, 0);
    vLeft->setSpacing(10);

    // 1. Forward Wind Triangle Solver
    QGroupBox* fwdGroup = new QGroupBox("Forward Wind Triangle Solver (Heading && Ground Speed)", leftPanel);
    QGridLayout* gFwd = new QGridLayout(fwdGroup);
    gFwd->setContentsMargins(6, 6, 6, 6);
    gFwd->setHorizontalSpacing(8);
    gFwd->setVerticalSpacing(6);
    gFwd->setColumnStretch(1, 1);
    gFwd->setColumnStretch(3, 1);

    gFwd->addWidget(new QLabel("True Course (TC):"), 0, 0);
    m_wtCourseSpin = new UiHelpers::HeadingSpinBox(fwdGroup);
    m_wtCourseSpin->setHeading(90.0);
    gFwd->addWidget(m_wtCourseSpin, 0, 1);

    gFwd->addWidget(new QLabel("True Airspeed:"), 0, 2);
    m_wtTasSpin = new QDoubleSpinBox(fwdGroup);
    m_wtTasSpin->setRange(10, 1800);
    m_wtTasSpin->setDecimals(1);
    m_wtTasSpin->setValue(150);
    m_wtTasSpin->setSuffix(" kt");
    gFwd->addWidget(m_wtTasSpin, 0, 3);

    gFwd->addWidget(new QLabel("Wind Dir (FROM):"), 1, 0);
    m_wtWindDirSpin = new UiHelpers::HeadingSpinBox(fwdGroup);
    m_wtWindDirSpin->setHeading(45.0);
    gFwd->addWidget(m_wtWindDirSpin, 1, 1);

    gFwd->addWidget(new QLabel("Wind Speed:"), 1, 2);
    m_wtWindSpeedSpin = new QDoubleSpinBox(fwdGroup);
    m_wtWindSpeedSpin->setRange(0, 250);
    m_wtWindSpeedSpin->setDecimals(1);
    m_wtWindSpeedSpin->setValue(30);
    m_wtWindSpeedSpin->setSuffix(" kt");
    gFwd->addWidget(m_wtWindSpeedSpin, 1, 3);

    QLabel* magVarLbl = new QLabel("Mag Var (+E/-W):", fwdGroup);
    magVarLbl->setToolTip("Magnetic Variation: positive East (+E, subtracted T->M), negative West (-W, added T->M)");
    gFwd->addWidget(magVarLbl, 2, 0);

    m_wtMagVarSpin = new QDoubleSpinBox(fwdGroup);
    m_wtMagVarSpin->setRange(-45.0, 45.0);
    m_wtMagVarSpin->setDecimals(1);
    m_wtMagVarSpin->setSingleStep(1.0);
    m_wtMagVarSpin->setValue(0.0);
    m_wtMagVarSpin->setSuffix("°");
    m_wtMagVarSpin->setToolTip("Magnetic Variation: positive East (+E, subtracted T->M), negative West (-W, added T->M)");
    gFwd->addWidget(m_wtMagVarSpin, 2, 1);

    QPushButton* syncTasBtn = new QPushButton("⇄ Sync High-Alt TAS", fwdGroup);
    syncTasBtn->setToolTip("Sync TAS from High-Altitude & Aero tab");
    connect(syncTasBtn, &QPushButton::clicked, this, [this]() {
        if (m_wtTasSpin && m_highAltTasProvider) {
            const double tas = m_highAltTasProvider();
            if (tas >= 10.0) {
                m_wtTasSpin->setValue(tas);
            }
        }
    });
    gFwd->addWidget(syncTasBtn, 2, 2, 1, 2);

    QHBoxLayout* devCtrlRow = new QHBoxLayout();
    devCtrlRow->setSpacing(8);
    m_wtUseDevCheck = new QCheckBox("Apply Compass Dev Card", fwdGroup);
    m_wtUseDevCheck->setChecked(true);
    devCtrlRow->addWidget(m_wtUseDevCheck);
    devCtrlRow->addStretch();

    QPushButton* viewDevBtn = new QPushButton("Deviation Card", fwdGroup);
    viewDevBtn->setToolTip("View Compass Deviation Card Table");
    connect(viewDevBtn, &QPushButton::clicked, this, &WindNavTab::onViewDeviationCard);
    devCtrlRow->addWidget(viewDevBtn);
    gFwd->addLayout(devCtrlRow, 3, 0, 1, 4);

    connect(m_wtCourseSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onWindTriangleInputsChanged);
    connect(m_wtTasSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onWindTriangleInputsChanged);
    connect(m_wtWindDirSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onWindTriangleInputsChanged);
    connect(m_wtWindSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onWindTriangleInputsChanged);
    connect(m_wtMagVarSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onWindTriangleInputsChanged);
    connect(m_wtUseDevCheck, &QCheckBox::toggled, this, &WindNavTab::onWindTriangleInputsChanged);

    // 4 x 2 Symmetric Forward Wind Results Grid
    QGridLayout* gResults = new QGridLayout();
    gResults->setSpacing(6);
    for (int c = 0; c < 4; ++c) {
        gResults->setColumnStretch(c, 1);
    }
    m_wtHdgLabel = UiHelpers::createTelemetryCard("TRUE HDG (TH)", "--°", CardRole::Rose, gResults, 0, 0, 1, 1, false, true).value;
    m_wtMagHdgLabel = UiHelpers::createTelemetryCard("MAG HDG (MH)", "--°", CardRole::Accent, gResults, 0, 1, 1, 1, false, true).value;
    m_wtDevLabel = UiHelpers::createTelemetryCard("DEVIATION (DEV)", "--°", CardRole::Neutral, gResults, 0, 2, 1, 1, false, true).value;
    m_wtCompassHdgLabel = UiHelpers::createTelemetryCard("COMPASS (CH)", "--°", CardRole::Secondary, gResults, 0, 3, 1, 1, false, true).value;

    m_wtGsLabel = UiHelpers::createTelemetryCard("GROUND SPD (GS)", "-- kt", CardRole::Primary, gResults, 1, 0, 1, 1, false, true).value;
    m_wtWcaLabel = UiHelpers::createTelemetryCard("WIND CORR (WCA)", "--°", CardRole::Tertiary, gResults, 1, 1, 1, 1, false, true).value;
    m_wtXwLabel = UiHelpers::createTelemetryCard("CROSSWIND", "-- kt", CardRole::Neutral, gResults, 1, 2, 1, 1, false, true).value;
    m_wtHwLabel = UiHelpers::createTelemetryCard("HEAD / TAIL", "-- kt", CardRole::Coral, gResults, 1, 3, 1, 1, false, true).value;
    gFwd->addLayout(gResults, 4, 0, 1, 4);

    vLeft->addWidget(fwdGroup);

    // 2. Inverse Wind Solver
    QGroupBox* invGroup = new QGroupBox("Inverse Wind Vector Solver (Winds Aloft in Flight)", leftPanel);
    QGridLayout* gInv = new QGridLayout(invGroup);
    gInv->setContentsMargins(6, 6, 6, 6);
    gInv->setHorizontalSpacing(8);
    gInv->setVerticalSpacing(6);
    gInv->setColumnStretch(1, 1);
    gInv->setColumnStretch(3, 1);

    gInv->addWidget(new QLabel("True Course (TC):"), 0, 0);
    m_invCourseSpin = new UiHelpers::HeadingSpinBox(invGroup);
    m_invCourseSpin->setHeading(90.0);
    gInv->addWidget(m_invCourseSpin, 0, 1);

    gInv->addWidget(new QLabel("True Heading (TH):"), 0, 2);
    m_invHdgSpin = new UiHelpers::HeadingSpinBox(invGroup);
    m_invHdgSpin->setHeading(82.0);
    gInv->addWidget(m_invHdgSpin, 0, 3);

    gInv->addWidget(new QLabel("True Airspeed:"), 1, 0);
    m_invTasSpin = new QDoubleSpinBox(invGroup);
    m_invTasSpin->setRange(10, 1800);
    m_invTasSpin->setDecimals(1);
    m_invTasSpin->setValue(150);
    m_invTasSpin->setSuffix(" kt");
    gInv->addWidget(m_invTasSpin, 1, 1);

    gInv->addWidget(new QLabel("Ground Speed:"), 1, 2);
    m_invGsSpin = new QDoubleSpinBox(invGroup);
    m_invGsSpin->setRange(0, 2000);
    m_invGsSpin->setDecimals(1);
    m_invGsSpin->setValue(127);
    m_invGsSpin->setSuffix(" kt");
    gInv->addWidget(m_invGsSpin, 1, 3);

    connect(m_invCourseSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onInverseWindInputsChanged);
    connect(m_invHdgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onInverseWindInputsChanged);
    connect(m_invTasSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onInverseWindInputsChanged);
    connect(m_invGsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onInverseWindInputsChanged);

    QGridLayout* gInvRes = new QGridLayout();
    gInvRes->setSpacing(6);
    for (int c = 0; c < 4; ++c) {
        gInvRes->setColumnStretch(c, 1);
    }
    m_invWindDirLabel = UiHelpers::createTelemetryCard("WIND DIR (FROM)", "--°", CardRole::Accent, gInvRes, 0, 0, 1, 1, false, true).value;
    m_invWindSpeedLabel = UiHelpers::createTelemetryCard("WIND SPEED", "-- kt", CardRole::Primary, gInvRes, 0, 1, 1, 1, false, true).value;
    m_invWindXwLabel = UiHelpers::createTelemetryCard("CROSSWIND", "-- kt", CardRole::Neutral, gInvRes, 0, 2, 1, 1, false, true).value;
    m_invWindHwLabel = UiHelpers::createTelemetryCard("HEAD / TAIL", "-- kt", CardRole::Coral, gInvRes, 0, 3, 1, 1, false, true).value;
    gInv->addLayout(gInvRes, 2, 0, 1, 4);

    vLeft->addWidget(invGroup);

    // 3. 1-in-60 Off-Course Correction Calculator
    QGroupBox* ocGroup = new QGroupBox("1-in-60 Off-Course Correction (Dead Reckoning)", leftPanel);
    QGridLayout* gOc = new QGridLayout(ocGroup);
    gOc->setContentsMargins(6, 6, 6, 6);
    gOc->setHorizontalSpacing(8);
    gOc->setVerticalSpacing(6);
    gOc->setColumnStretch(1, 1);
    gOc->setColumnStretch(3, 1);

    gOc->addWidget(new QLabel("Distance Flown:"), 0, 0);
    m_ocDistFlownSpin = new QDoubleSpinBox(ocGroup);
    m_ocDistFlownSpin->setRange(1.0, 5000.0);
    m_ocDistFlownSpin->setDecimals(1);
    m_ocDistFlownSpin->setValue(30.0);
    m_ocDistFlownSpin->setSuffix(" NM");
    gOc->addWidget(m_ocDistFlownSpin, 0, 1);

    gOc->addWidget(new QLabel("Off-Course Dist:"), 0, 2);
    m_ocDistOffSpin = new QDoubleSpinBox(ocGroup);
    m_ocDistOffSpin->setRange(0.0, 500.0);
    m_ocDistOffSpin->setDecimals(1);
    m_ocDistOffSpin->setValue(3.0);
    m_ocDistOffSpin->setSuffix(" NM");
    gOc->addWidget(m_ocDistOffSpin, 0, 3);

    gOc->addWidget(new QLabel("Dist. Remaining:"), 1, 0);
    m_ocDistRemSpin = new QDoubleSpinBox(ocGroup);
    m_ocDistRemSpin->setRange(1.0, 5000.0);
    m_ocDistRemSpin->setDecimals(1);
    m_ocDistRemSpin->setValue(120.0);
    m_ocDistRemSpin->setSuffix(" NM");
    gOc->addWidget(m_ocDistRemSpin, 1, 1);

    gOc->addWidget(new QLabel("Current Heading:"), 1, 2);
    m_ocCurHdgSpin = new UiHelpers::HeadingSpinBox(ocGroup);
    m_ocCurHdgSpin->setHeading(90.0);
    gOc->addWidget(m_ocCurHdgSpin, 1, 3);

    gOc->addWidget(new QLabel("Track Position:"), 2, 0);
    m_ocSideCombo = new QComboBox(ocGroup);
    m_ocSideCombo->addItem("Right of Course (Turn Left)", true);
    m_ocSideCombo->addItem("Left of Course (Turn Right)", false);
    gOc->addWidget(m_ocSideCombo, 2, 1, 1, 3);

    connect(m_ocDistFlownSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onOffCourseInputsChanged);
    connect(m_ocDistOffSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onOffCourseInputsChanged);
    connect(m_ocDistRemSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onOffCourseInputsChanged);
    connect(m_ocCurHdgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &WindNavTab::onOffCourseInputsChanged);
    connect(m_ocSideCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &WindNavTab::onOffCourseInputsChanged);

    QGridLayout* gOcRes = new QGridLayout();
    gOcRes->setSpacing(6);
    for (int c = 0; c < 4; ++c) {
        gOcRes->setColumnStretch(c, 1);
    }
    m_ocTeLabel = UiHelpers::createTelemetryCard("TRACK ERR (TE)", "--°", CardRole::Accent, gOcRes, 0, 0, 1, 1, false, true).value;
    m_ocCaLabel = UiHelpers::createTelemetryCard("CLOSING (CA)", "--°", CardRole::Tertiary, gOcRes, 0, 1, 1, 1, false, true).value;
    m_ocTotalCorrLabel = UiHelpers::createTelemetryCard("TOTAL CORR", "--°", CardRole::Primary, gOcRes, 0, 2, 1, 1, false, true).value;
    m_ocNewHdgLabel = UiHelpers::createTelemetryCard("STEER TO FIX", "--°", CardRole::Positive, gOcRes, 0, 3, 1, 1, false, true).value;
    gOc->addLayout(gOcRes, 3, 0, 1, 4);

    vLeft->addWidget(ocGroup);
    vLeft->addStretch();

    QScrollArea* leftScroll = UiHelpers::wrapInScrollArea(leftPanel, true);
    leftScroll->setMinimumWidth(470);
    hLayout->addWidget(leftScroll, 11);

    // Right: Interactive Vector Display
    m_windWidget = new WindTriangleWidget(this);
    hLayout->addWidget(m_windWidget, 10);

    connect(m_windWidget, &WindTriangleWidget::courseChanged, this, [this](double c) {
        {
            QSignalBlocker b(m_wtCourseSpin);
            m_wtCourseSpin->setHeading(c);
        }
        onWindTriangleInputsChanged();
    });
    connect(m_windWidget, &WindTriangleWidget::windDirChanged, this, [this](double w) {
        {
            QSignalBlocker b(m_wtWindDirSpin);
            m_wtWindDirSpin->setHeading(w);
        }
        onWindTriangleInputsChanged();
    });
}

AeroCore::WindTriangleResult WindNavTab::currentWindResult() const
{
    const double tc = trueCourseDeg();
    const double tas = tasKts();
    const double wdir = windDirDeg();
    const double wspd = windSpeedKts();
    const double magVar = magVarDeg();
    const auto devCard = useDeviationCard()
        ? std::vector<AeroCore::CompassDeviationEntry>{}
        : AeroCore::NavigationCore::getZeroDeviationCard();
    return AeroCore::NavigationCore::solveWindTriangle(tc, tas, wdir, wspd, magVar, devCard);
}

void WindNavTab::onWindTriangleInputsChanged()
{
    if (!m_wtCourseSpin || !m_windWidget) return;

    const auto res = currentWindResult();

    if (res.valid) {
        m_wtHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.true_heading_deg)));
        m_wtMagHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.magnetic_heading_deg)));
        m_wtMagHdgLabel->setToolTip(QString("Variation: %1").arg(QString::fromStdString(res.variation_str)));

        if (!useDeviationCard()) {
            m_wtDevLabel->setText("0.0° (OFF)");
            m_wtDevLabel->setToolTip("Compass deviation card bypassed");
        } else {
            m_wtDevLabel->setText(QString("%1°")
                .arg(UiHelpers::formatSigned(res.compass_deviation_deg, 1)));
            m_wtDevLabel->setToolTip(QString("Steer delta: %1 (East is Least -, West is Best +)")
                .arg(QString::fromStdString(res.deviation_str)));
        }

        m_wtCompassHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.compass_heading_deg)));
        m_wtGsLabel->setText(QString("%1 KT").arg(res.ground_speed_kts, 0, 'f', 1));
        m_wtWcaLabel->setText(QString("%1°").arg(UiHelpers::formatSigned(res.wind_correction_angle_deg, 1)));
        m_wtWcaLabel->setToolTip(QString());
    } else {
        m_wtHdgLabel->setText("UNABLE");
        m_wtMagHdgLabel->setText("UNABLE");
        m_wtDevLabel->setText("--°");
        m_wtCompassHdgLabel->setText("UNABLE");
        m_wtGsLabel->setText("0.0 KT");
        m_wtWcaLabel->setText("EXCEEDED");
        m_wtWcaLabel->setToolTip(QString::fromStdString(res.error_message));
    }

    m_wtXwLabel->setText(QString("%1 %2 KT").arg(res.crosswind_kts >= 0.0 ? "R" : "L").arg(std::abs(res.crosswind_kts), 0, 'f', 1));
    m_wtHwLabel->setText(QString("%1 %2 KT").arg(res.headwind_kts >= 0.0 ? "HW" : "TW").arg(std::abs(res.headwind_kts), 0, 'f', 1));

    m_windWidget->setResult(res);
    emit stateChanged();
}

void WindNavTab::onInverseWindInputsChanged()
{
    if (!m_invCourseSpin || !m_invWindDirLabel) return;

    const auto res = AeroCore::NavigationCore::solveInverseWind(
        m_invCourseSpin->headingDeg(),
        m_invHdgSpin->headingDeg(),
        m_invTasSpin->value(),
        m_invGsSpin->value());

    if (res.valid) {
        if (res.wind_speed_kts < 0.05) {
            m_invWindDirLabel->setText("CALM (---)");
            m_invWindSpeedLabel->setText("0.0 KT");
            m_invWindXwLabel->setText("0.0 KT");
            m_invWindHwLabel->setText("0.0 KT");
        } else {
            m_invWindDirLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.wind_dir_deg)));
            m_invWindSpeedLabel->setText(QString("%1 KT").arg(res.wind_speed_kts, 0, 'f', 1));
            m_invWindXwLabel->setText(QString("%1 %2 KT").arg(res.crosswind_kts >= 0.0 ? "R" : "L").arg(std::abs(res.crosswind_kts), 0, 'f', 1));
            m_invWindHwLabel->setText(QString("%1 %2 KT").arg(res.headwind_kts >= 0.0 ? "HW" : "TW").arg(std::abs(res.headwind_kts), 0, 'f', 1));
        }
    } else {
        m_invWindDirLabel->setText("--°");
        m_invWindSpeedLabel->setText("-- kt");
        m_invWindXwLabel->setText("-- kt");
        m_invWindHwLabel->setText("-- kt");
    }
}

void WindNavTab::onOffCourseInputsChanged()
{
    if (!m_ocDistFlownSpin || !m_ocNewHdgLabel) return;

    const double distFlown = m_ocDistFlownSpin->value();
    const double distOff = m_ocDistOffSpin->value();
    const double distRem = m_ocDistRemSpin->value();
    const double curHdg = m_ocCurHdgSpin->headingDeg();
    const bool isRight = m_ocSideCombo->currentData().toBool();

    const auto res = AeroCore::NavigationCore::calculate1in60Rule(distFlown, distOff, distRem, curHdg, isRight);
    auto setOcTooltip = [this](const QString& tip) {
        m_ocTeLabel->setToolTip(tip);
        m_ocCaLabel->setToolTip(tip);
        m_ocTotalCorrLabel->setToolTip(tip);
        m_ocNewHdgLabel->setToolTip(tip);
    };

    if (!res.valid) {
        // State 3: Geometrically impossible inputs (e.g. off-course > distance flown)
        m_ocTeLabel->setText("ERR");
        m_ocCaLabel->setText("ERR");
        m_ocTotalCorrLabel->setText("INVALID");
        m_ocNewHdgLabel->setText("--°");
        UiHelpers::setCardValueRole(m_ocTeLabel, CardRole::Danger);
        UiHelpers::setCardValueRole(m_ocCaLabel, CardRole::Danger);
        UiHelpers::setCardValueRole(m_ocTotalCorrLabel, CardRole::Danger);
        UiHelpers::setCardValueRole(m_ocNewHdgLabel, CardRole::Danger);
        setOcTooltip(QString::fromStdString(res.warning_message));
    } else if (!res.rule_1in60_valid) {
        // State 2: Geometrically feasible, but linear 1-in-60 approximation broke down (CA >= 90° or Total >= 180°)
        const QString trigHdg = QString::fromStdString(
            AeroCore::NavigationCore::formatHeading(res.exact_corrected_heading_deg));
        m_ocTeLabel->setText("N/A");
        m_ocCaLabel->setText("N/A");
        m_ocTotalCorrLabel->setText("OUT OF RNG");
        m_ocNewHdgLabel->setText(QString("%1 (TRIG)").arg(trigHdg));
        UiHelpers::setCardValueRole(m_ocTeLabel, CardRole::Caution);
        UiHelpers::setCardValueRole(m_ocCaLabel, CardRole::Caution);
        UiHelpers::setCardValueRole(m_ocTotalCorrLabel, CardRole::Caution);
        UiHelpers::setCardValueRole(m_ocNewHdgLabel, CardRole::Caution);
        setOcTooltip(QString::fromStdString(res.warning_message));
    } else {
        // State 1: Normal / Small-angle caution 1-in-60 readout
        const QString dirPrefix = isRight ? "L " : "R ";
        m_ocTeLabel->setText(QString("%1°").arg(res.track_error_angle_deg, 0, 'f', 1));
        m_ocCaLabel->setText(QString("%1°").arg(res.closing_angle_deg, 0, 'f', 1));
        m_ocTotalCorrLabel->setText(QString("%1%2°").arg(dirPrefix).arg(res.total_heading_correction_deg, 0, 'f', 1));
        m_ocNewHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.corrected_heading_deg)));

        UiHelpers::setCardValueRole(m_ocTeLabel, CardRole::Accent);
        UiHelpers::setCardValueRole(m_ocCaLabel, CardRole::Tertiary);
        UiHelpers::setCardValueRole(m_ocNewHdgLabel, CardRole::Positive);

        if (res.small_angle_warning) {
            UiHelpers::setCardValueRole(m_ocTotalCorrLabel, CardRole::Caution);
            setOcTooltip(QString::fromStdString(res.warning_message));
        } else {
            UiHelpers::setCardValueRole(m_ocTotalCorrLabel, CardRole::Primary);
            setOcTooltip(QString("Exact trig: TE %1° + CA %2° = %3° → steer %4")
                .arg(res.exact_track_error_deg, 0, 'f', 1)
                .arg(res.exact_closing_angle_deg, 0, 'f', 1)
                .arg(res.exact_total_correction_deg, 0, 'f', 1)
                .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.exact_corrected_heading_deg))));
        }
    }
}

void WindNavTab::onViewDeviationCard()
{
    const auto& pal = ThemeManager::currentPalette();

    QDialog dlg(this);
    dlg.setWindowTitle("Compass Deviation Card (TVMDC)");
    if (window()) {
        dlg.setWindowIcon(window()->windowIcon());
    }
    dlg.setMinimumWidth(540);

    QVBoxLayout* root = new QVBoxLayout(&dlg);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    QFrame* headerCard = new QFrame(&dlg);
    headerCard->setObjectName("devHeaderCard");
    headerCard->setStyleSheet(QString(
        "#devHeaderCard { background-color: %1; border: 1px solid %2; border-radius: 8px; }")
        .arg(pal.groupBg, pal.border));
    QHBoxLayout* headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(12, 10, 12, 10);
    headerLayout->setSpacing(10);

    QVBoxLayout* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    QLabel* titleLbl = new QLabel("COMPASS DEVIATION CARD (TVMDC)", headerCard);
    titleLbl->setStyleSheet(QString("color: %1; font-size: 11pt; font-weight: bold; letter-spacing: 0.8px;").arg(pal.primary));
    QLabel* subLbl = new QLabel("CH = MH + Steer Delta   |   West is Best (+), East is Least (-)", headerCard);
    subLbl->setStyleSheet(QString("color: %1; font-size: 9pt;").arg(pal.textMuted));
    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);
    headerLayout->addLayout(titleCol, 1);

    const bool devEnabled = useDeviationCard();
    QLabel* statusPill = new QLabel(devEnabled ? "● ACTIVE" : "○ BYPASSED", headerCard);
    statusPill->setStyleSheet(devEnabled
        ? QString("background-color: %1; color: %2; border: 1px solid %2; border-radius: 4px; padding: 4px 10px; font-size: 8.5pt; font-weight: bold;").arg(pal.statusActiveBg, pal.safe)
        : QString("background-color: %1; color: %2; border: 1px solid %2; border-radius: 4px; padding: 4px 10px; font-size: 8.5pt; font-weight: bold;").arg(pal.statusBypassedBg, pal.caution));
    headerLayout->addWidget(statusPill);
    root->addWidget(headerCard);

    QFrame* solutionCard = new QFrame(&dlg);
    solutionCard->setObjectName("devSolutionCard");
    solutionCard->setStyleSheet(QString(
        "#devSolutionCard { background-color: %1; border: 1px solid %2; border-radius: 6px; }")
        .arg(pal.cardBg, pal.cardBorder));
    QHBoxLayout* solLayout = new QHBoxLayout(solutionCard);
    solLayout->setContentsMargins(12, 8, 12, 8);
    solLayout->setSpacing(8);

    const auto res = currentWindResult();
    if (res.valid) {
        QLabel* solPrefix = new QLabel("CURRENT SOLUTION:", solutionCard);
        solPrefix->setStyleSheet(QString("color: %1; font-size: 8.5pt; font-weight: bold;").arg(pal.textMuted));
        solLayout->addWidget(solPrefix);

        QLabel* mhLbl = new QLabel(QString("MH %1")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.magnetic_heading_deg))), solutionCard);
        mhLbl->setStyleSheet(QString("color: %1; font-size: 10pt; font-weight: bold;").arg(pal.accent));
        solLayout->addWidget(mhLbl);

        QLabel* arrow1 = new QLabel("→", solutionCard);
        arrow1->setStyleSheet(QString("color: %1; font-weight: bold;").arg(pal.textMuted));
        solLayout->addWidget(arrow1);

        QLabel* devLbl = new QLabel(QString("DEV %1%2")
            .arg(QString::fromStdString(res.deviation_str))
            .arg(devEnabled ? "" : " (OFF)"), solutionCard);
        devLbl->setStyleSheet(QString("color: %1; font-size: 10pt; font-weight: bold;").arg(pal.neutralMetric));
        solLayout->addWidget(devLbl);

        QLabel* arrow2 = new QLabel("→", solutionCard);
        arrow2->setStyleSheet(QString("color: %1; font-weight: bold;").arg(pal.textMuted));
        solLayout->addWidget(arrow2);

        QLabel* chLbl = new QLabel(QString("STEER CH %1")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.compass_heading_deg))), solutionCard);
        chLbl->setStyleSheet(QString("color: %1; font-size: 10pt; font-weight: bold;").arg(pal.secondary));
        solLayout->addWidget(chLbl);
        solLayout->addStretch();
    } else {
        QLabel* errLbl = new QLabel("CURRENT SOLUTION: Wind exceeds TAS (unable to hold course)", solutionCard);
        errLbl->setStyleSheet(QString("color: %1; font-size: 9.5pt; font-weight: bold;").arg(pal.danger));
        solLayout->addWidget(errLbl);
    }
    root->addWidget(solutionCard);

    const auto card = AeroCore::NavigationCore::getDefaultDeviationCard();
    const size_t half = (card.size() + 1) / 2;

    QHBoxLayout* tablesRow = new QHBoxLayout();
    tablesRow->setSpacing(10);

    auto buildHalfCard = [&dlg, &pal](const std::vector<AeroCore::CompassDeviationEntry>& entries, size_t startIdx, size_t endIdx) {
        QFrame* panelFrame = new QFrame(&dlg);
        panelFrame->setObjectName("devTableFrame");
        panelFrame->setStyleSheet(QString(
            "#devTableFrame { background-color: %1; border: 1px solid %2; border-radius: 8px; }")
            .arg(pal.groupBg, pal.border));

        QGridLayout* grid = new QGridLayout(panelFrame);
        grid->setContentsMargins(1, 1, 1, 1);
        grid->setSpacing(0);
        for (int c = 0; c < 3; ++c) {
            grid->setColumnStretch(c, 1);
        }

        const QString headers[3] = {"FOR (MH)", "STEER (CH)", "DEV (+W / -E)"};
        for (int c = 0; c < 3; ++c) {
            QLabel* h = new QLabel(headers[c], panelFrame);
            h->setAlignment(Qt::AlignCenter);
            QString radiusCss;
            if (c == 0) radiusCss = "border-top-left-radius: 7px;";
            else if (c == 2) radiusCss = "border-top-right-radius: 7px;";
            h->setStyleSheet(QString(
                "background-color: %1; color: %2; font-size: 8.5pt; font-weight: bold; "
                "padding: 6px 8px; border-bottom: 1px solid %3; %4")
                .arg(pal.badgeBg, pal.textMuted, pal.border, radiusCss));
            grid->addWidget(h, 0, c);
        }

        for (size_t idx = startIdx; idx < endIdx; ++idx) {
            const auto& e = entries[idx];
            const int row = static_cast<int>(idx - startIdx) + 1;
            const bool isLast = (idx + 1 == endIdx);
            const QString rowBg = ((idx - startIdx) % 2 == 0) ? pal.cardBg : pal.altRowBg;
            const QString bottomBorder = isLast ? QString() : QString("border-bottom: 1px solid %1;").arg(pal.scrollbarBorder);

            const int forDeg = static_cast<int>(std::round(e.for_magnetic_deg));
            const int steerDeg = static_cast<int>(std::round(e.steer_compass_deg));

            QString forText;
            QString forColor = pal.textPrimary;
            if (forDeg == 0) { forText = "N 360°"; forColor = pal.primary; }
            else if (forDeg == 90) { forText = "E 090°"; forColor = pal.primary; }
            else if (forDeg == 180) { forText = "S 180°"; forColor = pal.primary; }
            else if (forDeg == 270) { forText = "W 270°"; forColor = pal.primary; }
            else { forText = QString("%1°").arg(forDeg, 3, 10, QChar('0')); }

            const QString steerText = QString("%1°").arg(steerDeg == 0 ? 360 : steerDeg, 3, 10, QChar('0'));
            const QString devText = QString::fromStdString(AeroCore::NavigationCore::formatDeviation(e.deviation_deg));
            const QString devColor = (e.deviation_deg > 0.0) ? pal.accent
                : ((e.deviation_deg < 0.0) ? pal.softPrimary : pal.neutralMetric);

            const QString cellTexts[3] = {forText, steerText, devText};
            const QString cellColors[3] = {forColor, pal.secondary, devColor};

            for (int c = 0; c < 3; ++c) {
                QLabel* cell = new QLabel(cellTexts[c], panelFrame);
                cell->setAlignment(Qt::AlignCenter);
                QString cornerCss;
                if (isLast && c == 0) cornerCss = "border-bottom-left-radius: 7px;";
                else if (isLast && c == 2) cornerCss = "border-bottom-right-radius: 7px;";

                cell->setStyleSheet(QString(
                    "background-color: %1; color: %2; font-family: 'Consolas', 'Courier New', monospace; "
                    "font-size: 9.5pt; font-weight: bold; padding: 6px 8px; %3 %4")
                    .arg(rowBg, cellColors[c], bottomBorder, cornerCss));
                grid->addWidget(cell, row, c);
            }
        }

        return panelFrame;
    };

    tablesRow->addWidget(buildHalfCard(card, 0, half), 1);
    tablesRow->addWidget(buildHalfCard(card, half, card.size()), 1);
    root->addLayout(tablesRow);

    QHBoxLayout* footerRow = new QHBoxLayout();
    footerRow->setSpacing(10);
    QLabel* noteLbl = new QLabel("Linearly interpolated across 30° points (wraps 330° ↔ 360°).", &dlg);
    noteLbl->setStyleSheet(QString("color: %1; font-size: 8.5pt;").arg(pal.textMuted));
    footerRow->addWidget(noteLbl);
    footerRow->addStretch();

    QPushButton* closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setDefault(true);
    closeBtn->setMinimumWidth(90);
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    footerRow->addWidget(closeBtn);
    root->addLayout(footerRow);

    dlg.adjustSize();
    dlg.exec();
}

void WindNavTab::resetDefaults()
{
    restoreState(90.0, 150.0, 45.0, 30.0, 0.0, true);
    restoreSecondaryState(90.0, 82.0, 150.0, 127.0, 30.0, 3.0, 120.0, 90.0, true);
}

void WindNavTab::restoreState(double tc, double tas, double wdir, double wspd, double magVar, bool useDev)
{
    {
        QSignalBlocker b1(m_wtCourseSpin), b2(m_wtTasSpin), b3(m_wtWindDirSpin),
            b4(m_wtWindSpeedSpin), b5(m_wtMagVarSpin), b6(m_wtUseDevCheck);
        m_wtCourseSpin->setHeading(tc);
        m_wtTasSpin->setValue(std::clamp(tas, 10.0, 1800.0));
        m_wtWindDirSpin->setHeading(wdir);
        m_wtWindSpeedSpin->setValue(std::clamp(wspd, 0.0, 250.0));
        m_wtMagVarSpin->setValue(std::clamp(magVar, -45.0, 45.0));
        m_wtUseDevCheck->setChecked(useDev);
    }
    onWindTriangleInputsChanged();
}

void WindNavTab::restoreSecondaryState(
    double invCourse, double invHdg, double invTas, double invGs,
    double ocDistFlown, double ocDistOff, double ocDistRem, double ocCurHdg, bool ocIsRight)
{
    {
        QSignalBlocker b1(m_invCourseSpin), b2(m_invHdgSpin), b3(m_invTasSpin), b4(m_invGsSpin),
            b5(m_ocDistFlownSpin), b6(m_ocDistOffSpin), b7(m_ocDistRemSpin), b8(m_ocCurHdgSpin), b9(m_ocSideCombo);
        m_invCourseSpin->setHeading(invCourse);
        m_invHdgSpin->setHeading(invHdg);
        m_invTasSpin->setValue(std::clamp(invTas, 10.0, 1800.0));
        m_invGsSpin->setValue(std::clamp(invGs, 0.0, 2000.0));

        m_ocDistFlownSpin->setValue(std::clamp(ocDistFlown, 1.0, 5000.0));
        m_ocDistOffSpin->setValue(std::clamp(ocDistOff, 0.0, 500.0));
        m_ocDistRemSpin->setValue(std::clamp(ocDistRem, 1.0, 5000.0));
        m_ocCurHdgSpin->setHeading(ocCurHdg);
        m_ocSideCombo->setCurrentIndex(ocIsRight ? 0 : 1);
    }
    onInverseWindInputsChanged();
    onOffCourseInputsChanged();
}

double WindNavTab::trueCourseDeg() const { return m_wtCourseSpin ? m_wtCourseSpin->headingDeg() : 90.0; }
double WindNavTab::tasKts() const { return m_wtTasSpin ? m_wtTasSpin->value() : 150.0; }
double WindNavTab::windDirDeg() const { return m_wtWindDirSpin ? m_wtWindDirSpin->headingDeg() : 45.0; }
double WindNavTab::windSpeedKts() const { return m_wtWindSpeedSpin ? m_wtWindSpeedSpin->value() : 30.0; }
double WindNavTab::magVarDeg() const { return m_wtMagVarSpin ? m_wtMagVarSpin->value() : 0.0; }
bool WindNavTab::useDeviationCard() const { return !m_wtUseDevCheck || m_wtUseDevCheck->isChecked(); }

double WindNavTab::invCourseDeg() const { return m_invCourseSpin ? m_invCourseSpin->headingDeg() : 90.0; }
double WindNavTab::invHeadingDeg() const { return m_invHdgSpin ? m_invHdgSpin->headingDeg() : 82.0; }
double WindNavTab::invTasKts() const { return m_invTasSpin ? m_invTasSpin->value() : 150.0; }
double WindNavTab::invGsKts() const { return m_invGsSpin ? m_invGsSpin->value() : 127.0; }
double WindNavTab::ocDistFlownNm() const { return m_ocDistFlownSpin ? m_ocDistFlownSpin->value() : 30.0; }
double WindNavTab::ocDistOffNm() const { return m_ocDistOffSpin ? m_ocDistOffSpin->value() : 3.0; }
double WindNavTab::ocDistRemNm() const { return m_ocDistRemSpin ? m_ocDistRemSpin->value() : 120.0; }
double WindNavTab::ocCurrentHeadingDeg() const { return m_ocCurHdgSpin ? m_ocCurHdgSpin->headingDeg() : 90.0; }
bool WindNavTab::ocIsRightOfCourse() const { return !m_ocSideCombo || m_ocSideCombo->currentData().toBool(); }
