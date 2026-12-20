#include "PocketPilot.h"
#include <QtWidgets/QApplication>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QTabBar>
#include <QtGui/QClipboard>
#include <QtGui/QHoverEvent>
#include <QtGui/QIcon>
#include <QtGui/QMouseEvent>
#include <QtGui/QPixmap>
#include <QtCore/QDateTime>
#include <QtCore/QEvent>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

namespace {

struct TelemetryCard {
    QLabel* title = nullptr;
    QLabel* value = nullptr;
};

TelemetryCard createTelemetryCard(
    const QString& title,
    const QString& initialVal,
    const QString& colorHex,
    QGridLayout* grid,
    int row,
    int col,
    int rowSpan = 1,
    int colSpan = 1,
    bool wordWrap = false,
    bool compact = false)
{
    QWidget *card = new QWidget();
    card->setObjectName("telemetryCard");
    QVBoxLayout *vbox = new QVBoxLayout(card);
    if (compact) {
        vbox->setContentsMargins(6, 5, 6, 5);
    } else {
        vbox->setContentsMargins(8, 6, 8, 6);
    }
    vbox->setSpacing(2);

    QLabel *lblTitle = new QLabel(title, card);
    lblTitle->setStyleSheet(QString("color: #7d90a8; font-size: %1px; font-weight: bold;")
        .arg(compact ? 10 : 11));
    vbox->addWidget(lblTitle);

    QLabel *lblVal = new QLabel(initialVal, card);
    lblVal->setWordWrap(wordWrap);
    const int valFontPx = wordWrap ? 12 : (compact ? 14 : 15);
    lblVal->setStyleSheet(QString("color: %1; font-size: %2px; font-weight: bold;")
        .arg(colorHex)
        .arg(valFontPx));
    vbox->addWidget(lblVal);

    grid->addWidget(card, row, col, rowSpan, colSpan);
    return {lblTitle, lblVal};
}

QString formatSigned(double val, int decimals = 1)
{
    const double rounded = std::round(val * std::pow(10.0, decimals)) / std::pow(10.0, decimals);
    if (std::abs(rounded) < 1e-9) {
        return QString("+%1").arg(0.0, 0, 'f', decimals);
    }
    return QString("%1%2").arg(rounded > 0.0 ? "+" : "").arg(rounded, 0, 'f', decimals);
}

QScrollArea* wrapInScrollArea(QWidget* content, bool disableHorizontalScroll = false)
{
    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    if (disableHorizontalScroll) {
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
    scroll->setWidget(content);
    return scroll;
}

} // namespace

PocketPilot::PocketPilot(QWidget *parent)
    : QMainWindow(parent)
{
    m_presets = AeroCore::FlightEnvelope::getPresets();
    if (!m_presets.empty()) {
        const size_t defaultIdx = std::min<size_t>(3, m_presets.size() - 1);
        m_activeProfile = m_presets[defaultIdx];
    }

    setupUI();
    setupStyling();
    populateProfiles();

    // Trigger initial updates across all tabs
    onHighAltInputsChanged();
    onWindTriangleInputsChanged();
    onInverseWindInputsChanged();
    onOffCourseInputsChanged();
    onAltimetryInputsChanged();
    onAirspeedLabInputsChanged();
    onFuelPlanningInputsChanged();
    onClimbDescentInputsChanged();
    onRunwayWindInputsChanged();
    onHoldingPatternInputsChanged();
    onConvertSpeed(250.0);
    onConvertDist(100.0);
    onConvertPress(29.92);
    onConvertTemp(15.0);
    onConvertFuel(100.0);
    generateFlightBriefing(false);
}

PocketPilot::~PocketPilot()
{
}

void PocketPilot::setupStyling()
{
    const QString style = R"(
        QMainWindow {
            background-color: #12151b;
        }
        QDialog, QMessageBox {
            background-color: #12151b;
            color: #dce4f0;
        }
        QMessageBox QLabel {
            color: #dce4f0;
        }
        QWidget {
            color: #dce4f0;
            font-family: 'Segoe UI', 'SF Pro Display', Roboto, sans-serif;
            font-size: 13px;
        }
        QWidget#telemetryCard {
            background-color: #10141c;
            border: 1px solid #253040;
            border-radius: 6px;
        }
        QTabWidget::pane {
            border: 1px solid #232b38;
            background-color: #161b24;
            border-radius: 6px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #1c232f;
            color: #8fa0b5;
            padding: 8px 5px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            border: 1px solid #232b38;
            border-bottom: none;
            margin-right: 1px;
            font-size: 12px;
            font-weight: bold;
        }
        QTabBar::tab:selected {
            background-color: #161b24;
            color: #00d2ff;
            border-top: 3px solid #00d2ff;
        }
        QTabBar::tab:hover:!selected {
            background-color: #242c3b;
            color: #c5d4e8;
        }
        QTabBar QToolButton {
            background-color: #1c232f;
            color: #00d2ff;
            border: 1px solid #283344;
            border-radius: 4px;
            margin: 2px;
        }
        QTabBar QToolButton:hover {
            background-color: #242c3b;
            border-color: #00d2ff;
        }
        QTabBar QToolButton:disabled {
            color: #4b5a70;
            border-color: #1e2633;
        }
        QGroupBox {
            background-color: #181f2b;
            border: 1px solid #283344;
            border-radius: 8px;
            margin-top: 14px;
            font-weight: bold;
            color: #00d2ff;
            padding: 12px 8px 8px 8px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 12px;
            padding: 0 6px;
            background-color: #181f2b;
        }
        QLabel {
            color: #b0c0d4;
            background: transparent;
            border: none;
        }
        QCheckBox {
            color: #b0c0d4;
            font-weight: bold;
            spacing: 6px;
        }
        QCheckBox::indicator {
            width: 15px;
            height: 15px;
            border: 1px solid #313e52;
            border-radius: 3px;
            background-color: #10141c;
        }
        QCheckBox::indicator:checked {
            background-color: #00d2ff;
            border-color: #00d2ff;
        }
        QComboBox, QLineEdit {
            background-color: #10141c;
            border: 1px solid #313e52;
            border-radius: 5px;
            padding: 5px 8px;
            color: #00ffc8;
            font-weight: bold;
            selection-background-color: #00d2ff;
            selection-color: #10141c;
        }
        QComboBox:focus, QLineEdit:focus {
            border: 1px solid #00d2ff;
            background-color: #131924;
        }
        QDoubleSpinBox, QSpinBox {
            background-color: #10141c;
            border: 1px solid #313e52;
            border-radius: 5px;
            padding-top: 4px;
            padding-bottom: 4px;
            padding-left: 6px;
            padding-right: 22px;
            color: #00ffc8;
            font-weight: bold;
            selection-background-color: #00d2ff;
            selection-color: #10141c;
            min-height: 22px;
        }
        QDoubleSpinBox:focus, QSpinBox:focus {
            border: 1px solid #00d2ff;
            background-color: #131924;
        }
        QDoubleSpinBox::up-button, QSpinBox::up-button {
            subcontrol-origin: border;
            subcontrol-position: top right;
            width: 20px;
            height: 14px;
            border-left: 1px solid #313e52;
            border-bottom: 1px solid #313e52;
            border-top-right-radius: 4px;
            background-color: #1c2534;
        }
        QDoubleSpinBox::up-button:hover, QSpinBox::up-button:hover {
            background-color: #00d2ff;
        }
        QDoubleSpinBox::up-button:pressed, QSpinBox::up-button:pressed {
            background-color: #0099cc;
        }
        QDoubleSpinBox::up-arrow, QSpinBox::up-arrow {
            width: 7px;
            height: 5px;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-bottom: 5px solid #00d2ff;
        }
        QDoubleSpinBox::down-button, QSpinBox::down-button {
            subcontrol-origin: border;
            subcontrol-position: bottom right;
            width: 20px;
            height: 14px;
            border-left: 1px solid #313e52;
            border-bottom-right-radius: 4px;
            background-color: #1c2534;
        }
        QDoubleSpinBox::down-button:hover, QSpinBox::down-button:hover {
            background-color: #00d2ff;
        }
        QDoubleSpinBox::down-button:pressed, QSpinBox::down-button:pressed {
            background-color: #0099cc;
        }
        QDoubleSpinBox::down-arrow, QSpinBox::down-arrow {
            width: 7px;
            height: 5px;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 5px solid #00d2ff;
        }
        QComboBox::drop-down {
            border: none;
            width: 20px;
        }
        QComboBox QAbstractItemView {
            background-color: #181f2b;
            color: #dce4f0;
            selection-background-color: #00d2ff;
            selection-color: #10141c;
            border: 1px solid #313e52;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: #232d3d;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: #00d2ff;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #ffffff;
            border: 2px solid #00d2ff;
            width: 16px;
            margin-top: -6px;
            margin-bottom: -6px;
            border-radius: 8px;
        }
        QPushButton {
            background-color: #1d2736;
            color: #00d2ff;
            border: 1px solid #00d2ff;
            border-radius: 5px;
            padding: 6px 12px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #00d2ff;
            color: #10141c;
        }
        QPushButton:pressed {
            background-color: #0099cc;
            color: #10141c;
        }
        QPushButton#primaryActionBtn {
            background-color: #00d2ff;
            color: #0f141d;
            border: none;
            border-radius: 4px;
            padding: 6px 14px;
            font-weight: bold;
        }
        QPushButton#primaryActionBtn:hover {
            background-color: #33dcff;
            color: #0f141d;
        }
        QPushButton#primaryActionBtn:pressed {
            background-color: #00b4e6;
            color: #0f141d;
        }
        QTextEdit {
            background-color: #10141c;
            border: 1px solid #283344;
            border-radius: 6px;
            color: #c5d4e8;
            font-family: 'Consolas', 'Courier New', monospace;
            padding: 8px;
        }
        QScrollArea {
            border: none;
            background-color: transparent;
        }
        QScrollArea > QWidget > QWidget {
            background-color: transparent;
        }
        QAbstractScrollArea::corner {
            background-color: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background-color: #10141c;
            width: 10px;
            margin: 2px 0px 2px 0px;
            border: 1px solid #1e2633;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background-color: #2c3a4f;
            min-height: 28px;
            border-radius: 4px;
            margin: 1px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: #00d2ff;
        }
        QScrollBar::handle:vertical:pressed {
            background-color: #0099cc;
        }
        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
            border: none;
            background: none;
        }
        QScrollBar::add-page:vertical,
        QScrollBar::sub-page:vertical {
            background: none;
        }
        QScrollBar:horizontal {
            background-color: #10141c;
            height: 10px;
            margin: 0px 2px 0px 2px;
            border: 1px solid #1e2633;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal {
            background-color: #2c3a4f;
            min-width: 28px;
            border-radius: 4px;
            margin: 1px;
        }
        QScrollBar::handle:horizontal:hover {
            background-color: #00d2ff;
        }
        QScrollBar::handle:horizontal:pressed {
            background-color: #0099cc;
        }
        QScrollBar::add-line:horizontal,
        QScrollBar::sub-line:horizontal {
            width: 0px;
            border: none;
            background: none;
        }
        QScrollBar::add-page:horizontal,
        QScrollBar::sub-page:horizontal {
            background: none;
        }
    )";
    this->setStyleSheet(style);
}

void PocketPilot::setupUI()
{
    setWindowTitle("PocketPilot — Advanced E6-B Aviation & High-Altitude Flight Suite");
    setWindowIcon(QIcon(":/resources/app_icon.png"));
    resize(1280, 860);
    setMinimumSize(1024, 700);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(12, 10, 12, 10);
    mainLayout->setSpacing(8);

    // Top Header / Profile Bar
    QHBoxLayout *headerLayout = new QHBoxLayout();

    QLabel *iconLabel = new QLabel(this);
    QPixmap iconPix(":/resources/app_icon.png");
    if (!iconPix.isNull()) {
        iconLabel->setPixmap(iconPix.scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    headerLayout->addWidget(iconLabel);

    QLabel *appLogo = new QLabel("POCKETPILOT", this);
    appLogo->setStyleSheet("color: #00d2ff; font-size: 18px; font-weight: bold; letter-spacing: 1.5px;");
    headerLayout->addWidget(appLogo);

    headerLayout->addSpacing(14);

    QLabel *profLabel = new QLabel("Aircraft Profile:", this);
    profLabel->setStyleSheet("font-weight: bold; color: #8fa0b5;");
    headerLayout->addWidget(profLabel);

    m_profileCombo = new QComboBox(this);
    m_profileCombo->setMinimumWidth(220);
    connect(m_profileCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PocketPilot::onProfileSelected);
    headerLayout->addWidget(m_profileCombo);

    headerLayout->addSpacing(12);

    m_aircraftInfoBadge = new QLabel(this);
    m_aircraftInfoBadge->setStyleSheet("background-color: #1c2432; color: #00ffc8; padding: 4px 10px; border-radius: 4px; font-weight: bold; border: 1px solid #2a374a;");
    headerLayout->addWidget(m_aircraftInfoBadge);

    headerLayout->addStretch();

    QPushButton *briefingBtn = new QPushButton("Generate Briefing", this);
    briefingBtn->setObjectName("primaryActionBtn");
    briefingBtn->setIcon(AviationIcons::themedSvgIcon(":/resources/icons/action_briefing.svg", "#0F141D", "#0F141D"));
    briefingBtn->setIconSize(QSize(16, 16));
    connect(briefingBtn, &QPushButton::clicked, this, &PocketPilot::onGenerateFlightBriefing);
    headerLayout->addWidget(briefingBtn);

    mainLayout->addLayout(headerLayout);

    // Main Tab Widget
    m_tabs = new QTabWidget(this);
    m_tabs->setIconSize(QSize(18, 18));
    m_tabs->setUsesScrollButtons(true);
    m_tabs->tabBar()->setMouseTracking(true);
    m_tabs->tabBar()->installEventFilter(this);

    struct TabDef {
        QWidget* page;
        const char* label;
        const char* iconPath;
    };
    const TabDef tabDefs[] = {
        { createHighAltitudeTab(), "High-Altitude && Aero", ":/resources/icons/tab_high_altitude.svg" },
        { createWindNavTab(),      "Wind && Navigation",    ":/resources/icons/tab_wind_nav.svg" },
        { createAltimetryTab(),    "Altimetry && DA",       ":/resources/icons/tab_altimetry.svg" },
        { createAirspeedLabTab(),  "Airspeed Lab",          ":/resources/icons/tab_airspeed.svg" },
        { createFlightPlanTab(),   "Flight && Fuel Plan",   ":/resources/icons/tab_flight_plan.svg" },
        { createClimbDescentTab(), "Climb && Descent",      ":/resources/icons/tab_climb_descent.svg" },
        { createE6BWheelTab(),     "E6-B Wheel",            ":/resources/icons/tab_e6b_wheel.svg" },
        { createRunwayHoldTab(),   "Runway && Hold",        ":/resources/icons/tab_runway_hold.svg" },
        { createConverterTab(),    "Converter && Log",      ":/resources/icons/tab_converter_log.svg" }
    };

    m_tabIcons.clear();
    m_tabIcons.reserve(sizeof(tabDefs) / sizeof(tabDefs[0]));
    for (const auto& def : tabDefs) {
        m_tabIcons.push_back(AviationIcons::makeTabIconSet(QString::fromLatin1(def.iconPath)));
        m_tabs->addTab(def.page, m_tabIcons.back().normal, QString::fromLatin1(def.label));
    }

    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int) {
        updateTabIcons();
    });
    updateTabIcons();

    mainLayout->addWidget(m_tabs);
}

void PocketPilot::updateTabIcons()
{
    if (!m_tabs) return;
    const int activeIdx = m_tabs->currentIndex();
    const int count = std::min(m_tabs->count(), static_cast<int>(m_tabIcons.size()));
    for (int i = 0; i < count; ++i) {
        if (i == activeIdx) {
            m_tabs->setTabIcon(i, m_tabIcons[static_cast<size_t>(i)].selected);
        } else if (i == m_hoveredTabIndex) {
            m_tabs->setTabIcon(i, m_tabIcons[static_cast<size_t>(i)].hover);
        } else {
            m_tabs->setTabIcon(i, m_tabIcons[static_cast<size_t>(i)].normal);
        }
    }
}

bool PocketPilot::eventFilter(QObject *watched, QEvent *event)
{
    if (m_tabs && watched == m_tabs->tabBar()) {
        QTabBar *bar = m_tabs->tabBar();
        int nextHovered = m_hoveredTabIndex;
        if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent*>(event);
            nextHovered = bar->tabAt(me->position().toPoint());
        } else if (event->type() == QEvent::HoverMove) {
            auto *he = static_cast<QHoverEvent*>(event);
            nextHovered = bar->tabAt(he->position().toPoint());
        } else if (event->type() == QEvent::Leave || event->type() == QEvent::HoverLeave) {
            nextHovered = -1;
        }

        if (nextHovered != m_hoveredTabIndex) {
            m_hoveredTabIndex = nextHovered;
            updateTabIcons();
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void PocketPilot::populateProfiles()
{
    QSignalBlocker blocker(m_profileCombo);
    m_profileCombo->clear();
    for (const auto& p : m_presets) {
        m_profileCombo->addItem(QString::fromStdString(p.name + " (" + p.category + ")"));
    }
    if (!m_presets.empty()) {
        const int defaultIdx = static_cast<int>(std::min<size_t>(3, m_presets.size() - 1));
        m_profileCombo->setCurrentIndex(defaultIdx);
        onProfileSelected(defaultIdx);
    }
}

void PocketPilot::onProfileSelected(int index)
{
    if (index < 0 || index >= static_cast<int>(m_presets.size())) return;
    m_activeProfile = m_presets[static_cast<size_t>(index)];

    QString badge;
    if (m_activeProfile.is_piston) {
        badge = QString("VNE: %1 kt | Ceiling: %2 ft | VS1: %3 kt")
            .arg(static_cast<int>(m_activeProfile.vmo_kts))
            .arg(static_cast<int>(m_activeProfile.service_ceiling_ft))
            .arg(static_cast<int>(m_activeProfile.vs1_kts));
    } else {
        badge = QString("VMO: %1 kt | MMO: M%2 | Ceiling: FL%3 | VS1: %4 kt")
            .arg(static_cast<int>(m_activeProfile.vmo_kts))
            .arg(m_activeProfile.mmo, 0, 'f', 2)
            .arg(static_cast<int>(m_activeProfile.service_ceiling_ft / 100.0))
            .arg(static_cast<int>(m_activeProfile.vs1_kts));
    }
    m_aircraftInfoBadge->setText(badge);

    if (m_envelopeChart) {
        m_envelopeChart->setAircraftProfile(m_activeProfile);
    }

    if (m_haAltSpin && m_haAltSlider) {
        if (m_haAltSpin->value() > m_activeProfile.service_ceiling_ft ||
            (m_activeProfile.service_ceiling_ft > 25000.0 && m_haAltSpin->value() < 15000.0)) {
            QSignalBlocker b1(m_haAltSpin), b2(m_haAltSlider);
            m_haAltSpin->setValue(m_activeProfile.typical_cruise_alt_ft);
            m_haAltSlider->setValue(static_cast<int>(std::round(m_activeProfile.typical_cruise_alt_ft / 100.0)));
        }
    }

    if (m_haSpeedSpin && m_haAltSpin) {
        const double curAlt = m_haAltSpin->value();
        const double deltaIsa = m_haDeltaIsaSpin ? m_haDeltaIsaSpin->value() : 0.0;
        const double recovery = m_haProbeRecoverySpin ? m_haProbeRecoverySpin->value() : 0.98;
        const double curVal = m_haSpeedSpin->value();
        AeroCore::HighAltitudeAirspeedState curState;
        if (m_haCurrentSpeedMode == 0) curState = AeroCore::CompressibilityModel::fromCAS(curVal, curAlt, deltaIsa, recovery);
        else if (m_haCurrentSpeedMode == 1) curState = AeroCore::CompressibilityModel::fromMach(curVal, curAlt, deltaIsa, recovery);
        else curState = AeroCore::CompressibilityModel::fromTAS(curVal, curAlt, deltaIsa, recovery);

        const auto atmo = AeroCore::AtmosphereModel::calculate(curAlt, deltaIsa);
        const auto cruiseState = AeroCore::CompressibilityModel::fromMach(m_activeProfile.typical_cruise_mach, curAlt, deltaIsa, recovery);
        const auto op = AeroCore::FlightEnvelope::evaluateState(m_activeProfile, curAlt, curState, deltaIsa);

        if (op.is_overspeed || op.is_in_stall) {
            QSignalBlocker bSpd(m_haSpeedSpin);
            if (m_haCurrentSpeedMode == 0) {
                m_haSpeedSpin->setValue(std::clamp(cruiseState.cas_kts, m_activeProfile.vs1_kts + 10.0, m_activeProfile.vmo_kts - 10.0));
            } else if (m_haCurrentSpeedMode == 1) {
                m_haSpeedSpin->setValue(std::min(m_activeProfile.typical_cruise_mach, m_activeProfile.mmo - 0.02));
            } else {
                m_haSpeedSpin->setValue(m_activeProfile.typical_cruise_mach * atmo.speed_of_sound_kts);
            }
        }
    }

    if (m_haThrustTitleLabel) {
        m_haThrustTitleLabel->setText(m_activeProfile.is_piston ? "PISTON POWER RATIO" : "TURBINE THRUST RATIO");
    }

    if (m_fpFuelFlowSpin) {
        QSignalBlocker b(m_fpFuelFlowSpin);
        m_fpFuelFlowSpin->setSuffix(m_activeProfile.is_pph ? " PPH (lbs/h)" : " GPH (gal/h)");
        m_fpFuelFlowSpin->setValue(m_activeProfile.fuel_flow_cruise);
    }
    if (m_fpFuelOnboardSpin) {
        QSignalBlocker b(m_fpFuelOnboardSpin);
        m_fpFuelOnboardSpin->setSuffix(m_activeProfile.is_pph ? " lbs" : " gal");
        m_fpFuelOnboardSpin->setValue(m_activeProfile.fuel_capacity);
    }
    if (m_cdVerticalSpeedSpin) {
        QSignalBlocker b(m_cdVerticalSpeedSpin);
        m_cdVerticalSpeedSpin->setValue(m_activeProfile.descent_rate_fpm);
    }

    onHighAltInputsChanged();
    onFuelPlanningInputsChanged();
    onClimbDescentInputsChanged();
}

QWidget* PocketPilot::createHighAltitudeTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    // Left Panel: Controls & Telemetry Cards
    QWidget *leftPanel = new QWidget();
    QVBoxLayout *vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 4, 0);
    vLeft->setSpacing(10);

    QGroupBox *inputGroup = new QGroupBox("High-Altitude Flight Parameters", leftPanel);
    QGridLayout *gInputs = new QGridLayout(inputGroup);
    gInputs->setSpacing(8);

    // Row 0: Altitude (SpinBox + Slider across cols 2..3)
    gInputs->addWidget(new QLabel("Flight Altitude (ft / FL):"), 0, 0);
    m_haAltSpin = new QDoubleSpinBox(inputGroup);
    m_haAltSpin->setRange(0.0, 60000.0);
    m_haAltSpin->setDecimals(0);
    m_haAltSpin->setSingleStep(500.0);
    m_haAltSpin->setValue(35000.0);
    m_haAltSpin->setSuffix(" ft");
    gInputs->addWidget(m_haAltSpin, 0, 1);

    m_haAltSlider = new QSlider(Qt::Horizontal, inputGroup);
    m_haAltSlider->setRange(0, 600);
    m_haAltSlider->setValue(350);
    gInputs->addWidget(m_haAltSlider, 0, 2, 1, 2);

    connect(m_haAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double val) {
        QSignalBlocker b(m_haAltSlider);
        m_haAltSlider->setValue(static_cast<int>(std::round(val / 100.0)));
        onHighAltInputsChanged();
    });
    connect(m_haAltSlider, &QSlider::valueChanged, [this](int val) {
        QSignalBlocker b(m_haAltSpin);
        m_haAltSpin->setValue(val * 100.0);
        onHighAltInputsChanged();
    });

    // Row 1: Speed Mode + Speed SpinBox
    gInputs->addWidget(new QLabel("Speed Input Mode:"), 1, 0);
    m_haSpeedModeCombo = new QComboBox(inputGroup);
    m_haSpeedModeCombo->addItem("Calibrated Airspeed (CAS)");
    m_haSpeedModeCombo->addItem("Mach Number (M)");
    m_haSpeedModeCombo->addItem("True Airspeed (TAS)");
    gInputs->addWidget(m_haSpeedModeCombo, 1, 1);

    m_haSpeedSpin = new QDoubleSpinBox(inputGroup);
    m_haSpeedSpin->setRange(30.0, 1800.0);
    m_haSpeedSpin->setDecimals(1);
    m_haSpeedSpin->setSingleStep(5.0);
    m_haSpeedSpin->setValue(280.0);
    m_haSpeedSpin->setSuffix(" kt");
    gInputs->addWidget(m_haSpeedSpin, 1, 2, 1, 2);

    // Seamless conversion when switching between CAS / Mach / TAS
    connect(m_haSpeedModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int newIdx) {
        if (newIdx == m_haCurrentSpeedMode) return;
        const double alt = m_haAltSpin->value();
        const double deltaIsa = m_haDeltaIsaSpin->value();
        const double recovery = m_haProbeRecoverySpin->value();
        const double oldVal = m_haSpeedSpin->value();

        AeroCore::HighAltitudeAirspeedState st;
        if (m_haCurrentSpeedMode == 0) st = AeroCore::CompressibilityModel::fromCAS(oldVal, alt, deltaIsa, recovery);
        else if (m_haCurrentSpeedMode == 1) st = AeroCore::CompressibilityModel::fromMach(oldVal, alt, deltaIsa, recovery);
        else st = AeroCore::CompressibilityModel::fromTAS(oldVal, alt, deltaIsa, recovery);

        m_haCurrentSpeedMode = newIdx;
        QSignalBlocker b(m_haSpeedSpin);
        if (newIdx == 1) {
            m_haSpeedSpin->setRange(0.05, 3.0);
            m_haSpeedSpin->setSingleStep(0.01);
            m_haSpeedSpin->setDecimals(3);
            m_haSpeedSpin->setSuffix(" M");
            m_haSpeedSpin->setValue(std::clamp(st.mach, 0.05, 3.0));
        } else {
            m_haSpeedSpin->setRange(30.0, 1800.0);
            m_haSpeedSpin->setSingleStep(5.0);
            m_haSpeedSpin->setDecimals(1);
            m_haSpeedSpin->setSuffix(" kt");
            m_haSpeedSpin->setValue(std::clamp(newIdx == 0 ? st.cas_kts : st.tas_kts, 30.0, 1800.0));
        }
        onHighAltInputsChanged();
    });
    connect(m_haSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onHighAltInputsChanged);

    // Row 2: Delta ISA and Probe Recovery (properly placed in cols 0..3 with zero overlap!)
    gInputs->addWidget(new QLabel("ISA Temp Deviation (ΔISA):"), 2, 0);
    m_haDeltaIsaSpin = new QDoubleSpinBox(inputGroup);
    m_haDeltaIsaSpin->setRange(-40.0, 40.0);
    m_haDeltaIsaSpin->setDecimals(1);
    m_haDeltaIsaSpin->setSingleStep(1.0);
    m_haDeltaIsaSpin->setValue(0.0);
    m_haDeltaIsaSpin->setSuffix(" °C");
    gInputs->addWidget(m_haDeltaIsaSpin, 2, 1);

    gInputs->addWidget(new QLabel("Probe Recovery (r):"), 2, 2);
    m_haProbeRecoverySpin = new QDoubleSpinBox(inputGroup);
    m_haProbeRecoverySpin->setRange(0.70, 1.00);
    m_haProbeRecoverySpin->setDecimals(2);
    m_haProbeRecoverySpin->setSingleStep(0.01);
    m_haProbeRecoverySpin->setValue(0.98);
    gInputs->addWidget(m_haProbeRecoverySpin, 2, 3);

    connect(m_haDeltaIsaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onHighAltInputsChanged);
    connect(m_haProbeRecoverySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onHighAltInputsChanged);

    vLeft->addWidget(inputGroup);

    // Telemetry Cards Grid (6 x 3 clean symmetric grid)
    QGroupBox *telemetryGroup = new QGroupBox("High-Altitude Telemetry & Compressibility", leftPanel);
    QGridLayout *gCards = new QGridLayout(telemetryGroup);
    gCards->setSpacing(6);

    m_haCasLabel = createTelemetryCard("CALIBRATED AIRSPEED (CAS)", "-- kt", "#66e0ff", gCards, 0, 0).value;
    m_haTasLabel = createTelemetryCard("TRUE AIRSPEED (TAS)", "-- kt", "#00d2ff", gCards, 0, 1).value;
    m_haEasLabel = createTelemetryCard("EQUIVALENT AIRSPEED (EAS)", "-- kt", "#00ffc8", gCards, 0, 2).value;

    m_haMachLabel = createTelemetryCard("MACH NUMBER (M)", "-- M", "#ffaa00", gCards, 1, 0).value;
    m_haSpeedOfSoundLabel = createTelemetryCard("SPEED OF SOUND (a)", "-- kt", "#d090ff", gCards, 1, 1).value;
    m_haCompErrorLabel = createTelemetryCard("COMP. DIVERGENCE / f", "-- kt", "#ff8080", gCards, 1, 2).value;

    m_haSatLabel = createTelemetryCard("STATIC AIR TEMP (SAT)", "-- °C", "#80c0ff", gCards, 2, 0).value;
    m_haTatLabel = createTelemetryCard("TOTAL AIR TEMP (TAT)", "-- °C", "#ff6080", gCards, 2, 1).value;
    m_haRamRiseLabel = createTelemetryCard("RAM TEMP RISE (ΔT)", "+-- °C", "#ffaa00", gCards, 2, 2).value;

    m_haPressureLabel = createTelemetryCard("AMBIENT PRESSURE (P)", "-- hPa", "#b0c4de", gCards, 3, 0).value;
    m_haDensityLabel = createTelemetryCard("DENSITY RATIO (σ)", "--", "#00ff9d", gCards, 3, 1).value;
    auto propCard = createTelemetryCard("TURBINE THRUST RATIO", "-- %", "#ffaa00", gCards, 3, 2);
    m_haThrustTitleLabel = propCard.title;
    m_haThrustRatioLabel = propCard.value;

    m_haDynPressLabel = createTelemetryCard("DYNAMIC PRESSURE (q)", "-- PSF", "#00d2ff", gCards, 4, 0).value;
    m_haImpactPressLabel = createTelemetryCard("IMPACT PRESSURE (qc)", "-- inHg", "#00ffc8", gCards, 4, 1).value;
    m_haCrossoverLabel = createTelemetryCard("CROSSOVER / COFFIN ALT", "--", "#b0c4de", gCards, 4, 2).value;

    m_haBuffetMarginLabel = createTelemetryCard("SPEED WINDOW MARGIN", "-- kt", "#00ff9d", gCards, 5, 0, 1, 2, true).value;
    m_haIcingStatusLabel = createTelemetryCard("IN-FLIGHT ICING RISK", "CLEAR", "#00ff9d", gCards, 5, 2, 1, 1, true).value;

    vLeft->addWidget(telemetryGroup);
    vLeft->addStretch();

    hLayout->addWidget(wrapInScrollArea(leftPanel), 1);

    // Right Panel: Interactive Visual Charts
    QWidget *rightPanel = new QWidget();
    QVBoxLayout *vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);
    vRight->setSpacing(10);

    m_atmoChart = new AtmosphereChartWidget(rightPanel);
    m_envelopeChart = new FlightEnvelopeWidget(rightPanel);

    vRight->addWidget(m_atmoChart, 1);
    vRight->addWidget(m_envelopeChart, 1);

    connect(m_atmoChart, &AtmosphereChartWidget::altitudeSelected, [this](double alt) {
        m_haAltSpin->setValue(alt);
    });

    connect(m_envelopeChart, &FlightEnvelopeWidget::pointSelected, [this](double alt, double cas, double tas) {
        {
            QSignalBlocker bAlt(m_haAltSpin), bSld(m_haAltSlider);
            m_haAltSpin->setValue(alt);
            m_haAltSlider->setValue(static_cast<int>(std::round(alt / 100.0)));
        }
        {
            QSignalBlocker bSpd(m_haSpeedSpin);
            if (m_haCurrentSpeedMode == 0) {
                m_haSpeedSpin->setValue(std::clamp(cas, m_haSpeedSpin->minimum(), m_haSpeedSpin->maximum()));
            } else if (m_haCurrentSpeedMode == 1) {
                const auto atmo = AeroCore::AtmosphereModel::calculate(alt, m_haDeltaIsaSpin->value());
                const double m = (atmo.speed_of_sound_kts > 0.0) ? (tas / atmo.speed_of_sound_kts) : 0.0;
                m_haSpeedSpin->setValue(std::clamp(m, m_haSpeedSpin->minimum(), m_haSpeedSpin->maximum()));
            } else {
                m_haSpeedSpin->setValue(std::clamp(tas, m_haSpeedSpin->minimum(), m_haSpeedSpin->maximum()));
            }
        }
        onHighAltInputsChanged();
    });

    hLayout->addWidget(rightPanel, 1);
    return tab;
}

void PocketPilot::onHighAltInputsChanged()
{
    if (!m_haAltSpin || !m_haSpeedSpin) return;

    const double alt = m_haAltSpin->value();
    const double deltaIsa = m_haDeltaIsaSpin->value();
    const double recovery = m_haProbeRecoverySpin->value();
    const double speedVal = m_haSpeedSpin->value();
    const int mode = m_haSpeedModeCombo->currentIndex();

    AeroCore::HighAltitudeAirspeedState state;
    if (mode == 0) {
        state = AeroCore::CompressibilityModel::fromCAS(speedVal, alt, deltaIsa, recovery);
    } else if (mode == 1) {
        state = AeroCore::CompressibilityModel::fromMach(speedVal, alt, deltaIsa, recovery);
    } else {
        state = AeroCore::CompressibilityModel::fromTAS(speedVal, alt, deltaIsa, recovery);
    }
    m_lastHaState = state;

    const AeroCore::AtmosphereState atmo = AeroCore::AtmosphereModel::calculate(alt, deltaIsa);

    m_haCasLabel->setText(QString("%1 KT").arg(state.cas_kts, 0, 'f', 1));
    m_haTasLabel->setText(QString("%1 KT").arg(state.tas_kts, 0, 'f', 1));
    m_haEasLabel->setText(QString("%1 KT").arg(state.eas_kts, 0, 'f', 1));
    m_haMachLabel->setText(QString("M %1%2").arg(state.mach, 0, 'f', 3).arg(state.supersonic ? " (SUPERSONIC)" : ""));

    m_haSatLabel->setText(QString("%1 °C (%2 °F)").arg(state.sat_c, 0, 'f', 1).arg(AeroCore::UnitConverter::cToF(state.sat_c), 0, 'f', 1));
    m_haTatLabel->setText(QString("%1 °C (%2 °F)").arg(state.tat_c, 0, 'f', 1).arg(AeroCore::UnitConverter::cToF(state.tat_c), 0, 'f', 1));
    m_haRamRiseLabel->setText(QString("%1 °C").arg(formatSigned(state.ram_rise_c, 1)));

    m_haPressureLabel->setText(QString("%1 hPa (%2 inHg)").arg(atmo.pressure_hpa, 0, 'f', 1).arg(atmo.pressure_inhg, 0, 'f', 2));
    m_haDensityLabel->setText(QString("%1 (ρ=%2)").arg(atmo.density_ratio_sigma, 0, 'f', 4).arg(atmo.density_kgm3, 0, 'f', 3));
    m_haSpeedOfSoundLabel->setText(QString("%1 KT").arg(state.speed_of_sound_kts, 0, 'f', 1));

    m_haDynPressLabel->setText(QString("%1 PSF (%2 Pa)").arg(state.dynamic_pressure_psf, 0, 'f', 1).arg(state.dynamic_pressure_pa, 0, 'f', 0));
    m_haImpactPressLabel->setText(QString("%1 inHg (%2 Pa)").arg(state.impact_pressure_inhg, 0, 'f', 2).arg(state.impact_pressure_pa, 0, 'f', 0));

    if (m_activeProfile.is_piston) {
        m_haThrustRatioLabel->setText(QString("%1 % BHP SL").arg(state.piston_power_ratio * 100.0, 0, 'f', 1));
    } else {
        m_haThrustRatioLabel->setText(QString("%1 % SL").arg(state.thrust_ratio * 100.0, 0, 'f', 1));
    }

    m_haCompErrorLabel->setText(QString("%1 KT (f=%2)")
        .arg(formatSigned(state.compressibility_error_kts, 1))
        .arg(state.compressibility_factor_fc, 0, 'f', 3));

    const AeroCore::AircraftOperatingState opState = AeroCore::FlightEnvelope::evaluateState(m_activeProfile, alt, state, deltaIsa);

    if (m_activeProfile.is_piston) {
        m_haCrossoverLabel->setText(QString("VNE %1 kt | Coffin FL%2")
            .arg(static_cast<int>(m_activeProfile.vmo_kts))
            .arg(static_cast<int>(std::round(opState.coffin_corner_alt_ft / 100.0))));
    } else {
        m_haCrossoverLabel->setText(QString("XOver FL%1 | Coffin FL%2")
            .arg(static_cast<int>(std::round(opState.crossover_alt_ft / 100.0)))
            .arg(static_cast<int>(std::round(opState.coffin_corner_alt_ft / 100.0))));
    }

    QString regimeTag = "NORMAL";
    QString marginColor = "#00ff9d";
    if (opState.is_in_stall) {
        regimeTag = "STALL";
        marginColor = "#ff3333";
    } else if (opState.is_overspeed) {
        regimeTag = "OVERSPEED";
        marginColor = "#ff3333";
    } else if (opState.is_above_coffin_corner) {
        regimeTag = "ABOVE COFFIN";
        marginColor = "#ff3333";
    } else if (opState.is_coffin_corner_warning) {
        regimeTag = "COFFIN WARN";
        marginColor = "#ffaa00";
    }

    m_haBuffetMarginLabel->setText(QString("%1 | Win: %2 KT (Low %3 | High %4)")
        .arg(regimeTag)
        .arg(static_cast<int>(std::round(opState.total_speed_window_kts)))
        .arg(formatSigned(opState.low_speed_margin_kts, 0))
        .arg(formatSigned(opState.high_speed_margin_kts, 0)));
    m_haBuffetMarginLabel->setStyleSheet(QString("color: %1; font-size: 12px; font-weight: bold;").arg(marginColor));

    if (state.icing_risk) {
        m_haIcingStatusLabel->setText("⚠ ICING BAND (-40≤SAT<0, TAT≤2°C)");
        m_haIcingStatusLabel->setStyleSheet("color: #ffaa00; font-size: 12px; font-weight: bold;");
    } else if (state.sat_c >= 0.0) {
        m_haIcingStatusLabel->setText("✓ CLEAR (SAT ≥ 0°C)");
        m_haIcingStatusLabel->setStyleSheet("color: #00ff9d; font-size: 12px; font-weight: bold;");
    } else if (state.sat_c < -40.0) {
        m_haIcingStatusLabel->setText("✓ CLEAR (SAT < -40°C)");
        m_haIcingStatusLabel->setStyleSheet("color: #00ff9d; font-size: 12px; font-weight: bold;");
    } else {
        m_haIcingStatusLabel->setText("✓ CLEAR (Ram Heat TAT > 2°C)");
        m_haIcingStatusLabel->setStyleSheet("color: #00ff9d; font-size: 12px; font-weight: bold;");
    }

    if (m_atmoChart) {
        m_atmoChart->setFlightState(alt, deltaIsa);
    }
    if (m_envelopeChart) {
        m_envelopeChart->setOperatingState(alt, state, deltaIsa);
    }
}

QWidget* PocketPilot::createWindNavTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget *leftPanel = new QWidget();
    QVBoxLayout *vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 6, 0);
    vLeft->setSpacing(10);

    // 1. Forward Wind Triangle Solver
    QGroupBox *fwdGroup = new QGroupBox("Forward Wind Triangle Solver (Heading && Ground Speed)", leftPanel);
    QGridLayout *gFwd = new QGridLayout(fwdGroup);
    gFwd->setContentsMargins(6, 6, 6, 6);
    gFwd->setHorizontalSpacing(8);
    gFwd->setVerticalSpacing(6);
    gFwd->setColumnStretch(1, 1);
    gFwd->setColumnStretch(3, 1);

    gFwd->addWidget(new QLabel("True Course (TC):"), 0, 0);
    m_wtCourseSpin = new QDoubleSpinBox(fwdGroup);
    m_wtCourseSpin->setRange(0, 359);
    m_wtCourseSpin->setDecimals(0);
    m_wtCourseSpin->setWrapping(true);
    m_wtCourseSpin->setValue(90);
    m_wtCourseSpin->setSuffix("°");
    gFwd->addWidget(m_wtCourseSpin, 0, 1);

    gFwd->addWidget(new QLabel("True Airspeed:"), 0, 2);
    m_wtTasSpin = new QDoubleSpinBox(fwdGroup);
    m_wtTasSpin->setRange(10, 1800);
    m_wtTasSpin->setDecimals(1);
    m_wtTasSpin->setValue(150);
    m_wtTasSpin->setSuffix(" kt");
    gFwd->addWidget(m_wtTasSpin, 0, 3);

    gFwd->addWidget(new QLabel("Wind Dir (FROM):"), 1, 0);
    m_wtWindDirSpin = new QDoubleSpinBox(fwdGroup);
    m_wtWindDirSpin->setRange(0, 359);
    m_wtWindDirSpin->setDecimals(0);
    m_wtWindDirSpin->setWrapping(true);
    m_wtWindDirSpin->setValue(45);
    m_wtWindDirSpin->setSuffix("°");
    gFwd->addWidget(m_wtWindDirSpin, 1, 1);

    gFwd->addWidget(new QLabel("Wind Speed:"), 1, 2);
    m_wtWindSpeedSpin = new QDoubleSpinBox(fwdGroup);
    m_wtWindSpeedSpin->setRange(0, 250);
    m_wtWindSpeedSpin->setDecimals(1);
    m_wtWindSpeedSpin->setValue(30);
    m_wtWindSpeedSpin->setSuffix(" kt");
    gFwd->addWidget(m_wtWindSpeedSpin, 1, 3);

    QLabel *magVarLbl = new QLabel("Mag Var (+E/-W):", fwdGroup);
    magVarLbl->setToolTip("Magnetic Variation: positive East (+E), negative West (-W)");
    gFwd->addWidget(magVarLbl, 2, 0);

    m_wtMagVarSpin = new QDoubleSpinBox(fwdGroup);
    m_wtMagVarSpin->setRange(-45.0, 45.0);
    m_wtMagVarSpin->setDecimals(1);
    m_wtMagVarSpin->setSingleStep(1.0);
    m_wtMagVarSpin->setValue(0.0);
    m_wtMagVarSpin->setSuffix("°");
    m_wtMagVarSpin->setToolTip("Magnetic Variation: positive East (+E), negative West (-W)");
    gFwd->addWidget(m_wtMagVarSpin, 2, 1);

    QPushButton *syncTasBtn = new QPushButton("⇄ Sync High-Alt TAS", fwdGroup);
    syncTasBtn->setToolTip("Sync TAS from High-Altitude & Aero tab");
    connect(syncTasBtn, &QPushButton::clicked, [this]() {
        if (m_wtTasSpin && m_lastHaState.tas_kts >= 10.0) {
            m_wtTasSpin->setValue(m_lastHaState.tas_kts);
        }
    });
    gFwd->addWidget(syncTasBtn, 2, 2, 1, 2);

    QHBoxLayout *devCtrlRow = new QHBoxLayout();
    devCtrlRow->setSpacing(8);
    m_wtUseDevCheck = new QCheckBox("Apply Compass Dev Card", fwdGroup);
    m_wtUseDevCheck->setChecked(true);
    devCtrlRow->addWidget(m_wtUseDevCheck);
    devCtrlRow->addStretch();

    QPushButton *viewDevBtn = new QPushButton("Deviation Card", fwdGroup);
    viewDevBtn->setToolTip("View Compass Deviation Card Table");
    connect(viewDevBtn, &QPushButton::clicked, this, &PocketPilot::onViewDeviationCard);
    devCtrlRow->addWidget(viewDevBtn);
    gFwd->addLayout(devCtrlRow, 3, 0, 1, 4);

    connect(m_wtCourseSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onWindTriangleInputsChanged);
    connect(m_wtTasSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onWindTriangleInputsChanged);
    connect(m_wtWindDirSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onWindTriangleInputsChanged);
    connect(m_wtWindSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onWindTriangleInputsChanged);
    connect(m_wtMagVarSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onWindTriangleInputsChanged);
    connect(m_wtUseDevCheck, &QCheckBox::toggled, this, &PocketPilot::onWindTriangleInputsChanged);

    // 4 x 2 Symmetric Forward Wind Results Grid
    QGridLayout *gResults = new QGridLayout();
    gResults->setSpacing(6);
    for (int c = 0; c < 4; ++c) {
        gResults->setColumnStretch(c, 1);
    }
    m_wtHdgLabel = createTelemetryCard("TRUE HDG (TH)", "--°", "#ff40a0", gResults, 0, 0, 1, 1, false, true).value;
    m_wtMagHdgLabel = createTelemetryCard("MAG HDG (MH)", "--°", "#ffaa00", gResults, 0, 1, 1, 1, false, true).value;
    m_wtDevLabel = createTelemetryCard("DEVIATION (DEV)", "--°", "#b0c4de", gResults, 0, 2, 1, 1, false, true).value;
    m_wtCompassHdgLabel = createTelemetryCard("COMPASS (CH)", "--°", "#00ffc8", gResults, 0, 3, 1, 1, false, true).value;

    m_wtGsLabel = createTelemetryCard("GROUND SPD (GS)", "-- kt", "#00d2ff", gResults, 1, 0, 1, 1, false, true).value;
    m_wtWcaLabel = createTelemetryCard("WIND CORR (WCA)", "--°", "#d090ff", gResults, 1, 1, 1, 1, false, true).value;
    m_wtXwLabel = createTelemetryCard("CROSSWIND", "-- kt", "#b0c4de", gResults, 1, 2, 1, 1, false, true).value;
    m_wtHwLabel = createTelemetryCard("HEAD / TAIL", "-- kt", "#ff8080", gResults, 1, 3, 1, 1, false, true).value;
    gFwd->addLayout(gResults, 4, 0, 1, 4);

    vLeft->addWidget(fwdGroup);

    // 2. Inverse Wind Solver
    QGroupBox *invGroup = new QGroupBox("Inverse Wind Vector Solver (Winds Aloft in Flight)", leftPanel);
    QGridLayout *gInv = new QGridLayout(invGroup);
    gInv->setContentsMargins(6, 6, 6, 6);
    gInv->setHorizontalSpacing(8);
    gInv->setVerticalSpacing(6);
    gInv->setColumnStretch(1, 1);
    gInv->setColumnStretch(3, 1);

    gInv->addWidget(new QLabel("True Course (TC):"), 0, 0);
    m_invCourseSpin = new QDoubleSpinBox(invGroup);
    m_invCourseSpin->setRange(0, 359);
    m_invCourseSpin->setDecimals(0);
    m_invCourseSpin->setWrapping(true);
    m_invCourseSpin->setValue(90);
    m_invCourseSpin->setSuffix("°");
    gInv->addWidget(m_invCourseSpin, 0, 1);

    gInv->addWidget(new QLabel("True Heading (TH):"), 0, 2);
    m_invHdgSpin = new QDoubleSpinBox(invGroup);
    m_invHdgSpin->setRange(0, 359);
    m_invHdgSpin->setDecimals(0);
    m_invHdgSpin->setWrapping(true);
    m_invHdgSpin->setValue(82);
    m_invHdgSpin->setSuffix("°");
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

    connect(m_invCourseSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onInverseWindInputsChanged);
    connect(m_invHdgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onInverseWindInputsChanged);
    connect(m_invTasSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onInverseWindInputsChanged);
    connect(m_invGsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onInverseWindInputsChanged);

    QGridLayout *gInvRes = new QGridLayout();
    gInvRes->setSpacing(6);
    for (int c = 0; c < 4; ++c) {
        gInvRes->setColumnStretch(c, 1);
    }
    m_invWindDirLabel = createTelemetryCard("WIND DIR (FROM)", "--°", "#ffaa00", gInvRes, 0, 0, 1, 1, false, true).value;
    m_invWindSpeedLabel = createTelemetryCard("WIND SPEED", "-- kt", "#00d2ff", gInvRes, 0, 1, 1, 1, false, true).value;
    m_invWindXwLabel = createTelemetryCard("CROSSWIND", "-- kt", "#b0c4de", gInvRes, 0, 2, 1, 1, false, true).value;
    m_invWindHwLabel = createTelemetryCard("HEAD / TAIL", "-- kt", "#ff8080", gInvRes, 0, 3, 1, 1, false, true).value;
    gInv->addLayout(gInvRes, 2, 0, 1, 4);

    vLeft->addWidget(invGroup);

    // 3. 1-in-60 Off-Course Correction Calculator
    QGroupBox *ocGroup = new QGroupBox("1-in-60 Off-Course Correction (Dead Reckoning)", leftPanel);
    QGridLayout *gOc = new QGridLayout(ocGroup);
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
    m_ocCurHdgSpin = new QDoubleSpinBox(ocGroup);
    m_ocCurHdgSpin->setRange(0.0, 359.0);
    m_ocCurHdgSpin->setDecimals(0);
    m_ocCurHdgSpin->setWrapping(true);
    m_ocCurHdgSpin->setValue(90.0);
    m_ocCurHdgSpin->setSuffix("°");
    gOc->addWidget(m_ocCurHdgSpin, 1, 3);

    gOc->addWidget(new QLabel("Track Position:"), 2, 0);
    m_ocSideCombo = new QComboBox(ocGroup);
    m_ocSideCombo->addItem("Right of Course (Turn Left)", true);
    m_ocSideCombo->addItem("Left of Course (Turn Right)", false);
    gOc->addWidget(m_ocSideCombo, 2, 1, 1, 3);

    connect(m_ocDistFlownSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onOffCourseInputsChanged);
    connect(m_ocDistOffSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onOffCourseInputsChanged);
    connect(m_ocDistRemSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onOffCourseInputsChanged);
    connect(m_ocCurHdgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onOffCourseInputsChanged);
    connect(m_ocSideCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PocketPilot::onOffCourseInputsChanged);

    QGridLayout *gOcRes = new QGridLayout();
    gOcRes->setSpacing(6);
    for (int c = 0; c < 4; ++c) {
        gOcRes->setColumnStretch(c, 1);
    }
    m_ocTeLabel = createTelemetryCard("TRACK ERR (TE)", "--°", "#ffaa00", gOcRes, 0, 0, 1, 1, false, true).value;
    m_ocCaLabel = createTelemetryCard("CLOSING (CA)", "--°", "#d090ff", gOcRes, 0, 1, 1, 1, false, true).value;
    m_ocTotalCorrLabel = createTelemetryCard("TOTAL CORR", "--°", "#00d2ff", gOcRes, 0, 2, 1, 1, false, true).value;
    m_ocNewHdgLabel = createTelemetryCard("STEER TO FIX", "--°", "#00ff9d", gOcRes, 0, 3, 1, 1, false, true).value;
    gOc->addLayout(gOcRes, 3, 0, 1, 4);

    vLeft->addWidget(ocGroup);
    vLeft->addStretch();

    QScrollArea *leftScroll = wrapInScrollArea(leftPanel, true);
    leftScroll->setMinimumWidth(470);
    hLayout->addWidget(leftScroll, 11);

    // Right: Interactive Vector Display
    m_windWidget = new WindTriangleWidget(tab);
    hLayout->addWidget(m_windWidget, 10);

    connect(m_windWidget, &WindTriangleWidget::courseChanged, [this](double c) {
        {
            QSignalBlocker b(m_wtCourseSpin);
            m_wtCourseSpin->setValue(AeroCore::NavigationCore::normalizeHeading(std::round(c)));
        }
        onWindTriangleInputsChanged();
    });
    connect(m_windWidget, &WindTriangleWidget::windDirChanged, [this](double w) {
        {
            QSignalBlocker b(m_wtWindDirSpin);
            m_wtWindDirSpin->setValue(AeroCore::NavigationCore::normalizeHeading(std::round(w)));
        }
        onWindTriangleInputsChanged();
    });

    return tab;
}

void PocketPilot::onWindTriangleInputsChanged()
{
    if (!m_wtCourseSpin || !m_windWidget) return;

    const double tc = m_wtCourseSpin->value();
    const double tas = m_wtTasSpin->value();
    const double wdir = m_wtWindDirSpin->value();
    const double wspd = m_wtWindSpeedSpin->value();
    const double magVar = m_wtMagVarSpin ? m_wtMagVarSpin->value() : 0.0;
    const auto devCard = (m_wtUseDevCheck && !m_wtUseDevCheck->isChecked())
        ? AeroCore::NavigationCore::getZeroDeviationCard()
        : std::vector<AeroCore::CompassDeviationEntry>{};

    const auto res = AeroCore::NavigationCore::solveWindTriangle(tc, tas, wdir, wspd, magVar, devCard);

    if (res.valid) {
        m_wtHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.true_heading_deg)));
        m_wtMagHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.magnetic_heading_deg)));
        m_wtDevLabel->setText(QString("%1°%2")
            .arg(formatSigned(res.compass_deviation_deg, 1))
            .arg((m_wtUseDevCheck && !m_wtUseDevCheck->isChecked()) ? " (OFF)" : ""));
        m_wtCompassHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.compass_heading_deg)));
        m_wtGsLabel->setText(QString("%1 KT").arg(res.ground_speed_kts, 0, 'f', 1));
        m_wtWcaLabel->setText(QString("%1°").arg(formatSigned(res.wind_correction_angle_deg, 1)));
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

    // Wind components remain physically valid even when course cannot be held
    m_wtXwLabel->setText(QString("%1 %2 KT").arg(res.crosswind_kts >= 0.0 ? "R" : "L").arg(std::abs(res.crosswind_kts), 0, 'f', 1));
    m_wtHwLabel->setText(QString("%1 %2 KT").arg(res.headwind_kts >= 0.0 ? "HW" : "TW").arg(std::abs(res.headwind_kts), 0, 'f', 1));

    m_windWidget->setResult(res);
}

void PocketPilot::onInverseWindInputsChanged()
{
    if (!m_invCourseSpin || !m_invWindDirLabel) return;

    const double tc = m_invCourseSpin->value();
    const double th = m_invHdgSpin->value();
    const double tas = m_invTasSpin->value();
    const double gs = m_invGsSpin->value();

    const auto res = AeroCore::NavigationCore::solveInverseWind(tc, th, tas, gs);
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

void PocketPilot::onOffCourseInputsChanged()
{
    if (!m_ocDistFlownSpin || !m_ocNewHdgLabel) return;

    const double distFlown = m_ocDistFlownSpin->value();
    const double distOff = m_ocDistOffSpin->value();
    const double distRem = m_ocDistRemSpin->value();
    const double curHdg = m_ocCurHdgSpin->value();
    const bool isRight = m_ocSideCombo->currentData().toBool();

    const auto res = AeroCore::NavigationCore::calculate1in60Rule(distFlown, distOff, distRem, curHdg, isRight);
    if (res.valid) {
        const QString dirPrefix = isRight ? "L " : "R ";
        m_ocTeLabel->setText(QString("%1°").arg(res.track_error_angle_deg, 0, 'f', 1));
        m_ocCaLabel->setText(QString("%1°").arg(res.closing_angle_deg, 0, 'f', 1));
        m_ocTotalCorrLabel->setText(QString("%1%2°").arg(dirPrefix).arg(res.total_heading_correction_deg, 0, 'f', 1));
        m_ocNewHdgLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.corrected_heading_deg)));

        if (distOff / distFlown > 0.25) {
            m_ocTotalCorrLabel->setStyleSheet("color: #ffaa00; font-size: 14px; font-weight: bold;");
            m_ocTotalCorrLabel->setToolTip("Off-course ratio > 25%: small-angle 1-in-60 approximation loses accuracy");
        } else {
            m_ocTotalCorrLabel->setStyleSheet("color: #00d2ff; font-size: 14px; font-weight: bold;");
            m_ocTotalCorrLabel->setToolTip(QString());
        }
    }
}

void PocketPilot::onViewDeviationCard()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Compass Deviation Card (TVMDC)");
    dlg.setWindowIcon(windowIcon());
    dlg.setMinimumWidth(520);

    QVBoxLayout *root = new QVBoxLayout(&dlg);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    // Header Card
    QFrame *headerCard = new QFrame(&dlg);
    headerCard->setObjectName("devHeaderCard");
    headerCard->setStyleSheet(
        "#devHeaderCard { background-color: #181f2b; border: 1px solid #283344; border-radius: 8px; }");
    QHBoxLayout *headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(12, 10, 12, 10);
    headerLayout->setSpacing(10);

    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    QLabel *titleLbl = new QLabel("COMPASS DEVIATION CARD (TVMDC)", headerCard);
    titleLbl->setStyleSheet("color: #00d2ff; font-size: 14px; font-weight: bold; letter-spacing: 0.8px;");
    QLabel *subLbl = new QLabel("Compass Heading (CH) = Magnetic Heading (MH) + Deviation", headerCard);
    subLbl->setStyleSheet("color: #8fa0b5; font-size: 12px;");
    titleCol->addWidget(titleLbl);
    titleCol->addWidget(subLbl);
    headerLayout->addLayout(titleCol, 1);

    const bool devEnabled = !m_wtUseDevCheck || m_wtUseDevCheck->isChecked();
    QLabel *statusPill = new QLabel(devEnabled ? "● ACTIVE" : "○ BYPASSED", headerCard);
    statusPill->setStyleSheet(devEnabled
        ? "background-color: #102420; color: #00ff9d; border: 1px solid #00ff9d; border-radius: 4px; padding: 4px 10px; font-size: 11px; font-weight: bold;"
        : "background-color: #241d10; color: #ffaa00; border: 1px solid #ffaa00; border-radius: 4px; padding: 4px 10px; font-size: 11px; font-weight: bold;");
    headerLayout->addWidget(statusPill);
    root->addWidget(headerCard);

    // Live Active Solution Bar
    QFrame *solutionCard = new QFrame(&dlg);
    solutionCard->setObjectName("devSolutionCard");
    solutionCard->setStyleSheet(
        "#devSolutionCard { background-color: #10141c; border: 1px solid #253040; border-radius: 6px; }");
    QHBoxLayout *solLayout = new QHBoxLayout(solutionCard);
    solLayout->setContentsMargins(12, 8, 12, 8);
    solLayout->setSpacing(8);

    const double tc = m_wtCourseSpin ? m_wtCourseSpin->value() : 90.0;
    const double tas = m_wtTasSpin ? m_wtTasSpin->value() : 150.0;
    const double wdir = m_wtWindDirSpin ? m_wtWindDirSpin->value() : 45.0;
    const double wspd = m_wtWindSpeedSpin ? m_wtWindSpeedSpin->value() : 30.0;
    const double magVar = m_wtMagVarSpin ? m_wtMagVarSpin->value() : 0.0;
    const auto activeCard = devEnabled
        ? std::vector<AeroCore::CompassDeviationEntry>{}
        : AeroCore::NavigationCore::getZeroDeviationCard();
    const auto res = AeroCore::NavigationCore::solveWindTriangle(tc, tas, wdir, wspd, magVar, activeCard);

    if (res.valid) {
        QLabel *solPrefix = new QLabel("CURRENT SOLUTION:", solutionCard);
        solPrefix->setStyleSheet("color: #7d90a8; font-size: 11px; font-weight: bold;");
        solLayout->addWidget(solPrefix);

        QLabel *mhLbl = new QLabel(QString("MH %1")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.magnetic_heading_deg))), solutionCard);
        mhLbl->setStyleSheet("color: #ffaa00; font-size: 13px; font-weight: bold;");
        solLayout->addWidget(mhLbl);

        QLabel *arrow1 = new QLabel("→", solutionCard);
        arrow1->setStyleSheet("color: #7d90a8; font-weight: bold;");
        solLayout->addWidget(arrow1);

        QLabel *devLbl = new QLabel(QString("DEV %1°%2")
            .arg(formatSigned(res.compass_deviation_deg, 1))
            .arg(devEnabled ? "" : " (OFF)"), solutionCard);
        devLbl->setStyleSheet("color: #b0c4de; font-size: 13px; font-weight: bold;");
        solLayout->addWidget(devLbl);

        QLabel *arrow2 = new QLabel("→", solutionCard);
        arrow2->setStyleSheet("color: #7d90a8; font-weight: bold;");
        solLayout->addWidget(arrow2);

        QLabel *chLbl = new QLabel(QString("STEER CH %1")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(res.compass_heading_deg))), solutionCard);
        chLbl->setStyleSheet("color: #00ffc8; font-size: 13px; font-weight: bold;");
        solLayout->addWidget(chLbl);
        solLayout->addStretch();
    } else {
        QLabel *errLbl = new QLabel("CURRENT SOLUTION: Wind exceeds TAS (unable to hold course)", solutionCard);
        errLbl->setStyleSheet("color: #ff8080; font-size: 12px; font-weight: bold;");
        solLayout->addWidget(errLbl);
    }
    root->addWidget(solutionCard);

    // Side-by-side 2-half cockpit deviation card
    const auto card = AeroCore::NavigationCore::getDefaultDeviationCard();
    const size_t half = (card.size() + 1) / 2;

    QHBoxLayout *tablesRow = new QHBoxLayout();
    tablesRow->setSpacing(10);

    auto buildHalfCard = [&dlg](const std::vector<AeroCore::CompassDeviationEntry>& entries, size_t startIdx, size_t endIdx) {
        QFrame *panelFrame = new QFrame(&dlg);
        panelFrame->setObjectName("devTableFrame");
        panelFrame->setStyleSheet(
            "#devTableFrame { background-color: #181f2b; border: 1px solid #283344; border-radius: 8px; }");

        QGridLayout *grid = new QGridLayout(panelFrame);
        grid->setContentsMargins(1, 1, 1, 1);
        grid->setSpacing(0);
        for (int c = 0; c < 3; ++c) {
            grid->setColumnStretch(c, 1);
        }

        const QString headers[3] = {"FOR (MH)", "STEER (CH)", "DEV"};
        for (int c = 0; c < 3; ++c) {
            QLabel *h = new QLabel(headers[c], panelFrame);
            h->setAlignment(Qt::AlignCenter);
            QString radiusCss;
            if (c == 0) radiusCss = "border-top-left-radius: 7px;";
            else if (c == 2) radiusCss = "border-top-right-radius: 7px;";
            h->setStyleSheet(QString(
                "background-color: #1c2432; color: #7d90a8; font-size: 11px; font-weight: bold; "
                "padding: 6px 8px; border-bottom: 1px solid #283344; %1").arg(radiusCss));
            grid->addWidget(h, 0, c);
        }

        for (size_t idx = startIdx; idx < endIdx; ++idx) {
            const auto& e = entries[idx];
            const int row = static_cast<int>(idx - startIdx) + 1;
            const bool isLast = (idx + 1 == endIdx);
            const QString rowBg = ((idx - startIdx) % 2 == 0) ? "#10141c" : "#151b26";
            const QString bottomBorder = isLast ? "" : "border-bottom: 1px solid #1f2836;";

            const int forDeg = static_cast<int>(std::round(e.for_magnetic_deg));
            const int steerDeg = static_cast<int>(std::round(e.steer_compass_deg));

            QString forText;
            QString forColor = "#dce4f0";
            if (forDeg == 0) { forText = "N 000°"; forColor = "#00d2ff"; }
            else if (forDeg == 90) { forText = "E 090°"; forColor = "#00d2ff"; }
            else if (forDeg == 180) { forText = "S 180°"; forColor = "#00d2ff"; }
            else if (forDeg == 270) { forText = "W 270°"; forColor = "#00d2ff"; }
            else { forText = QString("%1°").arg(forDeg, 3, 10, QChar('0')); }

            const QString steerText = QString("%1°").arg(steerDeg, 3, 10, QChar('0'));
            const QString devText = QString("%1°").arg(formatSigned(e.deviation_deg, 1));
            const QString devColor = (e.deviation_deg > 0.0) ? "#ffaa00"
                : ((e.deviation_deg < 0.0) ? "#66e0ff" : "#b0c4de");

            const QString cellTexts[3] = {forText, steerText, devText};
            const QString cellColors[3] = {forColor, "#00ffc8", devColor};

            for (int c = 0; c < 3; ++c) {
                QLabel *cell = new QLabel(cellTexts[c], panelFrame);
                cell->setAlignment(Qt::AlignCenter);
                QString cornerCss;
                if (isLast && c == 0) cornerCss = "border-bottom-left-radius: 7px;";
                else if (isLast && c == 2) cornerCss = "border-bottom-right-radius: 7px;";

                cell->setStyleSheet(QString(
                    "background-color: %1; color: %2; font-family: 'Consolas', 'Courier New', monospace; "
                    "font-size: 13px; font-weight: bold; padding: 6px 8px; %3 %4")
                    .arg(rowBg, cellColors[c], bottomBorder, cornerCss));
                grid->addWidget(cell, row, c);
            }
        }

        return panelFrame;
    };

    tablesRow->addWidget(buildHalfCard(card, 0, half), 1);
    tablesRow->addWidget(buildHalfCard(card, half, card.size()), 1);
    root->addLayout(tablesRow);

    // Footer row
    QHBoxLayout *footerRow = new QHBoxLayout();
    footerRow->setSpacing(10);
    QLabel *noteLbl = new QLabel("Linearly interpolated across 30° points (wraps 330° ↔ 000°).", &dlg);
    noteLbl->setStyleSheet("color: #7d90a8; font-size: 11px;");
    footerRow->addWidget(noteLbl);
    footerRow->addStretch();

    QPushButton *closeBtn = new QPushButton("Close", &dlg);
    closeBtn->setDefault(true);
    closeBtn->setMinimumWidth(90);
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    footerRow->addWidget(closeBtn);
    root->addLayout(footerRow);

    dlg.adjustSize();
    dlg.exec();
}

QWidget* PocketPilot::createAltimetryTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget *leftPanel = new QWidget();
    QVBoxLayout *vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 0, 0);

    QGroupBox *inGroup = new QGroupBox("Altimeter & Environmental Inputs", leftPanel);
    QGridLayout *gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Indicated Field / Flight Altitude:"), 0, 0);
    m_altIndAltSpin = new QDoubleSpinBox(inGroup);
    m_altIndAltSpin->setRange(-1500.0, 60000.0);
    m_altIndAltSpin->setDecimals(0);
    m_altIndAltSpin->setSingleStep(500.0);
    m_altIndAltSpin->setValue(5000.0);
    m_altIndAltSpin->setSuffix(" ft");
    gIn->addWidget(m_altIndAltSpin, 0, 1);

    gIn->addWidget(new QLabel("Altimeter Setting (inHg):"), 1, 0);
    m_altSettingInHgSpin = new QDoubleSpinBox(inGroup);
    m_altSettingInHgSpin->setRange(25.0, 32.0);
    m_altSettingInHgSpin->setSingleStep(0.01);
    m_altSettingInHgSpin->setDecimals(2);
    m_altSettingInHgSpin->setValue(29.92);
    m_altSettingInHgSpin->setSuffix(" inHg");
    gIn->addWidget(m_altSettingInHgSpin, 1, 1);

    gIn->addWidget(new QLabel("Altimeter Setting (QNH hPa):"), 2, 0);
    m_altSettingHpaSpin = new QDoubleSpinBox(inGroup);
    m_altSettingHpaSpin->setRange(850.0, 1080.0);
    m_altSettingHpaSpin->setSingleStep(0.25);
    m_altSettingHpaSpin->setDecimals(2);
    m_altSettingHpaSpin->setValue(1013.25);
    m_altSettingHpaSpin->setSuffix(" hPa");
    gIn->addWidget(m_altSettingHpaSpin, 2, 1);

    connect(m_altSettingInHgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double val) {
        m_altPressurePa = val * AeroCore::PA_PER_INHG;
        {
            QSignalBlocker b(m_altSettingHpaSpin);
            m_altSettingHpaSpin->setValue(AeroCore::UnitConverter::inHgToHpa(val));
        }
        onAltimetryInputsChanged();
    });
    connect(m_altSettingHpaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double val) {
        m_altPressurePa = val * 100.0;
        {
            QSignalBlocker b(m_altSettingInHgSpin);
            m_altSettingInHgSpin->setValue(AeroCore::UnitConverter::hpaToInHg(val));
        }
        onAltimetryInputsChanged();
    });

    gIn->addWidget(new QLabel("Outside Air Temperature (OAT):"), 3, 0);
    m_altOatSpin = new QDoubleSpinBox(inGroup);
    m_altOatSpin->setRange(-70.0, 60.0);
    m_altOatSpin->setDecimals(1);
    m_altOatSpin->setValue(25.0);
    m_altOatSpin->setSuffix(" °C");
    gIn->addWidget(m_altOatSpin, 3, 1);

    connect(m_altIndAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onAltimetryInputsChanged);
    connect(m_altOatSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onAltimetryInputsChanged);

    vLeft->addWidget(inGroup);

    QGroupBox *resGroup = new QGroupBox("Calculated Altimetry & Atmospheric Density", leftPanel);
    QGridLayout *gRes = new QGridLayout(resGroup);
    gRes->setSpacing(6);

    m_altPaLabel = createTelemetryCard("PRESSURE ALTITUDE (PA)", "-- ft", "#00d2ff", gRes, 0, 0).value;
    m_altDaLabel = createTelemetryCard("DENSITY ALTITUDE (DA)", "-- ft", "#ffaa00", gRes, 0, 1).value;
    m_altTrueAltLabel = createTelemetryCard("EST. TRUE ALTITUDE (MSL)", "-- ft", "#00ff9d", gRes, 1, 0).value;
    m_altIsaDevLabel = createTelemetryCard("ISA DEV (ΔISA)", "-- °C", "#00ffc8", gRes, 1, 1).value;
    m_altStdTempLabel = createTelemetryCard("STANDARD TEMP AT PA", "-- °C", "#b0c4de", gRes, 2, 0).value;
    m_altDensityRatioLabel = createTelemetryCard("DENSITY RATIO (σ)", "--", "#d090ff", gRes, 2, 1).value;

    vLeft->addWidget(resGroup);
    vLeft->addStretch();

    hLayout->addWidget(leftPanel, 1);

    QTextEdit *infoBox = new QTextEdit(tab);
    infoBox->setReadOnly(true);
    infoBox->setHtml(R"(
        <h3 style='color: #00d2ff;'>Altimetry & Density Altitude Guide</h3>
        <p><b>Pressure Altitude (PA):</b> Height in the ISA standard atmosphere corresponding to local barometric pressure. Found from indicated altitude and Kollsman altimeter setting (29.92 inHg / 1013.25 hPa standard).</p>
        <p><b>Density Altitude (DA):</b> Pressure altitude corrected for non-standard temperature across all ISA atmospheric layers. Direct measure of aircraft wing lift, propeller efficiency, and engine performance.</p>
        <p><b>True Altitude (Temp-Corrected):</b> Approximate geometric height above sea level corrected for non-standard air column temperature: <i>"High to Low, Look Out Below"</i> when flying into colder air.</p>
        <hr style='border: 1px solid #283344;'/>
        <h4 style='color: #00ffc8;'>Standard Atmospheric Reference (ISA Sea Level)</h4>
        <ul>
            <li>Standard Temperature: <b>15.0°C (59.0°F)</b></li>
            <li>Standard Pressure: <b>29.921 inHg (1013.25 hPa)</b></li>
            <li>Troposphere Lapse Rate: <b>-1.98°C per 1,000 ft (-6.5°C/km)</b></li>
            <li>Tropopause Altitude: <b>36,089 ft (-56.5°C isothermal to 65,617 ft)</b></li>
        </ul>
        <p style='color: #ffaa00;'><b>Hot & High Caution:</b> High temperature and low barometric pressure raise Density Altitude, extending takeoff roll and degrading climb rate.</p>
    )");
    hLayout->addWidget(infoBox, 1);

    return tab;
}

void PocketPilot::onAltimetryInputsChanged()
{
    if (!m_altIndAltSpin || !m_altPaLabel) return;

    const double indAlt = m_altIndAltSpin->value();
    const double qnhHpa = m_altPressurePa / 100.0;
    const double oat = m_altOatSpin->value();

    const double pa = AeroCore::AtmosphereModel::calculatePressureAltitudeQNH(indAlt, qnhHpa);
    const double da = AeroCore::AtmosphereModel::calculateDensityAltitude(pa, oat);
    const double trueAlt = AeroCore::AtmosphereModel::calculateTrueAltitude(indAlt, pa, oat, 0.0);
    const double stdTemp = AeroCore::AtmosphereModel::isaTemperatureC(pa);
    const double deltaIsa = oat - stdTemp;
    const AeroCore::AtmosphereState atmo = AeroCore::AtmosphereModel::calculate(pa, deltaIsa);

    m_altPaLabel->setText(QString("%1 FT").arg(static_cast<int>(std::round(pa))));
    m_altDaLabel->setText(QString("%1 FT").arg(static_cast<int>(std::round(da))));
    if (da - pa > 3000.0) {
        m_altDaLabel->setStyleSheet("color: #ff5555; font-size: 15px; font-weight: bold;");
    } else if (da - pa > 1500.0) {
        m_altDaLabel->setStyleSheet("color: #ffaa00; font-size: 15px; font-weight: bold;");
    } else {
        m_altDaLabel->setStyleSheet("color: #00ffc8; font-size: 15px; font-weight: bold;");
    }

    const double trueDiff = trueAlt - indAlt;
    m_altTrueAltLabel->setText(QString("%1 FT (%2 ft)").arg(static_cast<int>(std::round(trueAlt))).arg(formatSigned(trueDiff, 0)));
    if (trueDiff < -100.0) {
        m_altTrueAltLabel->setStyleSheet("color: #ffaa00; font-size: 14px; font-weight: bold;");
    } else {
        m_altTrueAltLabel->setStyleSheet("color: #00ff9d; font-size: 14px; font-weight: bold;");
    }

    m_altIsaDevLabel->setText(QString("ISA %1 °C").arg(formatSigned(deltaIsa, 1)));
    m_altStdTempLabel->setText(QString("%1 °C (%2 °F)").arg(stdTemp, 0, 'f', 1).arg(AeroCore::UnitConverter::cToF(stdTemp), 0, 'f', 1));
    m_altDensityRatioLabel->setText(QString("%1 (ρ=%2 kg/m³)").arg(atmo.density_ratio_sigma, 0, 'f', 4).arg(atmo.density_kgm3, 0, 'f', 3));
}

QWidget* PocketPilot::createAirspeedLabTab()
{
    QWidget *tab = new QWidget();
    QVBoxLayout *vLayout = new QVBoxLayout(tab);
    vLayout->setContentsMargins(10, 10, 10, 10);
    vLayout->setSpacing(10);

    QGroupBox *inGroup = new QGroupBox("Airspeed Calibration & Compressibility Analyzer", tab);
    QGridLayout *gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Calibrated Airspeed (CAS):"), 0, 0);
    m_asIasSpin = new QDoubleSpinBox(inGroup);
    m_asIasSpin->setRange(30.0, 1200.0);
    m_asIasSpin->setDecimals(1);
    m_asIasSpin->setValue(280.0);
    m_asIasSpin->setSuffix(" kt");
    gIn->addWidget(m_asIasSpin, 0, 1);

    gIn->addWidget(new QLabel("Pressure Altitude:"), 0, 2);
    m_asAltSpin = new QDoubleSpinBox(inGroup);
    m_asAltSpin->setRange(0.0, 60000.0);
    m_asAltSpin->setDecimals(0);
    m_asAltSpin->setSingleStep(1000.0);
    m_asAltSpin->setValue(35000.0);
    m_asAltSpin->setSuffix(" ft");
    gIn->addWidget(m_asAltSpin, 0, 3);

    gIn->addWidget(new QLabel("Outside Air Temperature (OAT):"), 1, 0);
    m_asOatSpin = new QDoubleSpinBox(inGroup);
    m_asOatSpin->setRange(-90.0, 60.0);
    m_asOatSpin->setDecimals(1);
    m_asOatSpin->setValue(-54.3);
    m_asOatSpin->setSuffix(" °C");
    gIn->addWidget(m_asOatSpin, 1, 1);

    QPushButton *setIsaBtn = new QPushButton("Set ISA Std OAT", inGroup);
    connect(setIsaBtn, &QPushButton::clicked, [this]() {
        if (m_asOatSpin && m_asAltSpin) {
            m_asOatSpin->setValue(AeroCore::AtmosphereModel::isaTemperatureC(m_asAltSpin->value()));
        }
    });
    gIn->addWidget(setIsaBtn, 1, 2, 1, 2);

    connect(m_asIasSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onAirspeedLabInputsChanged);
    connect(m_asAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onAirspeedLabInputsChanged);
    connect(m_asOatSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onAirspeedLabInputsChanged);

    vLayout->addWidget(inGroup);

    QGroupBox *cardGroup = new QGroupBox("Airspeed Hierarchy & Aerodynamic Quantities", tab);
    QGridLayout *gCards = new QGridLayout(cardGroup);
    gCards->setSpacing(6);

    m_asCasLabel = createTelemetryCard("1. CALIBRATED AIRSPEED (CAS)", "-- kt", "#00d2ff", gCards, 0, 0).value;
    m_asEasLabel = createTelemetryCard("2. EQUIVALENT AIRSPEED (EAS)", "-- kt", "#00ffc8", gCards, 0, 1).value;
    m_asTasLabel = createTelemetryCard("3. TRUE AIRSPEED (TAS)", "-- kt", "#ffaa00", gCards, 0, 2).value;

    m_asMachLabel = createTelemetryCard("4. MACH NUMBER (M)", "-- M", "#ff40a0", gCards, 1, 0).value;
    m_asDynPressLabel = createTelemetryCard("DYNAMIC PRESSURE (q)", "-- PSF", "#b0c4de", gCards, 1, 1).value;
    m_asCompCorrLabel = createTelemetryCard("COMPRESSIBILITY ERROR", "-- kt", "#ff8080", gCards, 1, 2).value;

    m_asIsaDevLabel = createTelemetryCard("ISA TEMP DEV (ΔISA)", "-- °C", "#80c0ff", gCards, 2, 0).value;
    m_asTatLabel = createTelemetryCard("TOTAL AIR TEMP (TAT / ΔT)", "-- °C", "#ff6080", gCards, 2, 1).value;
    m_asFcLabel = createTelemetryCard("COMP. FACTOR (EAS / CAS)", "--", "#00ff9d", gCards, 2, 2).value;

    vLayout->addWidget(cardGroup);

    QTextEdit *explText = new QTextEdit(tab);
    explText->setReadOnly(true);
    explText->setHtml(R"(
        <h3 style='color: #00d2ff;'>Airspeed Hierarchy in Compressible &amp; Supersonic Flight</h3>
        <p><b>Indicated (IAS) → Calibrated (CAS):</b> Corrected for pitot-static installation and instrument position errors.</p>
        <p><b>Calibrated (CAS) → Equivalent (EAS):</b> Corrected for adiabatic air compressibility via subsonic isentropic flow (M ≤ 1.0) or the <b>Rayleigh Pitot normal-shock</b> equation (M &gt; 1.0). Dynamic compression makes CAS read higher than EAS at altitude (<i>f</i> = EAS / CAS ≤ 1.0).</p>
        <p><b>Equivalent (EAS) → True (TAS):</b> Corrected for ambient air density ratio <b>σ = ρ / ρ<sub>0</sub></b>: <b>TAS = EAS / √σ</b>.</p>
        <p><b>Mach Number (M):</b> Ratio of true airspeed to local speed of sound: <b>M = TAS / a(T)</b>, where <b>a(T) = √(γ · R · T)</b>.</p>
    )");
    vLayout->addWidget(explText);

    return tab;
}

void PocketPilot::onAirspeedLabInputsChanged()
{
    if (!m_asIasSpin || !m_asTasLabel) return;

    const double cas = m_asIasSpin->value();
    const double alt = m_asAltSpin->value();
    const double oat = m_asOatSpin->value();
    const double stdTemp = AeroCore::AtmosphereModel::isaTemperatureC(alt);
    const double deltaIsa = oat - stdTemp;

    const auto state = AeroCore::CompressibilityModel::fromCAS(cas, alt, deltaIsa);

    m_asCasLabel->setText(QString("%1 KT").arg(state.cas_kts, 0, 'f', 1));
    m_asEasLabel->setText(QString("%1 KT (%2)").arg(state.eas_kts, 0, 'f', 1).arg(formatSigned(state.eas_minus_cas_kts, 1)));
    m_asTasLabel->setText(QString("%1 KT").arg(state.tas_kts, 0, 'f', 1));
    m_asMachLabel->setText(QString("M %1%2").arg(state.mach, 0, 'f', 3).arg(state.supersonic ? " (SUP)" : ""));
    m_asDynPressLabel->setText(QString("%1 PSF (%2 Pa)").arg(state.dynamic_pressure_psf, 0, 'f', 1).arg(state.dynamic_pressure_pa, 0, 'f', 0));
    m_asCompCorrLabel->setText(QString("%1 KT vs Incomp").arg(formatSigned(state.compressibility_error_kts, 1)));
    m_asIsaDevLabel->setText(QString("ISA %1 °C").arg(formatSigned(deltaIsa, 1)));
    m_asTatLabel->setText(QString("%1 °C (%2 °C)").arg(state.tat_c, 0, 'f', 1).arg(formatSigned(state.ram_rise_c, 1)));
    m_asFcLabel->setText(QString("%1").arg(state.compressibility_factor_fc, 0, 'f', 4));
}

QWidget* PocketPilot::createFlightPlanTab()
{
    QWidget *tab = new QWidget();
    QVBoxLayout *vLayout = new QVBoxLayout(tab);
    vLayout->setContentsMargins(10, 10, 10, 10);
    vLayout->setSpacing(10);

    QGroupBox *inGroup = new QGroupBox("Flight Route & Fuel Planning", tab);
    QGridLayout *gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Leg Distance:"), 0, 0);
    m_fpDistSpin = new QDoubleSpinBox(inGroup);
    m_fpDistSpin->setRange(1.0, 20000.0);
    m_fpDistSpin->setDecimals(1);
    m_fpDistSpin->setValue(450.0);
    m_fpDistSpin->setSuffix(" NM");
    gIn->addWidget(m_fpDistSpin, 0, 1);

    gIn->addWidget(new QLabel("Ground Speed:"), 0, 2);
    QHBoxLayout *gsRow = new QHBoxLayout();
    gsRow->setSpacing(4);
    m_fpGsSpin = new QDoubleSpinBox(inGroup);
    m_fpGsSpin->setRange(10.0, 2000.0);
    m_fpGsSpin->setDecimals(1);
    m_fpGsSpin->setValue(420.0);
    m_fpGsSpin->setSuffix(" kt");
    gsRow->addWidget(m_fpGsSpin, 1);

    QPushButton *syncGsBtn = new QPushButton("⇄ Wind GS", inGroup);
    syncGsBtn->setToolTip("Sync Ground Speed from Wind & Navigation tab");
    connect(syncGsBtn, &QPushButton::clicked, [this]() {
        if (!m_wtCourseSpin || !m_fpGsSpin) return;
        const auto devCard = (m_wtUseDevCheck && !m_wtUseDevCheck->isChecked())
            ? AeroCore::NavigationCore::getZeroDeviationCard()
            : std::vector<AeroCore::CompassDeviationEntry>{};
        const auto nav = AeroCore::NavigationCore::solveWindTriangle(
            m_wtCourseSpin->value(), m_wtTasSpin->value(),
            m_wtWindDirSpin->value(), m_wtWindSpeedSpin->value(),
            m_wtMagVarSpin ? m_wtMagVarSpin->value() : 0.0, devCard);
        if (nav.valid && nav.ground_speed_kts >= 10.0) {
            m_fpGsSpin->setValue(nav.ground_speed_kts);
        }
    });
    gsRow->addWidget(syncGsBtn);
    gIn->addLayout(gsRow, 0, 3);

    gIn->addWidget(new QLabel("Fuel Flow Rate:"), 1, 0);
    m_fpFuelFlowSpin = new QDoubleSpinBox(inGroup);
    m_fpFuelFlowSpin->setRange(1.0, 99999.0);
    m_fpFuelFlowSpin->setDecimals(1);
    m_fpFuelFlowSpin->setValue(m_activeProfile.fuel_flow_cruise);
    m_fpFuelFlowSpin->setSuffix(m_activeProfile.is_pph ? " PPH (lbs/h)" : " GPH (gal/h)");
    gIn->addWidget(m_fpFuelFlowSpin, 1, 1);

    gIn->addWidget(new QLabel("Reserve Rule:"), 1, 2);
    m_fpReserveCombo = new QComboBox(inGroup);
    m_fpReserveCombo->addItem("IFR Reserve (45 min)", 45);
    m_fpReserveCombo->addItem("VFR Night (45 min)", 45);
    m_fpReserveCombo->addItem("VFR Day (30 min)", 30);
    m_fpReserveCombo->addItem("Extended Reserve (60 min)", 60);
    gIn->addWidget(m_fpReserveCombo, 1, 3);

    gIn->addWidget(new QLabel("Total Fuel Onboard:"), 2, 0);
    m_fpFuelOnboardSpin = new QDoubleSpinBox(inGroup);
    m_fpFuelOnboardSpin->setRange(0.0, 999999.0);
    m_fpFuelOnboardSpin->setDecimals(1);
    m_fpFuelOnboardSpin->setValue(m_activeProfile.fuel_capacity);
    m_fpFuelOnboardSpin->setSuffix(m_activeProfile.is_pph ? " lbs" : " gal");
    gIn->addWidget(m_fpFuelOnboardSpin, 2, 1);

    connect(m_fpDistSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onFuelPlanningInputsChanged);
    connect(m_fpGsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onFuelPlanningInputsChanged);
    connect(m_fpFuelFlowSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onFuelPlanningInputsChanged);
    connect(m_fpReserveCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PocketPilot::onFuelPlanningInputsChanged);
    connect(m_fpFuelOnboardSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onFuelPlanningInputsChanged);

    vLayout->addWidget(inGroup);

    QGroupBox *resGroup = new QGroupBox("Time, Fuel Burn & Range Computations", tab);
    QGridLayout *gRes = new QGridLayout(resGroup);
    gRes->setSpacing(6);

    m_fpEteLabel = createTelemetryCard("ESTIMATED TIME ENROUTE (ETE)", "--", "#00d2ff", gRes, 0, 0).value;
    m_fpLegFuelLabel = createTelemetryCard("TRIP FUEL BURN", "--", "#ffaa00", gRes, 0, 1).value;
    m_fpReserveFuelLabel = createTelemetryCard("RESERVE FUEL", "--", "#00ffc8", gRes, 0, 2).value;

    m_fpTotalFuelReqLabel = createTelemetryCard("TOTAL FUEL REQUIRED", "--", "#ff6080", gRes, 1, 0).value;
    m_fpRemainingFuelLabel = createTelemetryCard("REMAINING AT DESTINATION", "--", "#00ff9d", gRes, 1, 1).value;
    m_fpEnduranceLabel = createTelemetryCard("TOTAL FLIGHT ENDURANCE", "--", "#d090ff", gRes, 1, 2).value;

    m_fpSpecificRangeLabel = createTelemetryCard("SPECIFIC RANGE (ECONOMY)", "--", "#b0c4de", gRes, 2, 0).value;
    m_fpMaxRangeLabel = createTelemetryCard("MAX RANGE (ZERO RESERVE)", "-- NM", "#00d2ff", gRes, 2, 1).value;
    m_fpSafeRangeLabel = createTelemetryCard("SAFE RANGE (WITH RESERVE)", "-- NM", "#00ff9d", gRes, 2, 2).value;

    vLayout->addWidget(resGroup);
    vLayout->addStretch();

    return tab;
}

void PocketPilot::onFuelPlanningInputsChanged()
{
    if (!m_fpDistSpin || !m_fpEteLabel) return;

    const double dist = m_fpDistSpin->value();
    const double gs = m_fpGsSpin->value();
    const double flow = m_fpFuelFlowSpin->value();
    const double resMins = m_fpReserveCombo->currentData().toDouble();
    const double fuelOnboard = m_fpFuelOnboardSpin->value();
    const double density = m_activeProfile.is_pph ? AeroCore::JETA_LB_PER_GAL : AeroCore::AVGAS_LB_PER_GAL;

    const auto eteRes = AeroCore::NavigationCore::calculateETE(dist, gs);
    const auto plan = AeroCore::NavigationCore::calculateFuelPlan(
        eteRes.time_minutes, flow, resMins, fuelOnboard, dist, density, m_activeProfile.is_pph);

    const QString unit = m_activeProfile.is_pph ? "lbs" : "gal";
    const QString altUnit = m_activeProfile.is_pph ? "gal" : "lbs";
    auto toAlt = [&](double val) {
        return m_activeProfile.is_pph ? (val / density) : (val * density);
    };

    m_fpEteLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatTime(plan.leg_time_minutes)));
    m_fpLegFuelLabel->setText(QString("%1 %2 (%3 %4)").arg(plan.leg_fuel_used, 0, 'f', 1).arg(unit).arg(toAlt(plan.leg_fuel_used), 0, 'f', 0).arg(altUnit));
    m_fpReserveFuelLabel->setText(QString("%1 %2 (%3 min)").arg(plan.reserve_fuel, 0, 'f', 1).arg(unit).arg(static_cast<int>(resMins)));
    m_fpTotalFuelReqLabel->setText(QString("%1 %2 (%3 %4)").arg(plan.total_fuel_required, 0, 'f', 1).arg(unit).arg(toAlt(plan.total_fuel_required), 0, 'f', 0).arg(altUnit));

    QString remText = QString("%1 %2").arg(plan.remaining_fuel, 0, 'f', 1).arg(unit);
    if (!plan.is_fuel_sufficient) {
        remText += " (EXHAUSTED!)";
        m_fpRemainingFuelLabel->setStyleSheet("color: #ff3333; font-size: 14px; font-weight: bold;");
    } else if (plan.is_reserve_violated) {
        remText += " (BELOW RES!)";
        m_fpRemainingFuelLabel->setStyleSheet("color: #ffaa00; font-size: 14px; font-weight: bold;");
    } else {
        remText += " (OK)";
        m_fpRemainingFuelLabel->setStyleSheet("color: #00ff9d; font-size: 14px; font-weight: bold;");
    }
    m_fpRemainingFuelLabel->setText(remText);

    m_fpEnduranceLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatTime(plan.endurance_minutes)));

    if (m_activeProfile.is_pph) {
        m_fpSpecificRangeLabel->setText(QString("%1 NM / 100 lbs").arg(plan.specific_range_nm_lb * 100.0, 0, 'f', 2));
    } else {
        m_fpSpecificRangeLabel->setText(QString("%1 NM / Gal").arg(plan.specific_range_nm_gal, 0, 'f', 2));
    }

    m_fpMaxRangeLabel->setText(QString("%1 NM").arg(plan.max_range_nm, 0, 'f', 0));
    m_fpSafeRangeLabel->setText(QString("%1 NM").arg(plan.safe_range_nm, 0, 'f', 0));
}

QWidget* PocketPilot::createClimbDescentTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget *leftPanel = new QWidget();
    QVBoxLayout *vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 0, 0);

    QGroupBox *inGroup = new QGroupBox("Climb & Descent Parameters", leftPanel);
    QGridLayout *gIn = new QGridLayout(inGroup);
    gIn->setSpacing(8);

    gIn->addWidget(new QLabel("Initial Altitude:"), 0, 0);
    m_cdInitialAltSpin = new QDoubleSpinBox(inGroup);
    m_cdInitialAltSpin->setRange(-1500.0, 60000.0);
    m_cdInitialAltSpin->setDecimals(0);
    m_cdInitialAltSpin->setSingleStep(1000.0);
    m_cdInitialAltSpin->setValue(37000.0);
    m_cdInitialAltSpin->setSuffix(" ft");
    gIn->addWidget(m_cdInitialAltSpin, 0, 1);

    gIn->addWidget(new QLabel("Target Altitude:"), 0, 2);
    m_cdTargetAltSpin = new QDoubleSpinBox(inGroup);
    m_cdTargetAltSpin->setRange(-1500.0, 60000.0);
    m_cdTargetAltSpin->setDecimals(0);
    m_cdTargetAltSpin->setSingleStep(1000.0);
    m_cdTargetAltSpin->setValue(3000.0);
    m_cdTargetAltSpin->setSuffix(" ft");
    gIn->addWidget(m_cdTargetAltSpin, 0, 3);

    gIn->addWidget(new QLabel("Vertical Speed (FPM):"), 1, 0);
    m_cdVerticalSpeedSpin = new QDoubleSpinBox(inGroup);
    m_cdVerticalSpeedSpin->setRange(100.0, 15000.0);
    m_cdVerticalSpeedSpin->setDecimals(0);
    m_cdVerticalSpeedSpin->setSingleStep(100.0);
    m_cdVerticalSpeedSpin->setValue(1800.0);
    m_cdVerticalSpeedSpin->setSuffix(" FPM");
    gIn->addWidget(m_cdVerticalSpeedSpin, 1, 1);

    gIn->addWidget(new QLabel("Ground Speed:"), 1, 2);
    QHBoxLayout *gsRow = new QHBoxLayout();
    gsRow->setSpacing(4);
    m_cdGsSpin = new QDoubleSpinBox(inGroup);
    m_cdGsSpin->setRange(30.0, 2000.0);
    m_cdGsSpin->setDecimals(1);
    m_cdGsSpin->setValue(400.0);
    m_cdGsSpin->setSuffix(" kt");
    gsRow->addWidget(m_cdGsSpin, 1);

    QPushButton *syncGsBtn = new QPushButton("⇄ Wind GS", inGroup);
    syncGsBtn->setToolTip("Sync Ground Speed from Wind & Navigation tab");
    connect(syncGsBtn, &QPushButton::clicked, [this]() {
        if (!m_wtCourseSpin || !m_cdGsSpin) return;
        const auto devCard = (m_wtUseDevCheck && !m_wtUseDevCheck->isChecked())
            ? AeroCore::NavigationCore::getZeroDeviationCard()
            : std::vector<AeroCore::CompassDeviationEntry>{};
        const auto nav = AeroCore::NavigationCore::solveWindTriangle(
            m_wtCourseSpin->value(), m_wtTasSpin->value(),
            m_wtWindDirSpin->value(), m_wtWindSpeedSpin->value(),
            m_wtMagVarSpin ? m_wtMagVarSpin->value() : 0.0, devCard);
        if (nav.valid && nav.ground_speed_kts >= 30.0) {
            m_cdGsSpin->setValue(nav.ground_speed_kts);
        }
    });
    gsRow->addWidget(syncGsBtn);
    gIn->addLayout(gsRow, 1, 3);

    connect(m_cdInitialAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onClimbDescentInputsChanged);
    connect(m_cdTargetAltSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onClimbDescentInputsChanged);
    connect(m_cdVerticalSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onClimbDescentInputsChanged);
    connect(m_cdGsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onClimbDescentInputsChanged);

    vLeft->addWidget(inGroup);

    QGroupBox *resGroup = new QGroupBox("Vertical Navigation Profile (TOD / TOC)", leftPanel);
    QGridLayout *gRes = new QGridLayout(resGroup);
    gRes->setSpacing(6);

    m_cdTimeLabel = createTelemetryCard("TIME TO CLIMB / DESCEND", "--", "#00d2ff", gRes, 0, 0).value;
    auto distCard = createTelemetryCard("DISTANCE REQUIRED (TOD)", "-- NM", "#ffaa00", gRes, 0, 1);
    m_cdDistTitleLabel = distCard.title;
    m_cdDistLabel = distCard.value;

    auto gradCard = createTelemetryCard("DESCENT GRADIENT", "-- ft/NM", "#00ffc8", gRes, 1, 0);
    m_cdGradTitleLabel = gradCard.title;
    m_cdGradientLabel = gradCard.value;

    m_cdAngleLabel = createTelemetryCard("FLIGHT PATH ANGLE (γ)", "--°", "#ff6080", gRes, 1, 1).value;

    auto ruleCard = createTelemetryCard("3:1 RULE OF THUMB", "-- NM", "#b0c4de", gRes, 2, 0);
    m_cdRuleTitleLabel = ruleCard.title;
    m_cdRuleOfThumbLabel = ruleCard.value;

    m_cdTarget3DegLabel = createTelemetryCard("3.0° GLIDESLOPE TARGET VS", "-- FPM", "#d090ff", gRes, 2, 1).value;

    vLeft->addWidget(resGroup);
    vLeft->addStretch();
    hLayout->addWidget(leftPanel, 1);

    QTextEdit *cdGuide = new QTextEdit(tab);
    cdGuide->setReadOnly(true);
    cdGuide->setHtml(R"(
        <h3 style='color: #00d2ff;'>Vertical Navigation &amp; Top of Descent (TOD)</h3>
        <p><b>Exact Vertical Profile:</b> Computes time from altitude delta ÷ vertical speed, then ground track distance from GS × time. Gradient uses exact nautical mile conversion (<b>6,076.12 ft/NM</b>).</p>
        <p><b>3:1 Descent Rule of Thumb:</b> Standard rule for a ~3° descent path: <b>3 NM per 1,000 ft</b> to lose (equivalent to ~318 ft/NM or 5.24% gradient).</p>
        <p><b>3.0° Target Vertical Speed:</b> Exact FPM required to fly a 3.0° descent or climb path at your current Ground Speed: <b>VS = GS × 101.27 × tan(3°) ≈ 5.31 × GS</b>.</p>
        <p style='color: #00ffc8;'><b>Tip:</b> Click <i>⇄ Wind GS</i> to pull your live wind-corrected Ground Speed directly from the Wind &amp; Navigation tab.</p>
    )");
    hLayout->addWidget(cdGuide, 1);

    return tab;
}

void PocketPilot::onClimbDescentInputsChanged()
{
    if (!m_cdInitialAltSpin || !m_cdDistLabel) return;

    const double initAlt = m_cdInitialAltSpin->value();
    const double targetAlt = m_cdTargetAltSpin->value();
    const double vs = m_cdVerticalSpeedSpin->value();
    const double gs = m_cdGsSpin->value();

    const auto res = AeroCore::NavigationCore::calculateClimbDescent(initAlt, targetAlt, vs, gs);

    m_cdTimeLabel->setText(QString::fromStdString(AeroCore::NavigationCore::formatTime(res.time_minutes)));

    if (res.is_level) {
        m_cdDistTitleLabel->setText("HORIZONTAL DISTANCE");
        m_cdGradTitleLabel->setText("VERTICAL GRADIENT");
        m_cdRuleTitleLabel->setText("3:1 RULE OF THUMB");
        m_cdDistLabel->setText("0.0 NM (Level Flight)");
        m_cdGradientLabel->setText("0.0 ft/NM (0.00%)");
        m_cdAngleLabel->setText("0.00°");
        m_cdRuleOfThumbLabel->setText("N/A (0 ft ΔAlt)");
    } else if (res.is_climb) {
        m_cdDistTitleLabel->setText("DISTANCE TO TOC");
        m_cdGradTitleLabel->setText("CLIMB GRADIENT");
        m_cdRuleTitleLabel->setText("ALTITUDE TO GAIN");
        m_cdDistLabel->setText(QString("%1 NM to TOC").arg(res.distance_nm, 0, 'f', 1));
        m_cdGradientLabel->setText(QString("%1 ft/NM (%2%)").arg(res.descent_gradient_ft_per_nm, 0, 'f', 1).arg(res.gradient_percent, 0, 'f', 2));
        m_cdAngleLabel->setText(QString("+%1° (Climb)").arg(res.flight_path_angle_deg, 0, 'f', 2));
        m_cdRuleOfThumbLabel->setText(QString("+%1 ft").arg(static_cast<int>(std::round(res.altitude_change_ft))));
    } else {
        m_cdDistTitleLabel->setText("DISTANCE REQUIRED (TOD)");
        m_cdGradTitleLabel->setText("DESCENT GRADIENT");
        m_cdRuleTitleLabel->setText("3:1 RULE OF THUMB");
        m_cdDistLabel->setText(QString("%1 NM before fix").arg(res.distance_nm, 0, 'f', 1));
        m_cdGradientLabel->setText(QString("%1 ft/NM (%2%)").arg(res.descent_gradient_ft_per_nm, 0, 'f', 1).arg(res.gradient_percent, 0, 'f', 2));
        m_cdAngleLabel->setText(QString("-%1° (Descent)").arg(res.flight_path_angle_deg, 0, 'f', 2));
        m_cdRuleOfThumbLabel->setText(QString("%1 NM (3x alt to lose)").arg(res.descent_rule_of_thumb_nm, 0, 'f', 1));
    }

    m_cdTarget3DegLabel->setText(QString("%1 FPM").arg(static_cast<int>(std::round(res.target_3deg_fpm))));
}

QWidget* PocketPilot::createE6BWheelTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    m_e6bWidget = new E6BCircularWidget(tab);
    hLayout->addWidget(m_e6bWidget, 1);

    QWidget *rightPanel = new QWidget();
    QVBoxLayout *vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);

    QGroupBox *quickGroup = new QGroupBox("Quick Rate & Preset Alignment", rightPanel);
    QVBoxLayout *vQuick = new QVBoxLayout(quickGroup);
    vQuick->setSpacing(8);

    auto addAlignBtn = [this, vQuick](const QString& title, double rateVal) {
        QPushButton *btn = new QPushButton(title);
        connect(btn, &QPushButton::clicked, [this, rateVal]() {
            m_e6bWidget->setSpeedRate(rateVal);
        });
        vQuick->addWidget(btn);
    };

    addAlignBtn("Align Rate Arrow @ 90 KT (C172 Slow Cruise)", 90.0);
    addAlignBtn("Align Rate Arrow @ 120 KT (GA Cruise)", 120.0);
    addAlignBtn("Align Rate Arrow @ 150 KT (Standard E6-B)", 150.0);
    addAlignBtn("Align Rate Arrow @ 250 KT (Terminal Limit)", 250.0);
    addAlignBtn("Align Rate Arrow @ 450 KT (Jet High Cruise)", 450.0);
    addAlignBtn("Align Fuel Burn @ 12 GPH (Piston Lean)", 12.0);
    addAlignBtn("Align Fuel Burn @ 600 PPH (Turboprop)", 600.0);

    vRight->addWidget(quickGroup);

    QTextEdit *wheelGuide = new QTextEdit(rightPanel);
    wheelGuide->setReadOnly(true);
    wheelGuide->setHtml(R"(
        <h3 style='color: #00d2ff;'>How to Use the Circular Slide Rule</h3>
        <ul>
            <li><b>Outer Ring (Stator):</b> Distance (NM), Ground Speed (KT), or Fuel Quantity (Gal/lbs).</li>
            <li><b>Inner Ring (Rotor):</b> Time in minutes (outer ring) and hours:minutes (inner ring).</li>
            <li><b>Speed Index (RATE 60):</b> Drag the inner rotor or scroll mouse wheel to align the amber RATE arrow with your ground speed or fuel flow.</li>
            <li><b>Hairline Cursor:</b> Drag anywhere on the outer scale (or hold <b>Shift</b> + drag/scroll) to read exact paired distance/fuel vs. time.</li>
        </ul>
    )");
    vRight->addWidget(wheelGuide);

    hLayout->addWidget(rightPanel, 1);
    return tab;
}

QWidget* PocketPilot::createRunwayHoldTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    // Left: Runway Crosswind Controls & Visualizer
    QWidget *leftPanel = new QWidget();
    QVBoxLayout *vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 0, 0);

    QGroupBox *rwyGroup = new QGroupBox("Runway Crosswind & Headwind Analyzer", leftPanel);
    QGridLayout *gRwy = new QGridLayout(rwyGroup);
    gRwy->setSpacing(8);

    gRwy->addWidget(new QLabel("Runway Number (01-36):"), 0, 0);
    m_rwNumberSpin = new QSpinBox(rwyGroup);
    m_rwNumberSpin->setRange(1, 36);
    m_rwNumberSpin->setWrapping(true);
    m_rwNumberSpin->setValue(27);
    gRwy->addWidget(m_rwNumberSpin, 0, 1);

    gRwy->addWidget(new QLabel("Wind Direction (FROM):"), 0, 2);
    m_rwWindDirSpin = new QDoubleSpinBox(rwyGroup);
    m_rwWindDirSpin->setRange(0, 359);
    m_rwWindDirSpin->setDecimals(0);
    m_rwWindDirSpin->setWrapping(true);
    m_rwWindDirSpin->setValue(300);
    m_rwWindDirSpin->setSuffix("°");
    gRwy->addWidget(m_rwWindDirSpin, 0, 3);

    gRwy->addWidget(new QLabel("Wind Speed:"), 1, 0);
    m_rwWindSpeedSpin = new QDoubleSpinBox(rwyGroup);
    m_rwWindSpeedSpin->setRange(0, 100);
    m_rwWindSpeedSpin->setDecimals(0);
    m_rwWindSpeedSpin->setValue(18);
    m_rwWindSpeedSpin->setSuffix(" kt");
    gRwy->addWidget(m_rwWindSpeedSpin, 1, 1);

    gRwy->addWidget(new QLabel("Wind Gust:"), 1, 2);
    m_rwWindGustSpin = new QDoubleSpinBox(rwyGroup);
    m_rwWindGustSpin->setRange(0, 100);
    m_rwWindGustSpin->setDecimals(0);
    m_rwWindGustSpin->setValue(24);
    m_rwWindGustSpin->setSuffix(" kt");
    gRwy->addWidget(m_rwWindGustSpin, 1, 3);

    gRwy->addWidget(new QLabel("Max Crosswind Limit:"), 2, 0);
    m_rwMaxXwSpin = new QDoubleSpinBox(rwyGroup);
    m_rwMaxXwSpin->setRange(5, 50);
    m_rwMaxXwSpin->setDecimals(0);
    m_rwMaxXwSpin->setValue(20);
    m_rwMaxXwSpin->setSuffix(" kt");
    gRwy->addWidget(m_rwMaxXwSpin, 2, 1);

    connect(m_rwNumberSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &PocketPilot::onRunwayWindInputsChanged);
    connect(m_rwWindDirSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onRunwayWindInputsChanged);
    connect(m_rwWindSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onRunwayWindInputsChanged);
    connect(m_rwWindGustSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onRunwayWindInputsChanged);
    connect(m_rwMaxXwSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onRunwayWindInputsChanged);

    vLeft->addWidget(rwyGroup);

    m_rwWidget = new RunwayCrosswindWidget(leftPanel);
    vLeft->addWidget(m_rwWidget, 1);

    connect(m_rwWidget, &RunwayCrosswindWidget::windDirChanged, [this](double wdir) {
        QSignalBlocker b(m_rwWindDirSpin);
        m_rwWindDirSpin->setValue(wdir);
    });

    hLayout->addWidget(leftPanel, 1);

    // Right: Holding Pattern Entry Advisor & Visualizer
    QWidget *rightPanel = new QWidget();
    QVBoxLayout *vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);

    QGroupBox *hpGroup = new QGroupBox("Holding Pattern Entry Advisor (FAA / ICAO)", rightPanel);
    QGridLayout *gHp = new QGridLayout(hpGroup);
    gHp->setSpacing(8);

    gHp->addWidget(new QLabel("Holding Inbound Course:"), 0, 0);
    m_hpInboundCourseSpin = new QDoubleSpinBox(hpGroup);
    m_hpInboundCourseSpin->setRange(0, 359);
    m_hpInboundCourseSpin->setDecimals(0);
    m_hpInboundCourseSpin->setWrapping(true);
    m_hpInboundCourseSpin->setValue(180);
    m_hpInboundCourseSpin->setSuffix("°");
    gHp->addWidget(m_hpInboundCourseSpin, 0, 1);

    gHp->addWidget(new QLabel("Turn Direction:"), 1, 0);
    m_hpTurnDirCombo = new QComboBox(hpGroup);
    m_hpTurnDirCombo->addItem("Standard (Right Turns)");
    m_hpTurnDirCombo->addItem("Non-Standard (Left Turns)");
    gHp->addWidget(m_hpTurnDirCombo, 1, 1);

    gHp->addWidget(new QLabel("Aircraft Inbound Heading:"), 2, 0);
    m_hpAircraftHeadingSpin = new QDoubleSpinBox(hpGroup);
    m_hpAircraftHeadingSpin->setRange(0, 359);
    m_hpAircraftHeadingSpin->setDecimals(0);
    m_hpAircraftHeadingSpin->setWrapping(true);
    m_hpAircraftHeadingSpin->setValue(0);
    m_hpAircraftHeadingSpin->setSuffix("°");
    gHp->addWidget(m_hpAircraftHeadingSpin, 2, 1);

    connect(m_hpInboundCourseSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onHoldingPatternInputsChanged);
    connect(m_hpTurnDirCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PocketPilot::onHoldingPatternInputsChanged);
    connect(m_hpAircraftHeadingSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onHoldingPatternInputsChanged);

    QGridLayout *gHpCards = new QGridLayout();
    gHpCards->setSpacing(6);
    m_hpEntryTypeLabel = createTelemetryCard("RECOMMENDED ENTRY PROCEDURE", "DIRECT ENTRY", "#00ff9d", gHpCards, 0, 0).value;
    m_hpEntryDescLabel = createTelemetryCard("PILOT ACTION CHECKLIST", "--", "#00d2ff", gHpCards, 1, 0, 1, 1, true).value;
    gHp->addLayout(gHpCards, 3, 0, 1, 2);

    vRight->addWidget(hpGroup);

    m_hpWidget = new HoldingPatternWidget(rightPanel);
    vRight->addWidget(m_hpWidget, 1);

    hLayout->addWidget(rightPanel, 1);
    return tab;
}

void PocketPilot::onRunwayWindInputsChanged()
{
    if (!m_rwNumberSpin || !m_rwWidget) return;

    const int rwy = m_rwNumberSpin->value();
    const double wdir = m_rwWindDirSpin->value();
    const double wspd = m_rwWindSpeedSpin->value();
    const double wgust = m_rwWindGustSpin->value();
    const double maxLimit = m_rwMaxXwSpin->value();

    m_rwWidget->setRunwayAndWind(rwy, wdir, wspd, wgust, maxLimit);
}

void PocketPilot::onHoldingPatternInputsChanged()
{
    if (!m_hpInboundCourseSpin || !m_hpEntryTypeLabel) return;

    const double inboundCourse = m_hpInboundCourseSpin->value();
    const bool isStandardRight = (m_hpTurnDirCombo->currentIndex() == 0);
    const double heading = m_hpAircraftHeadingSpin->value();

    const auto res = AeroCore::NavigationCore::calculateHoldingEntry(inboundCourse, heading, isStandardRight);

    m_hpEntryTypeLabel->setText(QString::fromStdString(res.entry_name));
    if (res.entry_type == AeroCore::HoldingEntryType::Teardrop) {
        m_hpEntryTypeLabel->setStyleSheet("color: #ffaa00; font-size: 15px; font-weight: bold;");
    } else if (res.entry_type == AeroCore::HoldingEntryType::Parallel) {
        m_hpEntryTypeLabel->setStyleSheet("color: #ff6080; font-size: 15px; font-weight: bold;");
    } else {
        m_hpEntryTypeLabel->setStyleSheet("color: #00ff9d; font-size: 15px; font-weight: bold;");
    }
    m_hpEntryDescLabel->setText(QString::fromStdString(res.entry_description));

    if (m_hpWidget) {
        m_hpWidget->setHoldingState(res);
    }
}

QWidget* PocketPilot::createConverterTab()
{
    QWidget *tab = new QWidget();
    QHBoxLayout *hLayout = new QHBoxLayout(tab);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget *leftPanel = new QWidget();
    QVBoxLayout *vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 4, 0);

    // 1. Bidirectional Speed Conversions
    QGroupBox *spdGroup = new QGroupBox("Speed Conversions (Bidirectional)", leftPanel);
    QGridLayout *gSpd = new QGridLayout(spdGroup);
    m_cvKtsSpin = new QDoubleSpinBox(); m_cvKtsSpin->setRange(0, 9999); m_cvKtsSpin->setDecimals(2); m_cvKtsSpin->setValue(250); m_cvKtsSpin->setSuffix(" kt");
    m_cvMphSpin = new QDoubleSpinBox(); m_cvMphSpin->setRange(0, 15000); m_cvMphSpin->setDecimals(2); m_cvMphSpin->setSuffix(" mph");
    m_cvKmhSpin = new QDoubleSpinBox(); m_cvKmhSpin->setRange(0, 20000); m_cvKmhSpin->setDecimals(2); m_cvKmhSpin->setSuffix(" km/h");
    m_cvMsSpin = new QDoubleSpinBox(); m_cvMsSpin->setRange(0, 6000); m_cvMsSpin->setDecimals(2); m_cvMsSpin->setSuffix(" m/s");
    gSpd->addWidget(new QLabel("Knots:"), 0, 0); gSpd->addWidget(m_cvKtsSpin, 0, 1);
    gSpd->addWidget(new QLabel("Miles/hr:"), 0, 2); gSpd->addWidget(m_cvMphSpin, 0, 3);
    gSpd->addWidget(new QLabel("Km/hr:"), 1, 0); gSpd->addWidget(m_cvKmhSpin, 1, 1);
    gSpd->addWidget(new QLabel("Meters/sec:"), 1, 2); gSpd->addWidget(m_cvMsSpin, 1, 3);
    connect(m_cvKtsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onConvertSpeed);
    connect(m_cvMphSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateSpeedFromKts(AeroCore::UnitConverter::mphToKts(v), m_cvMphSpin); });
    connect(m_cvKmhSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateSpeedFromKts(AeroCore::UnitConverter::kmhToKts(v), m_cvKmhSpin); });
    connect(m_cvMsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateSpeedFromKts(AeroCore::UnitConverter::msToKts(v), m_cvMsSpin); });
    vLeft->addWidget(spdGroup);

    // 2. Bidirectional Distance Conversions
    QGroupBox *distGroup = new QGroupBox("Distance Conversions (Bidirectional)", leftPanel);
    QGridLayout *gDist = new QGridLayout(distGroup);
    m_cvNmSpin = new QDoubleSpinBox(); m_cvNmSpin->setRange(0, 99999); m_cvNmSpin->setDecimals(2); m_cvNmSpin->setValue(100); m_cvNmSpin->setSuffix(" NM");
    m_cvSmSpin = new QDoubleSpinBox(); m_cvSmSpin->setRange(0, 120000); m_cvSmSpin->setDecimals(2); m_cvSmSpin->setSuffix(" SM");
    m_cvKmSpin = new QDoubleSpinBox(); m_cvKmSpin->setRange(0, 200000); m_cvKmSpin->setDecimals(2); m_cvKmSpin->setSuffix(" km");
    m_cvFtSpin = new QDoubleSpinBox(); m_cvFtSpin->setRange(0, 650000000); m_cvFtSpin->setDecimals(0); m_cvFtSpin->setSuffix(" ft");
    gDist->addWidget(new QLabel("Nautical Miles:"), 0, 0); gDist->addWidget(m_cvNmSpin, 0, 1);
    gDist->addWidget(new QLabel("Statute Miles:"), 0, 2); gDist->addWidget(m_cvSmSpin, 0, 3);
    gDist->addWidget(new QLabel("Kilometers:"), 1, 0); gDist->addWidget(m_cvKmSpin, 1, 1);
    gDist->addWidget(new QLabel("Feet:"), 1, 2); gDist->addWidget(m_cvFtSpin, 1, 3);
    connect(m_cvNmSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onConvertDist);
    connect(m_cvSmSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateDistFromNm(AeroCore::UnitConverter::smToNm(v), m_cvSmSpin); });
    connect(m_cvKmSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateDistFromNm(AeroCore::UnitConverter::kmToNm(v), m_cvKmSpin); });
    connect(m_cvFtSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateDistFromNm(AeroCore::UnitConverter::ftToNm(v), m_cvFtSpin); });
    vLeft->addWidget(distGroup);

    // 3. Bidirectional Pressure & Temperature
    QGroupBox *ptGroup = new QGroupBox("Pressure & Temperature (Bidirectional)", leftPanel);
    QGridLayout *gPt = new QGridLayout(ptGroup);
    m_cvInHgSpin = new QDoubleSpinBox(); m_cvInHgSpin->setRange(0, 50); m_cvInHgSpin->setDecimals(2); m_cvInHgSpin->setValue(29.92); m_cvInHgSpin->setSuffix(" inHg");
    m_cvHpaSpin = new QDoubleSpinBox(); m_cvHpaSpin->setRange(0, 2000); m_cvHpaSpin->setDecimals(2); m_cvHpaSpin->setSuffix(" hPa");
    m_cvPsiSpin = new QDoubleSpinBox(); m_cvPsiSpin->setRange(0, 30); m_cvPsiSpin->setDecimals(3); m_cvPsiSpin->setSuffix(" psi");
    m_cvCSpin = new QDoubleSpinBox(); m_cvCSpin->setRange(-100, 100); m_cvCSpin->setDecimals(1); m_cvCSpin->setValue(15); m_cvCSpin->setSuffix(" °C");
    m_cvFSpin = new QDoubleSpinBox(); m_cvFSpin->setRange(-148, 212); m_cvFSpin->setDecimals(1); m_cvFSpin->setSuffix(" °F");
    gPt->addWidget(new QLabel("inHg:"), 0, 0); gPt->addWidget(m_cvInHgSpin, 0, 1);
    gPt->addWidget(new QLabel("hPa:"), 0, 2); gPt->addWidget(m_cvHpaSpin, 0, 3);
    gPt->addWidget(new QLabel("psi:"), 1, 0); gPt->addWidget(m_cvPsiSpin, 1, 1);
    gPt->addWidget(new QLabel("Celsius:"), 1, 2); gPt->addWidget(m_cvCSpin, 1, 3);
    gPt->addWidget(new QLabel("Fahrenheit:"), 2, 2); gPt->addWidget(m_cvFSpin, 2, 3);
    connect(m_cvInHgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onConvertPress);
    connect(m_cvHpaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updatePressFromInHg(AeroCore::UnitConverter::hpaToInHg(v), m_cvHpaSpin); });
    connect(m_cvPsiSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updatePressFromInHg(AeroCore::UnitConverter::psiToInHg(v), m_cvPsiSpin); });
    connect(m_cvCSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onConvertTemp);
    connect(m_cvFSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double f) {
        QSignalBlocker b(m_cvCSpin);
        m_cvCSpin->setValue(AeroCore::UnitConverter::fToC(f));
    });
    vLeft->addWidget(ptGroup);

    // 4. Bidirectional Fuel Volume & Weight
    QGroupBox *fuelGroup = new QGroupBox("Fuel Volume & Weight (Bidirectional)", leftPanel);
    QGridLayout *gFuel = new QGridLayout(fuelGroup);
    m_cvGalSpin = new QDoubleSpinBox(); m_cvGalSpin->setRange(0, 999999); m_cvGalSpin->setDecimals(1); m_cvGalSpin->setValue(100); m_cvGalSpin->setSuffix(" Gal");
    m_cvLiterSpin = new QDoubleSpinBox(); m_cvLiterSpin->setRange(0, 4000000); m_cvLiterSpin->setDecimals(1); m_cvLiterSpin->setSuffix(" L");
    m_cvAvgasLbsSpin = new QDoubleSpinBox(); m_cvAvgasLbsSpin->setRange(0, 6500000); m_cvAvgasLbsSpin->setDecimals(1); m_cvAvgasLbsSpin->setSuffix(" lbs (100LL)");
    m_cvJetALbsSpin = new QDoubleSpinBox(); m_cvJetALbsSpin->setRange(0, 7000000); m_cvJetALbsSpin->setDecimals(1); m_cvJetALbsSpin->setSuffix(" lbs (Jet-A)");
    gFuel->addWidget(new QLabel("US Gallons:"), 0, 0); gFuel->addWidget(m_cvGalSpin, 0, 1);
    gFuel->addWidget(new QLabel("Liters:"), 0, 2); gFuel->addWidget(m_cvLiterSpin, 0, 3);
    gFuel->addWidget(new QLabel("Avgas 100LL:"), 1, 0); gFuel->addWidget(m_cvAvgasLbsSpin, 1, 1);
    gFuel->addWidget(new QLabel("Jet-A:"), 1, 2); gFuel->addWidget(m_cvJetALbsSpin, 1, 3);
    connect(m_cvGalSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &PocketPilot::onConvertFuel);
    connect(m_cvLiterSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateFuelFromGal(AeroCore::UnitConverter::litersToGal(v), m_cvLiterSpin); });
    connect(m_cvAvgasLbsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateFuelFromGal(AeroCore::UnitConverter::avgasLbsToGal(v), m_cvAvgasLbsSpin); });
    connect(m_cvJetALbsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double v) { updateFuelFromGal(AeroCore::UnitConverter::jetALbsToGal(v), m_cvJetALbsSpin); });
    vLeft->addWidget(fuelGroup);
    vLeft->addStretch();

    hLayout->addWidget(wrapInScrollArea(leftPanel), 1);

    // Right: Flight Briefing Output
    QWidget *rightPanel = new QWidget();
    QVBoxLayout *vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);

    QGroupBox *brGroup = new QGroupBox("Generated Flight Briefing & Log", rightPanel);
    QVBoxLayout *vBr = new QVBoxLayout(brGroup);
    m_briefingText = new QTextEdit(brGroup);
    m_briefingText->setReadOnly(true);
    vBr->addWidget(m_briefingText);

    QHBoxLayout *hBtn = new QHBoxLayout();
    QPushButton *genBtn = new QPushButton("Refresh Flight Briefing");
    genBtn->setIconSize(QSize(15, 15));
    AviationIcons::installHoverIcon(
        genBtn,
        AviationIcons::themedSvgIcon(":/resources/icons/action_refresh.svg", "#00D2FF", "#FFAA00"),
        AviationIcons::themedSvgIcon(":/resources/icons/action_refresh.svg", "#10141C", "#10141C"));
    connect(genBtn, &QPushButton::clicked, [this]() { generateFlightBriefing(false); });
    QPushButton *copyBtn = new QPushButton("Copy to Clipboard");
    copyBtn->setIconSize(QSize(15, 15));
    AviationIcons::installHoverIcon(
        copyBtn,
        AviationIcons::themedSvgIcon(":/resources/icons/action_copy.svg", "#00D2FF", "#FFAA00"),
        AviationIcons::themedSvgIcon(":/resources/icons/action_copy.svg", "#10141C", "#10141C"));
    connect(copyBtn, &QPushButton::clicked, [this]() {
        QApplication::clipboard()->setText(m_briefingText->toPlainText());
        QMessageBox::information(this, "Copied", "Flight Briefing copied to clipboard!");
    });
    hBtn->addWidget(genBtn);
    hBtn->addWidget(copyBtn);
    vBr->addLayout(hBtn);

    vRight->addWidget(brGroup);
    hLayout->addWidget(rightPanel, 1);

    return tab;
}

void PocketPilot::updateSpeedFromKts(double kts, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_cvKtsSpin) { QSignalBlocker b(m_cvKtsSpin); m_cvKtsSpin->setValue(kts); }
    if (skipSpin != m_cvMphSpin) { QSignalBlocker b(m_cvMphSpin); m_cvMphSpin->setValue(AeroCore::UnitConverter::ktsToMph(kts)); }
    if (skipSpin != m_cvKmhSpin) { QSignalBlocker b(m_cvKmhSpin); m_cvKmhSpin->setValue(AeroCore::UnitConverter::ktsToKmh(kts)); }
    if (skipSpin != m_cvMsSpin)  { QSignalBlocker b(m_cvMsSpin);  m_cvMsSpin->setValue(AeroCore::UnitConverter::ktsToMs(kts)); }
}

void PocketPilot::updateDistFromNm(double nm, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_cvNmSpin) { QSignalBlocker b(m_cvNmSpin); m_cvNmSpin->setValue(nm); }
    if (skipSpin != m_cvSmSpin) { QSignalBlocker b(m_cvSmSpin); m_cvSmSpin->setValue(AeroCore::UnitConverter::nmToSm(nm)); }
    if (skipSpin != m_cvKmSpin) { QSignalBlocker b(m_cvKmSpin); m_cvKmSpin->setValue(AeroCore::UnitConverter::nmToKm(nm)); }
    if (skipSpin != m_cvFtSpin) { QSignalBlocker b(m_cvFtSpin); m_cvFtSpin->setValue(AeroCore::UnitConverter::nmToFt(nm)); }
}

void PocketPilot::updatePressFromInHg(double inHg, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_cvInHgSpin) { QSignalBlocker b(m_cvInHgSpin); m_cvInHgSpin->setValue(inHg); }
    if (skipSpin != m_cvHpaSpin)  { QSignalBlocker b(m_cvHpaSpin);  m_cvHpaSpin->setValue(AeroCore::UnitConverter::inHgToHpa(inHg)); }
    if (skipSpin != m_cvPsiSpin)  { QSignalBlocker b(m_cvPsiSpin);  m_cvPsiSpin->setValue(AeroCore::UnitConverter::inHgToPsi(inHg)); }
}

void PocketPilot::updateFuelFromGal(double gal, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_cvGalSpin)      { QSignalBlocker b(m_cvGalSpin);      m_cvGalSpin->setValue(gal); }
    if (skipSpin != m_cvLiterSpin)    { QSignalBlocker b(m_cvLiterSpin);    m_cvLiterSpin->setValue(AeroCore::UnitConverter::galToLiters(gal)); }
    if (skipSpin != m_cvAvgasLbsSpin) { QSignalBlocker b(m_cvAvgasLbsSpin); m_cvAvgasLbsSpin->setValue(AeroCore::UnitConverter::avgasGalToLbs(gal)); }
    if (skipSpin != m_cvJetALbsSpin)  { QSignalBlocker b(m_cvJetALbsSpin);  m_cvJetALbsSpin->setValue(AeroCore::UnitConverter::jetAGalToLbs(gal)); }
}

void PocketPilot::onConvertSpeed(double kts)  { updateSpeedFromKts(kts, m_cvKtsSpin); }
void PocketPilot::onConvertDist(double nm)    { updateDistFromNm(nm, m_cvNmSpin); }
void PocketPilot::onConvertPress(double inHg) { updatePressFromInHg(inHg, m_cvInHgSpin); }
void PocketPilot::onConvertTemp(double c)
{
    QSignalBlocker b(m_cvFSpin);
    m_cvFSpin->setValue(AeroCore::UnitConverter::cToF(c));
}
void PocketPilot::onConvertFuel(double gal)   { updateFuelFromGal(gal, m_cvGalSpin); }

void PocketPilot::onGenerateFlightBriefing()
{
    generateFlightBriefing(true);
}

void PocketPilot::generateFlightBriefing(bool switchToTab)
{
    // Section 1 & 2: High-Altitude & Aerodynamics tab inputs
    const double alt = m_haAltSpin ? m_haAltSpin->value() : 35000.0;
    const double deltaIsa = m_haDeltaIsaSpin ? m_haDeltaIsaSpin->value() : 0.0;
    const double recovery = m_haProbeRecoverySpin ? m_haProbeRecoverySpin->value() : 0.98;
    const double speedVal = m_haSpeedSpin ? m_haSpeedSpin->value() : 280.0;
    const int mode = m_haSpeedModeCombo ? m_haSpeedModeCombo->currentIndex() : 0;

    AeroCore::HighAltitudeAirspeedState aero;
    if (mode == 0) aero = AeroCore::CompressibilityModel::fromCAS(speedVal, alt, deltaIsa, recovery);
    else if (mode == 1) aero = AeroCore::CompressibilityModel::fromMach(speedVal, alt, deltaIsa, recovery);
    else aero = AeroCore::CompressibilityModel::fromTAS(speedVal, alt, deltaIsa, recovery);

    const auto atmo = AeroCore::AtmosphereModel::calculate(alt, deltaIsa);
    const auto opState = AeroCore::FlightEnvelope::evaluateState(m_activeProfile, alt, aero, deltaIsa);

    // Section 3: Wind & Navigation tab inputs (using Wind tab's own TAS spinbox)
    const double tc = m_wtCourseSpin ? m_wtCourseSpin->value() : 90.0;
    const double wtTas = m_wtTasSpin ? m_wtTasSpin->value() : aero.tas_kts;
    const double wdir = m_wtWindDirSpin ? m_wtWindDirSpin->value() : 45.0;
    const double wspd = m_wtWindSpeedSpin ? m_wtWindSpeedSpin->value() : 30.0;
    const double magVar = m_wtMagVarSpin ? m_wtMagVarSpin->value() : 0.0;
    const auto devCard = (m_wtUseDevCheck && !m_wtUseDevCheck->isChecked())
        ? AeroCore::NavigationCore::getZeroDeviationCard()
        : std::vector<AeroCore::CompassDeviationEntry>{};
    const auto nav = AeroCore::NavigationCore::solveWindTriangle(tc, wtTas, wdir, wspd, magVar, devCard);

    // Section 4: Flight Planning & Fuel tab inputs (using Flight Plan tab's own GS & Reserve Rule)
    const double dist = m_fpDistSpin ? m_fpDistSpin->value() : 450.0;
    const double fpGs = m_fpGsSpin ? m_fpGsSpin->value() : 420.0;
    const double flow = m_fpFuelFlowSpin ? m_fpFuelFlowSpin->value() : m_activeProfile.fuel_flow_cruise;
    const double resMins = m_fpReserveCombo ? m_fpReserveCombo->currentData().toDouble() : 45.0;
    const double fuelCap = m_fpFuelOnboardSpin ? m_fpFuelOnboardSpin->value() : m_activeProfile.fuel_capacity;
    const double fuelDensity = m_activeProfile.is_pph ? AeroCore::JETA_LB_PER_GAL : AeroCore::AVGAS_LB_PER_GAL;
    const auto ete = AeroCore::NavigationCore::calculateETE(dist, fpGs);
    const auto fuel = AeroCore::NavigationCore::calculateFuelPlan(ete.time_minutes, flow, resMins, fuelCap, dist, fuelDensity, m_activeProfile.is_pph);

    // Section 5: Altimetry, Climb/Descent, Runway & Holding inputs
    const double indAlt = m_altIndAltSpin ? m_altIndAltSpin->value() : 5000.0;
    const double altPa = AeroCore::AtmosphereModel::calculatePressureAltitudeQNH(indAlt, m_altPressurePa / 100.0);
    const double altOat = m_altOatSpin ? m_altOatSpin->value() : 15.0;
    const double altDa = AeroCore::AtmosphereModel::calculateDensityAltitude(altPa, altOat);
    const double altTrue = AeroCore::AtmosphereModel::calculateTrueAltitude(indAlt, altPa, altOat, 0.0);

    const auto cd = AeroCore::NavigationCore::calculateClimbDescent(
        m_cdInitialAltSpin ? m_cdInitialAltSpin->value() : 37000.0,
        m_cdTargetAltSpin ? m_cdTargetAltSpin->value() : 3000.0,
        m_cdVerticalSpeedSpin ? m_cdVerticalSpeedSpin->value() : 1800.0,
        m_cdGsSpin ? m_cdGsSpin->value() : 400.0);

    const int rwyNum = m_rwNumberSpin ? m_rwNumberSpin->value() : 27;
    const double rwyWdir = m_rwWindDirSpin ? m_rwWindDirSpin->value() : 300.0;
    const double rwyWspd = m_rwWindSpeedSpin ? m_rwWindSpeedSpin->value() : 18.0;
    const double rwyGust = m_rwWindGustSpin ? m_rwWindGustSpin->value() : 24.0;
    const double rwyLimit = m_rwMaxXwSpin ? m_rwMaxXwSpin->value() : 20.0;
    const auto rwy = AeroCore::NavigationCore::calculateRunwayWind(rwyNum, rwyWdir, rwyWspd, rwyGust);

    const auto hold = AeroCore::NavigationCore::calculateHoldingEntry(
        m_hpInboundCourseSpin ? m_hpInboundCourseSpin->value() : 180.0,
        m_hpAircraftHeadingSpin ? m_hpAircraftHeadingSpin->value() : 0.0,
        !m_hpTurnDirCombo || m_hpTurnDirCombo->currentIndex() == 0);

    const QString unit = m_activeProfile.is_pph ? "lbs" : "gal";

    QString envStatus = "NORMAL ENVELOPE";
    if (opState.is_in_stall) envStatus = "<span style='color:#ff4444;'>STALL REGIME</span>";
    else if (opState.is_overspeed) envStatus = "<span style='color:#ff4444;'>OVERSPEED</span>";
    else if (opState.is_above_coffin_corner) envStatus = "<span style='color:#ff4444;'>ABOVE COFFIN CORNER</span>";
    else if (opState.is_coffin_corner_warning) envStatus = "<span style='color:#ffaa00;'>COFFIN CORNER CAUTION</span>";

    QString html;
    html += "<h2 style='color: #00d2ff;'>✈ POCKETPILOT FLIGHT BRIEFING</h2>";
    html += QString("<p><b>Generated:</b> %1 UTC | <b>Aircraft:</b> %2 (%3)</p>")
        .arg(QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm"))
        .arg(QString::fromStdString(m_activeProfile.name))
        .arg(QString::fromStdString(m_activeProfile.category));
    html += "<hr style='border: 1px solid #283344;'/>";

    html += "<h3 style='color: #00ffc8;'>1. Atmospheric &amp; High-Altitude State</h3><ul>";
    html += QString("<li><b>Flight Level:</b> FL%1 (%2 ft) | <b>Envelope:</b> %3</li>")
        .arg(static_cast<int>(std::round(alt / 100.0))).arg(static_cast<int>(std::round(alt))).arg(envStatus);
    html += QString("<li><b>Outside Air Temp (SAT):</b> %1 °C (ISA %2 °C)</li>")
        .arg(atmo.actual_temp_c, 0, 'f', 1).arg(formatSigned(deltaIsa, 1));
    html += QString("<li><b>Total Air Temp (TAT):</b> %1 °C (Ram Rise: %2 °C)</li>")
        .arg(aero.tat_c, 0, 'f', 1).arg(formatSigned(aero.ram_rise_c, 1));
    html += QString("<li><b>Pressure / Density Ratio:</b> P = %1 hPa | σ = %2 | <b>Speed of Sound:</b> %3 KT</li>")
        .arg(atmo.pressure_hpa, 0, 'f', 1).arg(atmo.density_ratio_sigma, 0, 'f', 4).arg(aero.speed_of_sound_kts, 0, 'f', 1);
    html += "</ul>";

    html += "<h3 style='color: #ffaa00;'>2. Airspeed &amp; Aerodynamic Calibration</h3><ul>";
    html += QString("<li><b>CAS / EAS / TAS:</b> %1 KT / %2 KT / %3 KT</li>")
        .arg(aero.cas_kts, 0, 'f', 1).arg(aero.eas_kts, 0, 'f', 1).arg(aero.tas_kts, 0, 'f', 1);
    html += QString("<li><b>Mach Number:</b> M %1 | <b>Comp. Error:</b> %2 KT (f = %3)</li>")
        .arg(aero.mach, 0, 'f', 3).arg(formatSigned(aero.compressibility_error_kts, 1)).arg(aero.compressibility_factor_fc, 0, 'f', 3);
    html += QString("<li><b>Crossover / Coffin Corner:</b> FL%1 / FL%2</li>")
        .arg(static_cast<int>(std::round(opState.crossover_alt_ft / 100.0)))
        .arg(static_cast<int>(std::round(opState.coffin_corner_alt_ft / 100.0)));
    html += "</ul>";

    html += "<h3 style='color: #00d2ff;'>3. Wind Triangle &amp; TVMDC Navigation (Wind Tab)</h3><ul>";
    if (nav.valid) {
        html += QString("<li><b>True Course (TC):</b> %1 | <b>TAS:</b> %2 KT | <b>True Heading (TH):</b> %3 (WCA %4°)</li>")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(tc)))
            .arg(wtTas, 0, 'f', 1)
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(nav.true_heading_deg)))
            .arg(formatSigned(nav.wind_correction_angle_deg, 1));
        html += QString("<li><b>Magnetic Heading (MH):</b> %1 (Var %2°) | <b>Steer Compass (CH):</b> %3 (Dev %4°)</li>")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(nav.magnetic_heading_deg)))
            .arg(formatSigned(nav.magnetic_variation_deg, 1))
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(nav.compass_heading_deg)))
            .arg(formatSigned(nav.compass_deviation_deg, 1));
        html += QString("<li><b>Winds Aloft:</b> %1 @ %2 KT | <b>Ground Speed:</b> %3 KT (%4 %5 KT, %6 %7 KT)</li>")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(wdir)))
            .arg(wspd, 0, 'f', 1)
            .arg(nav.ground_speed_kts, 0, 'f', 1)
            .arg(nav.headwind_kts >= 0.0 ? "HW" : "TW").arg(std::abs(nav.headwind_kts), 0, 'f', 1)
            .arg(nav.crosswind_kts >= 0.0 ? "R-XW" : "L-XW").arg(std::abs(nav.crosswind_kts), 0, 'f', 1);
    } else {
        html += QString("<li><b>True Course:</b> %1 | <b>TAS:</b> %2 KT | <b>Status:</b> <span style='color:#ff4444;'>%3</span></li>")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(tc)))
            .arg(wtTas, 0, 'f', 1)
            .arg(QString::fromStdString(nav.error_message));
    }
    html += "</ul>";

    html += "<h3 style='color: #00ff9d;'>4. Flight Planning &amp; Fuel (Flight Plan Tab)</h3><ul>";
    html += QString("<li><b>Leg Distance:</b> %1 NM @ <b>GS %2 KT</b> | <b>ETE:</b> %3</li>")
        .arg(dist, 0, 'f', 1).arg(fpGs, 0, 'f', 1)
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(fuel.leg_time_minutes)));
    html += QString("<li><b>Trip Burn:</b> %1 %2 | <b>%3-min Reserve:</b> %4 %2 | <b>Total Required:</b> %5 %2</li>")
        .arg(fuel.leg_fuel_used, 0, 'f', 1).arg(unit)
        .arg(static_cast<int>(resMins)).arg(fuel.reserve_fuel, 0, 'f', 1)
        .arg(fuel.total_fuel_required, 0, 'f', 1);
    html += QString("<li><b>Remaining at Dest:</b> %1 %2 (%3) | <b>Endurance:</b> %4 | <b>Safe Range:</b> %5 NM</li>")
        .arg(fuel.remaining_fuel, 0, 'f', 1).arg(unit)
        .arg(fuel.is_fuel_sufficient ? (fuel.is_reserve_violated ? "<span style='color:#ffaa00;'>RESERVE VIOLATED</span>" : "SUFFICIENT") : "<span style='color:#ff4444;'>EXHAUSTED</span>")
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(fuel.endurance_minutes)))
        .arg(fuel.safe_range_nm, 0, 'f', 0);
    html += "</ul>";

    html += "<h3 style='color: #d090ff;'>5. Altimetry, Vertical Profile, Runway &amp; Holding</h3><ul>";
    html += QString("<li><b>Field/Flight Altimetry:</b> Ind %1 ft | PA %2 ft | DA %3 ft | Est True %4 ft</li>")
        .arg(static_cast<int>(std::round(indAlt)))
        .arg(static_cast<int>(std::round(altPa)))
        .arg(static_cast<int>(std::round(altDa)))
        .arg(static_cast<int>(std::round(altTrue)));
    html += QString("<li><b>Vertical Profile (%1):</b> %2 ft → %3 ft @ %4 FPM (%5 KT GS) = <b>%6 NM</b> (%7, %8°)</li>")
        .arg(cd.is_level ? "Level" : (cd.is_climb ? "Climb" : "Descent"))
        .arg(static_cast<int>(std::round(cd.initial_alt_ft)))
        .arg(static_cast<int>(std::round(cd.target_alt_ft)))
        .arg(static_cast<int>(std::round(cd.vertical_speed_fpm)))
        .arg(cd.ground_speed_kts, 0, 'f', 0)
        .arg(cd.distance_nm, 0, 'f', 1)
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(cd.time_minutes)))
        .arg(cd.flight_path_angle_deg, 0, 'f', 2);

    const double peakXw = std::max(rwy.crosswind_kts, rwy.crosswind_gust_kts);
    html += QString("<li><b>Runway %1 (%2°):</b> %3 %4 kt (Gust %5 kt) vs %6 kt limit — %7</li>")
        .arg(rwy.runway_number, 2, 10, QChar('0'))
        .arg(static_cast<int>(rwy.runway_heading_deg), 3, 10, QChar('0'))
        .arg(rwy.is_left_crosswind ? "Left XW" : "Right XW")
        .arg(rwy.crosswind_kts, 0, 'f', 1)
        .arg(rwy.crosswind_gust_kts, 0, 'f', 1)
        .arg(rwyLimit, 0, 'f', 0)
        .arg(peakXw > rwyLimit ? "<span style='color:#ff4444;'>EXCEEDED</span>" : "WITHIN LIMIT");
    html += QString("<li><b>Holding Entry:</b> Inbound %1 (%2) | Heading %3 → <b>%4</b></li>")
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(hold.inbound_course_deg)))
        .arg(hold.is_standard_right ? "Right Turns" : "Left Turns")
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(hold.aircraft_heading_deg)))
        .arg(QString::fromStdString(hold.entry_name));
    html += "</ul>";

    if (m_briefingText) {
        m_briefingText->setHtml(html);
    }
    if (switchToTab && m_tabs) {
        m_tabs->setCurrentIndex(8);
    }
}
