#include "RunwayHoldTab.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>

RunwayHoldTab::RunwayHoldTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    onRunwayWindInputsChanged();
    onHoldingPatternInputsChanged();
}

void RunwayHoldTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    // Left: Runway Crosswind Controls & Visualizer
    QWidget* leftPanel = new QWidget();
    QVBoxLayout* vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 0, 0);

    QGroupBox* rwyGroup = new QGroupBox("Runway Crosswind & Headwind Analyzer", leftPanel);
    QGridLayout* gRwy = new QGridLayout(rwyGroup);
    gRwy->setSpacing(8);

    gRwy->addWidget(new QLabel("Runway Number (01-36):"), 0, 0);
    m_rwNumberSpin = new QSpinBox(rwyGroup);
    m_rwNumberSpin->setRange(1, 36);
    m_rwNumberSpin->setWrapping(true);
    m_rwNumberSpin->setValue(27);
    gRwy->addWidget(m_rwNumberSpin, 0, 1);

    QLabel* rwyHdgLbl = new QLabel("Exact Mag Heading:", rwyGroup);
    rwyHdgLbl->setToolTip("Auto-set to Runway × 10°; editable for real-world ±5° published runway magnetic heading");
    gRwy->addWidget(rwyHdgLbl, 0, 2);
    m_rwMagHeadingSpin = new UiHelpers::HeadingSpinBox(rwyGroup);
    m_rwMagHeadingSpin->setHeading(270.0);
    m_rwMagHeadingSpin->setToolTip("Exact published runway magnetic heading");
    gRwy->addWidget(m_rwMagHeadingSpin, 0, 3);

    gRwy->addWidget(new QLabel("Wind Direction (FROM):"), 1, 0);
    m_rwWindDirSpin = new UiHelpers::HeadingSpinBox(rwyGroup);
    m_rwWindDirSpin->setHeading(300.0);
    gRwy->addWidget(m_rwWindDirSpin, 1, 1);

    gRwy->addWidget(new QLabel("Wind Speed:"), 1, 2);
    m_rwWindSpeedSpin = new QDoubleSpinBox(rwyGroup);
    m_rwWindSpeedSpin->setRange(0, 100);
    m_rwWindSpeedSpin->setDecimals(0);
    m_rwWindSpeedSpin->setValue(18);
    m_rwWindSpeedSpin->setSuffix(" kt");
    gRwy->addWidget(m_rwWindSpeedSpin, 1, 3);

    gRwy->addWidget(new QLabel("Wind Gust:"), 2, 0);
    m_rwWindGustSpin = new QDoubleSpinBox(rwyGroup);
    m_rwWindGustSpin->setRange(0, 100);
    m_rwWindGustSpin->setDecimals(0);
    m_rwWindGustSpin->setValue(24);
    m_rwWindGustSpin->setSuffix(" kt");
    gRwy->addWidget(m_rwWindGustSpin, 2, 1);

    gRwy->addWidget(new QLabel("Max Crosswind Limit:"), 2, 2);
    m_rwMaxXwSpin = new QDoubleSpinBox(rwyGroup);
    m_rwMaxXwSpin->setRange(5, 50);
    m_rwMaxXwSpin->setDecimals(0);
    m_rwMaxXwSpin->setValue(20);
    m_rwMaxXwSpin->setSuffix(" kt");
    gRwy->addWidget(m_rwMaxXwSpin, 2, 3);

    connect(m_rwNumberSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int rwy) {
        {
            QSignalBlocker b(m_rwMagHeadingSpin);
            m_rwMagHeadingSpin->setHeading(static_cast<double>(rwy) * 10.0);
        }
        onRunwayWindInputsChanged();
    });
    connect(m_rwMagHeadingSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onRunwayWindInputsChanged);
    connect(m_rwWindDirSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onRunwayWindInputsChanged);
    connect(m_rwWindSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onRunwayWindInputsChanged);
    connect(m_rwWindGustSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onRunwayWindInputsChanged);
    connect(m_rwMaxXwSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onRunwayWindInputsChanged);

    vLeft->addWidget(rwyGroup);

    m_rwWidget = new RunwayCrosswindWidget(leftPanel);
    vLeft->addWidget(m_rwWidget, 1);

    connect(m_rwWidget, &RunwayCrosswindWidget::windDirChanged, this, [this](double wdir) {
        {
            QSignalBlocker b(m_rwWindDirSpin);
            m_rwWindDirSpin->setHeading(wdir);
        }
        onRunwayWindInputsChanged();
    });

    hLayout->addWidget(leftPanel, 1);

    // Right: Holding Pattern Entry Advisor & Visualizer
    QWidget* rightPanel = new QWidget();
    QVBoxLayout* vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);

    QGroupBox* hpGroup = new QGroupBox("Holding Pattern Entry Advisor (FAA / ICAO)", rightPanel);
    QGridLayout* gHp = new QGridLayout(hpGroup);
    gHp->setSpacing(8);

    gHp->addWidget(new QLabel("Holding Inbound Course:"), 0, 0);
    m_hpInboundCourseSpin = new UiHelpers::HeadingSpinBox(hpGroup);
    m_hpInboundCourseSpin->setHeading(180.0);
    gHp->addWidget(m_hpInboundCourseSpin, 0, 1);

    gHp->addWidget(new QLabel("Turn Direction:"), 1, 0);
    m_hpTurnDirCombo = new QComboBox(hpGroup);
    m_hpTurnDirCombo->addItem("Standard (Right Turns)");
    m_hpTurnDirCombo->addItem("Non-Standard (Left Turns)");
    gHp->addWidget(m_hpTurnDirCombo, 1, 1);

    gHp->addWidget(new QLabel("Aircraft Inbound Heading:"), 2, 0);
    m_hpAircraftHeadingSpin = new UiHelpers::HeadingSpinBox(hpGroup);
    m_hpAircraftHeadingSpin->setHeading(360.0);
    gHp->addWidget(m_hpAircraftHeadingSpin, 2, 1);

    connect(m_hpInboundCourseSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onHoldingPatternInputsChanged);
    connect(m_hpTurnDirCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &RunwayHoldTab::onHoldingPatternInputsChanged);
    connect(m_hpAircraftHeadingSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &RunwayHoldTab::onHoldingPatternInputsChanged);

    QGridLayout* gHpCards = new QGridLayout();
    gHpCards->setSpacing(6);
    m_hpEntryTypeLabel = UiHelpers::createTelemetryCard("RECOMMENDED ENTRY PROCEDURE", "DIRECT ENTRY", "#00ff9d", gHpCards, 0, 0).value;
    m_hpEntryDescLabel = UiHelpers::createTelemetryCard("PILOT ACTION CHECKLIST", "--", "#00d2ff", gHpCards, 1, 0, 1, 1, true).value;
    gHp->addLayout(gHpCards, 3, 0, 1, 2);

    vRight->addWidget(hpGroup);

    m_hpWidget = new HoldingPatternWidget(rightPanel);
    vRight->addWidget(m_hpWidget, 1);

    hLayout->addWidget(rightPanel, 1);
}

int RunwayHoldTab::runwayNumber() const { return m_rwNumberSpin ? m_rwNumberSpin->value() : 27; }
double RunwayHoldTab::runwayMagHeadingDeg() const { return m_rwMagHeadingSpin ? m_rwMagHeadingSpin->headingDeg() : 270.0; }
double RunwayHoldTab::windDirDeg() const { return m_rwWindDirSpin ? m_rwWindDirSpin->headingDeg() : 300.0; }
double RunwayHoldTab::windSpeedKts() const { return m_rwWindSpeedSpin ? m_rwWindSpeedSpin->value() : 18.0; }
double RunwayHoldTab::windGustKts() const { return m_rwWindGustSpin ? m_rwWindGustSpin->value() : 24.0; }
double RunwayHoldTab::maxCrosswindLimit() const { return m_rwMaxXwSpin ? m_rwMaxXwSpin->value() : 20.0; }
double RunwayHoldTab::holdInboundCourseDeg() const { return m_hpInboundCourseSpin ? m_hpInboundCourseSpin->headingDeg() : 180.0; }
bool RunwayHoldTab::holdIsStandardRight() const { return !m_hpTurnDirCombo || m_hpTurnDirCombo->currentIndex() == 0; }
double RunwayHoldTab::holdAircraftHeadingDeg() const { return m_hpAircraftHeadingSpin ? m_hpAircraftHeadingSpin->headingDeg() : 0.0; }

AeroCore::RunwayWindResult RunwayHoldTab::currentRunwayResult() const
{
    return AeroCore::NavigationCore::calculateRunwayWindExact(
        runwayNumber(),
        runwayMagHeadingDeg(),
        windDirDeg(),
        windSpeedKts(),
        windGustKts());
}

AeroCore::HoldingPatternResult RunwayHoldTab::currentHoldingResult() const
{
    return AeroCore::NavigationCore::calculateHoldingEntry(
        holdInboundCourseDeg(),
        holdAircraftHeadingDeg(),
        holdIsStandardRight());
}

void RunwayHoldTab::onRunwayWindInputsChanged()
{
    if (!m_rwNumberSpin || !m_rwWidget) return;
    m_rwWidget->setRunwayExactAndWind(
        m_rwNumberSpin->value(),
        m_rwMagHeadingSpin->headingDeg(),
        m_rwWindDirSpin->headingDeg(),
        m_rwWindSpeedSpin->value(),
        m_rwWindGustSpin->value(),
        m_rwMaxXwSpin->value());
    emit stateChanged();
}

void RunwayHoldTab::onHoldingPatternInputsChanged()
{
    if (!m_hpInboundCourseSpin || !m_hpEntryTypeLabel) return;

    const auto res = currentHoldingResult();
    m_hpEntryTypeLabel->setText(QString::fromStdString(res.entry_name));
    if (res.entry_type == AeroCore::HoldingEntryType::Teardrop) {
        UiHelpers::setCardValueColor(m_hpEntryTypeLabel, "#ffaa00");
    } else if (res.entry_type == AeroCore::HoldingEntryType::Parallel) {
        UiHelpers::setCardValueColor(m_hpEntryTypeLabel, "#ff6080");
    } else {
        UiHelpers::setCardValueColor(m_hpEntryTypeLabel, "#00ff9d");
    }
    m_hpEntryDescLabel->setText(QString::fromStdString(res.entry_description));

    if (m_hpWidget) {
        m_hpWidget->setHoldingState(res);
    }
    emit stateChanged();
}

void RunwayHoldTab::resetDefaults()
{
    restoreState(27, 270.0, 300.0, 18.0, 24.0, 20.0, 180.0, true, 360.0);
}

void RunwayHoldTab::restoreState(
    int runwayNum, double runwayMagHdg, double windDirDeg, double windSpeedKts, double windGustKts, double maxXwKts,
    double holdInboundDeg, bool holdStandardRight, double holdAcHeadingDeg)
{
    {
        QSignalBlocker b1(m_rwNumberSpin), b2(m_rwMagHeadingSpin), b3(m_rwWindDirSpin),
            b4(m_rwWindSpeedSpin), b5(m_rwWindGustSpin), b6(m_rwMaxXwSpin),
            b7(m_hpInboundCourseSpin), b8(m_hpTurnDirCombo), b9(m_hpAircraftHeadingSpin);
        m_rwNumberSpin->setValue(std::clamp(runwayNum, 1, 36));
        m_rwMagHeadingSpin->setHeading(runwayMagHdg);
        m_rwWindDirSpin->setHeading(windDirDeg);
        m_rwWindSpeedSpin->setValue(std::clamp(windSpeedKts, 0.0, 100.0));
        m_rwWindGustSpin->setValue(std::clamp(windGustKts, 0.0, 100.0));
        m_rwMaxXwSpin->setValue(std::clamp(maxXwKts, 5.0, 50.0));
        m_hpInboundCourseSpin->setHeading(holdInboundDeg);
        m_hpTurnDirCombo->setCurrentIndex(holdStandardRight ? 0 : 1);
        m_hpAircraftHeadingSpin->setHeading(holdAcHeadingDeg);
    }
    onRunwayWindInputsChanged();
    onHoldingPatternInputsChanged();
}
