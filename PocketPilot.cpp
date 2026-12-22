#include "PocketPilot.h"

#include "Tabs/HighAltitudeTab.h"
#include "Tabs/WindNavTab.h"
#include "Tabs/AltimetryTab.h"
#include "Tabs/AirspeedLabTab.h"
#include "Tabs/FlightPlanTab.h"
#include "Tabs/ClimbDescentTab.h"
#include "Tabs/E6BWheelTab.h"
#include "Tabs/RunwayHoldTab.h"
#include "Tabs/ConverterLogTab.h"
#include "Tabs/UiHelpers.h"

#include "AeroCore/AtmosphereModel.h"
#include "AeroCore/NavigationCore.h"
#include "AeroCore/Version.h"

#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTabBar>
#include <QtWidgets/QVBoxLayout>
#include <QtGui/QCloseEvent>
#include <QtGui/QHoverEvent>
#include <QtGui/QIcon>
#include <QtGui/QMouseEvent>
#include <QtGui/QPixmap>
#include <QtCore/QDateTime>
#include <QtCore/QEvent>
#include <QtCore/QScopedValueRollback>
#include <QtCore/QSettings>
#include <QtCore/QSignalBlocker>
#include <algorithm>
#include <cmath>

PocketPilot::PocketPilot(QWidget* parent)
    : QMainWindow(parent)
{
    m_presets = AeroCore::FlightEnvelope::getPresets();
    if (!m_presets.empty()) {
        const size_t defaultIdx = std::min<size_t>(3, m_presets.size() - 1);
        m_activeProfile = m_presets[defaultIdx];
    }

    setupUI();
    setupStyling();
    {
        QScopedValueRollback<bool> guard(m_suppressLiveBriefing, true);
        populateProfiles();
        loadSettings();
    }
    updateBriefingHeaderButton();
    generateFlightBriefing();
}

PocketPilot::~PocketPilot() = default;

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
            font-size: 9.5pt;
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
            font-size: 9pt;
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
        QDoubleSpinBox:disabled, QSpinBox:disabled {
            color: #5e7087;
            background-color: #141923;
            border-color: #222c3c;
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
        QPushButton#primaryActionBtn:disabled {
            background-color: #16242f;
            color: #00ffc8;
            border: 1px solid #1f5c52;
        }
        QPushButton#subtleHeaderBtn {
            background-color: #18202c;
            color: #9cb2cc;
            border: 1px solid #2b384b;
            border-radius: 4px;
            padding: 5px 10px;
            font-weight: bold;
            font-size: 8.5pt;
        }
        QPushButton#subtleHeaderBtn:hover {
            border-color: #00d2ff;
            color: #dce4f0;
            background-color: #202a3a;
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
    setStyleSheet(style);
}

void PocketPilot::setupUI()
{
    setWindowTitle("PocketPilot — Advanced E6-B Aviation & High-Altitude Flight Suite");
    setWindowIcon(QIcon(":/resources/app_icon.png"));
    resize(1300, 880);
    setMinimumSize(1040, 720);

    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(12, 10, 12, 8);
    mainLayout->setSpacing(8);

    // Top Header / Profile Bar
    QHBoxLayout* headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(8);

    QLabel* iconLabel = new QLabel(this);
    QPixmap iconPix(":/resources/app_icon.png");
    if (!iconPix.isNull()) {
        iconLabel->setPixmap(iconPix.scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    headerLayout->addWidget(iconLabel);

    QLabel* appLogo = new QLabel("POCKETPILOT", this);
    appLogo->setStyleSheet("color: #00d2ff; font-size: 13.5pt; font-weight: bold; letter-spacing: 1.5px;");
    headerLayout->addWidget(appLogo);

    headerLayout->addSpacing(10);

    QLabel* profLabel = new QLabel("Aircraft Profile:", this);
    profLabel->setStyleSheet("font-weight: bold; color: #8fa0b5;");
    headerLayout->addWidget(profLabel);

    m_profileCombo = new QComboBox(this);
    m_profileCombo->setMinimumWidth(220);
    connect(m_profileCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PocketPilot::onProfileSelected);
    headerLayout->addWidget(m_profileCombo);

    m_aircraftInfoBadge = new QLabel(this);
    m_aircraftInfoBadge->setStyleSheet("background-color: #1c2432; color: #00ffc8; padding: 4px 10px; border-radius: 4px; font-weight: bold; border: 1px solid #2a374a;");
    headerLayout->addWidget(m_aircraftInfoBadge);

    headerLayout->addStretch();

    QPushButton* resetBtn = new QPushButton("Reset Defaults", this);
    resetBtn->setObjectName("subtleHeaderBtn");
    resetBtn->setToolTip("Reset all tabs to default values for the selected aircraft profile");
    connect(resetBtn, &QPushButton::clicked, this, &PocketPilot::onResetDefaults);
    headerLayout->addWidget(resetBtn);

    QPushButton* infoBtn = new QPushButton("Reference Notice", this);
    infoBtn->setObjectName("subtleHeaderBtn");
    infoBtn->setToolTip("View non-certified aviation reference & modeling disclaimer");
    connect(infoBtn, &QPushButton::clicked, this, &PocketPilot::onShowDisclaimerDialog);
    headerLayout->addWidget(infoBtn);

    m_briefingBtnIconNormal = AviationIcons::themedSvgIcon(":/resources/icons/action_briefing.svg", "#0F141D", "#0F141D");
    m_briefingBtnIconActive = AviationIcons::themedSvgIcon(":/resources/icons/action_briefing.svg", "#00FFC8", "#00FFC8");

    m_briefingBtn = new QPushButton("View Briefing", this);
    m_briefingBtn->setObjectName("primaryActionBtn");
    m_briefingBtn->setMinimumWidth(148);
    m_briefingBtn->setToolTip("Open the live Flight Briefing & Log tab");
    m_briefingBtn->setIcon(m_briefingBtnIconNormal);
    m_briefingBtn->setIconSize(QSize(16, 16));
    connect(m_briefingBtn, &QPushButton::clicked, this, &PocketPilot::onViewFlightBriefing);
    headerLayout->addWidget(m_briefingBtn);

    mainLayout->addLayout(headerLayout);

    // Instantiate Modular Tabs
    m_highAltTab = new HighAltitudeTab(this);
    m_windNavTab = new WindNavTab(this);
    m_altimetryTab = new AltimetryTab(this);
    m_airspeedLabTab = new AirspeedLabTab(this);
    m_flightPlanTab = new FlightPlanTab(this);
    m_climbDescentTab = new ClimbDescentTab(this);
    m_e6bWheelTab = new E6BWheelTab(this);
    m_runwayHoldTab = new RunwayHoldTab(this);
    m_converterLogTab = new ConverterLogTab(this);

    // Cross-Tab Providers & Synchronizations
    m_windNavTab->setHighAltTasProvider([this]() {
        return m_highAltTab ? m_highAltTab->lastAirspeedState().tas_kts : 0.0;
    });
    m_airspeedLabTab->setHighAltStateProvider([this]() {
        AirspeedLabTab::HighAltSyncState st;
        if (m_highAltTab) {
            const auto& aero = m_highAltTab->lastAirspeedState();
            st.cas_kts = aero.cas_kts;
            st.alt_ft = m_highAltTab->altitudeFt();
            st.oat_c = aero.sat_c;
        }
        return st;
    });
    auto windGsProvider = [this]() {
        if (!m_windNavTab) return 0.0;
        const auto nav = m_windNavTab->currentWindResult();
        return nav.valid ? nav.ground_speed_kts : 0.0;
    };
    m_flightPlanTab->setWindGsProvider(windGsProvider);
    m_climbDescentTab->setWindGsProvider(windGsProvider);

    connect(m_highAltTab, &HighAltitudeTab::probeRecoveryChanged, this, [this](double r) {
        if (m_airspeedLabTab) m_airspeedLabTab->setProbeRecovery(r, false);
    });
    connect(m_airspeedLabTab, &AirspeedLabTab::probeRecoveryChanged, this, [this](double r) {
        if (m_highAltTab) m_highAltTab->setProbeRecovery(r, false);
    });
    connect(m_converterLogTab, &ConverterLogTab::briefingSyncRequested, this, [this]() {
        generateFlightBriefing();
    });

    auto onBriefingSourceChanged = [this]() {
        if (m_tabs && m_tabs->currentIndex() == BRIEFING_TAB_INDEX) {
            generateFlightBriefing();
        }
    };
    connect(m_highAltTab, &HighAltitudeTab::stateChanged, this, onBriefingSourceChanged);
    connect(m_windNavTab, &WindNavTab::stateChanged, this, onBriefingSourceChanged);
    connect(m_altimetryTab, &AltimetryTab::stateChanged, this, onBriefingSourceChanged);
    connect(m_flightPlanTab, &FlightPlanTab::stateChanged, this, onBriefingSourceChanged);
    connect(m_climbDescentTab, &ClimbDescentTab::stateChanged, this, onBriefingSourceChanged);
    connect(m_runwayHoldTab, &RunwayHoldTab::stateChanged, this, onBriefingSourceChanged);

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
        { m_highAltTab,      "High-Altitude && Aero", ":/resources/icons/tab_high_altitude.svg" },
        { m_windNavTab,      "Wind && Navigation",    ":/resources/icons/tab_wind_nav.svg" },
        { m_altimetryTab,    "Altimetry && DA",       ":/resources/icons/tab_altimetry.svg" },
        { m_airspeedLabTab,  "Airspeed Lab",          ":/resources/icons/tab_airspeed.svg" },
        { m_flightPlanTab,   "Flight && Fuel Plan",   ":/resources/icons/tab_flight_plan.svg" },
        { m_climbDescentTab, "Climb && Descent",      ":/resources/icons/tab_climb_descent.svg" },
        { m_e6bWheelTab,     "E6-B Wheel",            ":/resources/icons/tab_e6b_wheel.svg" },
        { m_runwayHoldTab,   "Runway && Hold",        ":/resources/icons/tab_runway_hold.svg" },
        { m_converterLogTab, "Converter && Log",      ":/resources/icons/tab_converter_log.svg" }
    };

    m_tabIcons.clear();
    m_tabIcons.reserve(sizeof(tabDefs) / sizeof(tabDefs[0]));
    for (const auto& def : tabDefs) {
        m_tabIcons.push_back(AviationIcons::makeTabIconSet(QString::fromLatin1(def.iconPath)));
        m_tabs->addTab(def.page, m_tabIcons.back().normal, QString::fromLatin1(def.label));
    }

    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) {
        updateTabIcons();
        updateBriefingHeaderButton();
        // Keep Tab 9's live briefing synced on entry without redundant rebuilds
        if (index == BRIEFING_TAB_INDEX) {
            generateFlightBriefing();
        }
    });
    updateTabIcons();
    updateBriefingHeaderButton();

    mainLayout->addWidget(m_tabs, 1);

    // Subtle Persistent Operational Reference Footer
    QLabel* disclaimerBar = new QLabel(
        "Reference & training tool only — NOT certified for primary flight navigation. "
        "Aircraft profiles reflect nominal mid-cruise weights; verify all performance against approved AFM/POH/FCOM.",
        this);
    disclaimerBar->setStyleSheet("color: #6b7d94; font-size: 8pt; padding: 1px 4px;");
    disclaimerBar->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(disclaimerBar);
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

void PocketPilot::updateBriefingHeaderButton()
{
    if (!m_briefingBtn || !m_tabs) return;
    const bool onBriefingTab = (m_tabs->currentIndex() == BRIEFING_TAB_INDEX);
    m_briefingBtn->setEnabled(!onBriefingTab);
    m_briefingBtn->setText(onBriefingTab ? "Briefing Active" : "View Briefing");
    m_briefingBtn->setIcon(onBriefingTab ? m_briefingBtnIconActive : m_briefingBtnIconNormal);
    m_briefingBtn->setToolTip(onBriefingTab
        ? "Live Flight Briefing is open and updates automatically"
        : "Open the live Flight Briefing & Log tab");
}

void PocketPilot::updateAircraftBadge()
{
    if (!m_aircraftInfoBadge) return;
    QString badge;
    if (!m_activeProfile.has_mach_limit || m_activeProfile.is_piston) {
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
}

bool PocketPilot::eventFilter(QObject* watched, QEvent* event)
{
    if (m_tabs && watched == m_tabs->tabBar()) {
        QTabBar* bar = m_tabs->tabBar();
        int nextHovered = m_hoveredTabIndex;
        if (event->type() == QEvent::MouseMove) {
            auto* me = static_cast<QMouseEvent*>(event);
            nextHovered = bar->tabAt(me->position().toPoint());
        } else if (event->type() == QEvent::HoverMove) {
            auto* he = static_cast<QHoverEvent*>(event);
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

void PocketPilot::closeEvent(QCloseEvent* event)
{
    saveSettings();
    QMainWindow::closeEvent(event);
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
    updateAircraftBadge();

    {
        QScopedValueRollback<bool> guard(m_suppressLiveBriefing, true);
        if (m_highAltTab) m_highAltTab->setAircraftProfile(m_activeProfile);
        if (m_flightPlanTab) m_flightPlanTab->setAircraftProfile(m_activeProfile, true);
        if (m_climbDescentTab) m_climbDescentTab->setAircraftProfile(m_activeProfile, true);
    }

    if (m_tabs && m_tabs->currentIndex() == BRIEFING_TAB_INDEX) {
        generateFlightBriefing();
    }
}

void PocketPilot::onResetDefaults()
{
    {
        QScopedValueRollback<bool> guard(m_suppressLiveBriefing, true);
        if (m_highAltTab) m_highAltTab->resetDefaults(m_activeProfile);
        if (m_windNavTab) m_windNavTab->resetDefaults();
        if (m_altimetryTab) m_altimetryTab->resetDefaults();
        if (m_airspeedLabTab) m_airspeedLabTab->resetDefaults();
        if (m_flightPlanTab) m_flightPlanTab->resetDefaults(m_activeProfile);
        if (m_climbDescentTab) m_climbDescentTab->resetDefaults(m_activeProfile);
        if (m_e6bWheelTab) m_e6bWheelTab->resetDefaults();
        if (m_runwayHoldTab) m_runwayHoldTab->resetDefaults();
        if (m_converterLogTab) m_converterLogTab->resetDefaults();
    }
    generateFlightBriefing();
}

void PocketPilot::onShowDisclaimerDialog()
{
    const QString ver = QCoreApplication::applicationVersion().isEmpty()
        ? QStringLiteral(POCKETPILOT_VERSION_STR)
        : QCoreApplication::applicationVersion();
    QMessageBox::information(
        this,
        "PocketPilot — Operational Reference Notice",
        QString("<b>PocketPilot v%1</b><br/><br/>").arg(ver.toHtmlEscaped()) +
        "PocketPilot is an engineering, training, and flight-planning reference workbench. "
        "It is <b>not certified by the FAA, EASA, or any aviation authority</b> for primary flight navigation or operational dispatch.<br/><br/>"
        "<b>Modeling Assumptions:</b>"
        "<ul>"
        "<li>Atmosphere follows ICAO Doc 7488 / USSA-1976 (0–32 km geopotential domain).</li>"
        "<li>True Altitude uses ICAO Doc 8168 (PANS-OPS) hydrostatic integration from the configured QNH station elevation, with classic E6-B ratio shown for reference.</li>"
        "<li>Aircraft profile stall speeds, fuel burn, and ceilings represent nominal mid-cruise weights (actual aircraft limits vary with gross weight, CG, and configuration).</li>"
        "<li>High-altitude buffet margin models transonic C<sub>L,max</sub>(M) degradation at the selected load factor (default 1.3g).</li>"
        "</ul>"
        "Always verify operational performance against the aircraft's approved AFM, POH, or FCOM.<br/><br/>"
        "Licensed under the <b>GNU General Public License v3.0 (GPL-3.0)</b>. Provided without warranty of any kind.");
}

void PocketPilot::onViewFlightBriefing()
{
    if (m_tabs && m_tabs->currentIndex() != BRIEFING_TAB_INDEX) {
        // Switching to Tab 9 triggers currentChanged -> generateFlightBriefing() exactly once
        m_tabs->setCurrentIndex(BRIEFING_TAB_INDEX);
    } else {
        generateFlightBriefing();
    }
}

void PocketPilot::generateFlightBriefing()
{
    if (m_suppressLiveBriefing) {
        return;
    }
    if (!m_highAltTab || !m_windNavTab || !m_altimetryTab || !m_flightPlanTab || !m_climbDescentTab || !m_runwayHoldTab || !m_converterLogTab) {
        return;
    }

    const double alt = m_highAltTab->altitudeFt();
    const double deltaIsa = m_highAltTab->deltaIsaC();
    const double loadFactor = m_highAltTab->loadFactorG();
    const auto& aero = m_highAltTab->lastAirspeedState();
    const auto& opState = m_highAltTab->lastOperatingState();
    const auto atmo = AeroCore::AtmosphereModel::calculate(alt, deltaIsa);

    const auto nav = m_windNavTab->currentWindResult();
    const double tc = m_windNavTab->trueCourseDeg();
    const double wtTas = m_windNavTab->tasKts();
    const double wdir = m_windNavTab->windDirDeg();
    const double wspd = m_windNavTab->windSpeedKts();

    const double dist = m_flightPlanTab->legDistanceNm();
    const double fpGs = m_flightPlanTab->groundSpeedKts();
    const double resMins = m_flightPlanTab->reserveMinutes();
    const auto fuel = m_flightPlanTab->currentFuelPlan();

    const double indAlt = m_altimetryTab->indicatedAltFt();
    const double stElev = m_altimetryTab->stationElevFt();
    const double altPa = m_altimetryTab->pressureAltFt();
    const double altDa = m_altimetryTab->densityAltFt();
    const double altTrueIcao = m_altimetryTab->trueAltIcaoFt();
    const double altTrueE6B = m_altimetryTab->trueAltE6BFt();

    const auto cd = m_climbDescentTab->currentResult();
    const auto rwy = m_runwayHoldTab->currentRunwayResult();
    const double rwyLimit = m_runwayHoldTab->maxCrosswindLimit();
    const auto hold = m_runwayHoldTab->currentHoldingResult();

    const QString unit = m_activeProfile.is_pph ? "lbs" : "gal";

    QString envStatus = "NORMAL ENVELOPE";
    if (opState.is_above_coffin_corner) envStatus = "<span style='color:#ff4444;'>ABOVE COFFIN CORNER</span>";
    else if (opState.is_in_stall) envStatus = (loadFactor > 1.05)
        ? "<span style='color:#ff4444;'>LOW-SPEED BUFFET</span>"
        : "<span style='color:#ff4444;'>STALL REGIME</span>";
    else if (opState.is_overspeed) envStatus = "<span style='color:#ff4444;'>OVERSPEED</span>";
    else if (opState.is_coffin_corner_warning) envStatus = "<span style='color:#ffaa00;'>COFFIN CORNER CAUTION</span>";

    const QDateTime nowUtc = QDateTime::currentDateTimeUtc();

    QString html;
    html += "<h2 style='color: #00d2ff;'>✈ POCKETPILOT FLIGHT BRIEFING</h2>";
    html += QString("<p><b>Live Updated:</b> %1 UTC | <b>Aircraft:</b> %2 (%3)</p>")
        .arg(nowUtc.toString("yyyy-MM-dd HH:mm:ss"))
        .arg(QString::fromStdString(m_activeProfile.name).toHtmlEscaped())
        .arg(QString::fromStdString(m_activeProfile.category).toHtmlEscaped());
    html += "<hr style='border: 1px solid #283344;'/>";

    html += "<h3 style='color: #00ffc8;'>1. Atmospheric &amp; High-Altitude State</h3><ul>";
    html += QString("<li><b>Flight Level:</b> FL%1 (%2 ft) | <b>Envelope (%3g):</b> %4</li>")
        .arg(static_cast<int>(std::round(alt / 100.0)))
        .arg(static_cast<int>(std::round(alt)))
        .arg(loadFactor, 0, 'f', 1)
        .arg(envStatus);
    html += QString("<li><b>Outside Air Temp (SAT):</b> %1 °C (ISA %2 °C)</li>")
        .arg(atmo.actual_temp_c, 0, 'f', 1).arg(UiHelpers::formatSigned(deltaIsa, 1));
    html += QString("<li><b>Total Air Temp (TAT):</b> %1 °C (Ram Rise: %2 °C, r=%3)</li>")
        .arg(aero.tat_c, 0, 'f', 1)
        .arg(UiHelpers::formatSigned(aero.ram_rise_c, 1))
        .arg(m_highAltTab->probeRecovery(), 0, 'f', 2);
    html += QString("<li><b>Pressure / Density Ratio:</b> P = %1 hPa | σ = %2 | <b>Speed of Sound:</b> %3 KT</li>")
        .arg(atmo.pressure_hpa, 0, 'f', 1).arg(atmo.density_ratio_sigma, 0, 'f', 4).arg(aero.speed_of_sound_kts, 0, 'f', 1);
    html += "</ul>";

    html += "<h3 style='color: #ffaa00;'>2. Airspeed &amp; Aerodynamic Calibration</h3><ul>";
    html += QString("<li><b>CAS / EAS / TAS:</b> %1 KT / %2 KT / %3 KT</li>")
        .arg(aero.cas_kts, 0, 'f', 1).arg(aero.eas_kts, 0, 'f', 1).arg(aero.tas_kts, 0, 'f', 1);
    html += QString("<li><b>Mach Number:</b> M %1 | <b>Comp. Error:</b> %2 KT (f = %3)</li>")
        .arg(aero.mach, 0, 'f', 3).arg(UiHelpers::formatSigned(aero.compressibility_error_kts, 1)).arg(aero.compressibility_factor_fc, 0, 'f', 3);
    if (opState.has_coffin_corner) {
        html += QString("<li><b>Crossover / %1g Coffin Corner:</b> FL%2 / FL%3 (C<sub>L,max</sub> ratio: %4)</li>")
            .arg(loadFactor, 0, 'f', 1)
            .arg(static_cast<int>(std::round(opState.crossover_alt_ft / 100.0)))
            .arg(static_cast<int>(std::round(opState.coffin_corner_alt_ft / 100.0)))
            .arg(opState.cl_max_ratio, 0, 'f', 2);
    } else {
        html += QString("<li><b>Airspeed Limit:</b> VNE %1 KT CAS (Non-Mach-limited VNE profile)</li>")
            .arg(static_cast<int>(m_activeProfile.vmo_kts));
    }
    html += "</ul>";

    html += "<h3 style='color: #00d2ff;'>3. Wind Triangle &amp; TVMDC Navigation (Wind Tab)</h3><ul>";
    if (nav.valid) {
        html += QString("<li><b>True Course (TC):</b> %1 | <b>TAS:</b> %2 KT | <b>True Heading (TH):</b> %3 (WCA %4°)</li>")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(tc)))
            .arg(wtTas, 0, 'f', 1)
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(nav.true_heading_deg)))
            .arg(UiHelpers::formatSigned(nav.wind_correction_angle_deg, 1));
        html += QString("<li><b>Magnetic Heading (MH):</b> %1 (Var %2) | <b>Steer Compass (CH):</b> %3 (Dev %4)</li>")
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(nav.magnetic_heading_deg)))
            .arg(QString::fromStdString(nav.variation_str))
            .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(nav.compass_heading_deg)))
            .arg(QString::fromStdString(nav.deviation_str));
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
        .arg(static_cast<int>(std::round(resMins))).arg(fuel.reserve_fuel, 0, 'f', 1)
        .arg(fuel.total_fuel_required, 0, 'f', 1);
    html += QString("<li><b>Remaining at Dest:</b> %1 %2 (%3) | <b>Endurance:</b> %4 | <b>Safe Range:</b> %5 NM</li>")
        .arg(fuel.remaining_fuel, 0, 'f', 1).arg(unit)
        .arg(fuel.is_fuel_sufficient ? (fuel.is_reserve_violated ? "<span style='color:#ffaa00;'>RESERVE VIOLATED</span>" : "SUFFICIENT") : "<span style='color:#ff4444;'>EXHAUSTED</span>")
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(fuel.endurance_minutes)))
        .arg(fuel.safe_range_nm, 0, 'f', 0);
    html += "</ul>";

    html += "<h3 style='color: #d090ff;'>5. Altimetry, Vertical Profile, Runway &amp; Holding</h3><ul>";
    html += QString("<li><b>Altimetry (Station %1 ft):</b> Ind %2 ft | PA %3 ft | DA %4 ft | <b>ICAO True %5 ft</b> (E6-B ref %6 ft)</li>")
        .arg(static_cast<int>(std::round(stElev)))
        .arg(static_cast<int>(std::round(indAlt)))
        .arg(static_cast<int>(std::round(altPa)))
        .arg(static_cast<int>(std::round(altDa)))
        .arg(static_cast<int>(std::round(altTrueIcao)))
        .arg(static_cast<int>(std::round(altTrueE6B)));

    const QString signedFpa = cd.is_level
        ? QString("0.00°")
        : QString("%1%2°").arg(cd.is_climb ? "+" : "-").arg(cd.flight_path_angle_deg, 0, 'f', 2);
    html += QString("<li><b>Vertical Profile (%1):</b> %2 ft → %3 ft @ %4 FPM (%5 KT Avg GS) = <b>%6 NM</b> (%7, γ %8)</li>")
        .arg(cd.is_level ? "Level" : (cd.is_climb ? "Climb" : "Descent"))
        .arg(static_cast<int>(std::round(cd.initial_alt_ft)))
        .arg(static_cast<int>(std::round(cd.target_alt_ft)))
        .arg(static_cast<int>(std::round(cd.vertical_speed_fpm)))
        .arg(cd.ground_speed_kts, 0, 'f', 0)
        .arg(cd.distance_nm, 0, 'f', 1)
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatTime(cd.time_minutes)))
        .arg(signedFpa);

    const double peakXw = rwy.has_gust ? std::max(rwy.crosswind_kts, rwy.crosswind_gust_kts) : rwy.crosswind_kts;
    const QString gustPart = rwy.has_gust
        ? QString(" (Gust %1 kt)").arg(rwy.crosswind_gust_kts, 0, 'f', 1)
        : QString();
    html += QString("<li><b>Runway %1 (%2):</b> %3 %4 kt%5 vs %6 kt limit — %7</li>")
        .arg(rwy.runway_number, 2, 10, QChar('0'))
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(rwy.runway_heading_deg)))
        .arg(rwy.is_left_crosswind ? "Left XW" : "Right XW")
        .arg(rwy.crosswind_kts, 0, 'f', 1)
        .arg(gustPart)
        .arg(rwyLimit, 0, 'f', 0)
        .arg(peakXw > rwyLimit ? "<span style='color:#ff4444;'>EXCEEDED</span>" : "WITHIN LIMIT");

    html += QString("<li><b>Holding Entry:</b> Inbound %1 (%2) | Heading %3 → <b>%4</b></li>")
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(hold.inbound_course_deg)))
        .arg(hold.is_standard_right ? "Right Turns" : "Left Turns")
        .arg(QString::fromStdString(AeroCore::NavigationCore::formatHeading(hold.aircraft_heading_deg)))
        .arg(QString::fromStdString(hold.entry_name));
    html += "</ul>";

    html += "<hr style='border: 1px solid #283344;'/>";
    html += "<p style='color: #7d90a8; font-size: 8.5pt;'><i>Reference &amp; training computation only — not certified for primary flight navigation. Verify all limits and performance against approved AFM/POH/FCOM documentation.</i></p>";

    m_converterLogTab->setBriefingHtml(html, nowUtc);
}

void PocketPilot::loadSettings()
{
    QSettings settings;

    if (settings.contains("window/geometry")) {
        restoreGeometry(settings.value("window/geometry").toByteArray());
    }

    if (!settings.contains("profileIndex")) {
        return;
    }

    const int profileIdx = std::clamp(settings.value("profileIndex", 3).toInt(), 0, static_cast<int>(m_presets.size()) - 1);
    {
        QSignalBlocker b(m_profileCombo);
        m_profileCombo->setCurrentIndex(profileIdx);
    }
    m_activeProfile = m_presets[static_cast<size_t>(profileIdx)];
    updateAircraftBadge();

    const double savedRecovery = settings.value("highAlt/probeRecovery", 0.98).toDouble();

    if (m_highAltTab) {
        m_highAltTab->setAircraftProfile(m_activeProfile);
        m_highAltTab->restoreState(
            settings.value("highAlt/altitudeFt", m_activeProfile.typical_cruise_alt_ft).toDouble(),
            settings.value("highAlt/speedMode", 0).toInt(),
            settings.value("highAlt/speedVal", 280.0).toDouble(),
            settings.value("highAlt/deltaIsa", 0.0).toDouble(),
            savedRecovery,
            settings.value("highAlt/loadFactorG", AeroCore::FlightEnvelope::DEFAULT_LOAD_FACTOR_G).toDouble(),
            settings.value("highAlt/showTextbookOverlay", false).toBool());
    }

    if (m_airspeedLabTab) {
        if (settings.contains("airspeedLab/cas")) {
            m_airspeedLabTab->restoreState(
                settings.value("airspeedLab/cas", 280.0).toDouble(),
                settings.value("airspeedLab/altitudeFt", 35000.0).toDouble(),
                settings.value("airspeedLab/oatC", -54.3).toDouble(),
                savedRecovery);
        } else {
            m_airspeedLabTab->setProbeRecovery(savedRecovery, false);
        }
    }

    if (m_windNavTab) {
        m_windNavTab->restoreState(
            settings.value("wind/trueCourse", 90.0).toDouble(),
            settings.value("wind/tas", 150.0).toDouble(),
            settings.value("wind/dir", 45.0).toDouble(),
            settings.value("wind/speed", 30.0).toDouble(),
            settings.value("wind/magVar", 0.0).toDouble(),
            settings.value("wind/useDev", true).toBool());
        if (settings.contains("wind/invCourse")) {
            m_windNavTab->restoreSecondaryState(
                settings.value("wind/invCourse", 90.0).toDouble(),
                settings.value("wind/invHeading", 82.0).toDouble(),
                settings.value("wind/invTas", 150.0).toDouble(),
                settings.value("wind/invGs", 127.0).toDouble(),
                settings.value("wind/ocDistFlown", 30.0).toDouble(),
                settings.value("wind/ocDistOff", 3.0).toDouble(),
                settings.value("wind/ocDistRem", 120.0).toDouble(),
                settings.value("wind/ocCurHeading", 90.0).toDouble(),
                settings.value("wind/ocIsRight", true).toBool());
        }
    }

    if (m_altimetryTab) {
        m_altimetryTab->restoreState(
            settings.value("altimetry/indAltFt", 5000.0).toDouble(),
            settings.value("altimetry/stationElevFt", 0.0).toDouble(),
            settings.value("altimetry/pressurePa", AeroCore::AtmosphereModel::P0_PA).toDouble(),
            settings.value("altimetry/oatC", 25.0).toDouble());
    }

    if (m_flightPlanTab) {
        m_flightPlanTab->setAircraftProfile(m_activeProfile, false);
        m_flightPlanTab->restoreState(
            settings.value("flightPlan/distNm", 450.0).toDouble(),
            settings.value("flightPlan/gsKts", 420.0).toDouble(),
            settings.value("flightPlan/fuelFlow", m_activeProfile.fuel_flow_cruise).toDouble(),
            settings.value("flightPlan/fuelOnboard", m_activeProfile.fuel_capacity).toDouble(),
            settings.value("flightPlan/reserveIdx", 0).toInt(),
            settings.value("flightPlan/reserveMin", 45.0).toDouble());
    }

    if (m_climbDescentTab) {
        if (settings.contains("climbDescent/initialAlt")) {
            m_climbDescentTab->restoreState(
                settings.value("climbDescent/initialAlt", m_activeProfile.typical_cruise_alt_ft).toDouble(),
                settings.value("climbDescent/targetAlt", 3000.0).toDouble(),
                settings.value("climbDescent/verticalSpeed", m_activeProfile.descent_rate_fpm).toDouble(),
                settings.value("climbDescent/gsKts", 380.0).toDouble());
        } else {
            m_climbDescentTab->setAircraftProfile(m_activeProfile, true);
        }
    }

    if (m_e6bWheelTab && settings.contains("e6b/rate")) {
        m_e6bWheelTab->restoreState(
            settings.value("e6b/rate", 150.0).toDouble(),
            settings.value("e6b/hairlineOuter", 15.0).toDouble());
    }

    if (m_runwayHoldTab && settings.contains("runwayHold/runwayNumber")) {
        m_runwayHoldTab->restoreState(
            settings.value("runwayHold/runwayNumber", 27).toInt(),
            settings.value("runwayHold/runwayMagHdg", 270.0).toDouble(),
            settings.value("runwayHold/windDir", 300.0).toDouble(),
            settings.value("runwayHold/windSpeed", 18.0).toDouble(),
            settings.value("runwayHold/windGust", 24.0).toDouble(),
            settings.value("runwayHold/maxXwLimit", 20.0).toDouble(),
            settings.value("runwayHold/holdInbound", 180.0).toDouble(),
            settings.value("runwayHold/holdStandardRight", true).toBool(),
            settings.value("runwayHold/holdAcHeading", 360.0).toDouble());
    }

    const int savedTab = settings.value("activeTab", 0).toInt();
    if (m_tabs && savedTab >= 0 && savedTab < m_tabs->count()) {
        m_tabs->setCurrentIndex(savedTab);
    }
}

void PocketPilot::saveSettings() const
{
    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());
    if (m_profileCombo) settings.setValue("profileIndex", m_profileCombo->currentIndex());
    if (m_tabs) settings.setValue("activeTab", m_tabs->currentIndex());

    if (m_highAltTab) {
        settings.setValue("highAlt/altitudeFt", m_highAltTab->altitudeFt());
        settings.setValue("highAlt/speedMode", m_highAltTab->speedModeIndex());
        settings.setValue("highAlt/speedVal", m_highAltTab->speedInputValue());
        settings.setValue("highAlt/deltaIsa", m_highAltTab->deltaIsaC());
        settings.setValue("highAlt/probeRecovery", m_highAltTab->probeRecovery());
        settings.setValue("highAlt/loadFactorG", m_highAltTab->loadFactorG());
        settings.setValue("highAlt/showTextbookOverlay", m_highAltTab->showTextbookOverlay());
    }

    if (m_airspeedLabTab) {
        settings.setValue("airspeedLab/cas", m_airspeedLabTab->casKts());
        settings.setValue("airspeedLab/altitudeFt", m_airspeedLabTab->altitudeFt());
        settings.setValue("airspeedLab/oatC", m_airspeedLabTab->oatC());
    }

    if (m_windNavTab) {
        settings.setValue("wind/trueCourse", m_windNavTab->trueCourseDeg());
        settings.setValue("wind/tas", m_windNavTab->tasKts());
        settings.setValue("wind/dir", m_windNavTab->windDirDeg());
        settings.setValue("wind/speed", m_windNavTab->windSpeedKts());
        settings.setValue("wind/magVar", m_windNavTab->magVarDeg());
        settings.setValue("wind/useDev", m_windNavTab->useDeviationCard());

        settings.setValue("wind/invCourse", m_windNavTab->invCourseDeg());
        settings.setValue("wind/invHeading", m_windNavTab->invHeadingDeg());
        settings.setValue("wind/invTas", m_windNavTab->invTasKts());
        settings.setValue("wind/invGs", m_windNavTab->invGsKts());
        settings.setValue("wind/ocDistFlown", m_windNavTab->ocDistFlownNm());
        settings.setValue("wind/ocDistOff", m_windNavTab->ocDistOffNm());
        settings.setValue("wind/ocDistRem", m_windNavTab->ocDistRemNm());
        settings.setValue("wind/ocCurHeading", m_windNavTab->ocCurrentHeadingDeg());
        settings.setValue("wind/ocIsRight", m_windNavTab->ocIsRightOfCourse());
    }

    if (m_altimetryTab) {
        settings.setValue("altimetry/indAltFt", m_altimetryTab->indicatedAltFt());
        settings.setValue("altimetry/stationElevFt", m_altimetryTab->stationElevFt());
        settings.setValue("altimetry/pressurePa", m_altimetryTab->pressurePa());
        settings.setValue("altimetry/oatC", m_altimetryTab->oatC());
    }

    if (m_flightPlanTab) {
        settings.setValue("flightPlan/distNm", m_flightPlanTab->legDistanceNm());
        settings.setValue("flightPlan/gsKts", m_flightPlanTab->groundSpeedKts());
        settings.setValue("flightPlan/fuelFlow", m_flightPlanTab->fuelFlowRate());
        settings.setValue("flightPlan/fuelOnboard", m_flightPlanTab->fuelOnboard());
        settings.setValue("flightPlan/reserveIdx", m_flightPlanTab->reserveComboIndex());
        settings.setValue("flightPlan/reserveMin", m_flightPlanTab->reserveMinutes());
    }

    if (m_climbDescentTab) {
        settings.setValue("climbDescent/initialAlt", m_climbDescentTab->initialAltFt());
        settings.setValue("climbDescent/targetAlt", m_climbDescentTab->targetAltFt());
        settings.setValue("climbDescent/verticalSpeed", m_climbDescentTab->verticalSpeedFpm());
        settings.setValue("climbDescent/gsKts", m_climbDescentTab->groundSpeedKts());
    }

    if (m_e6bWheelTab) {
        settings.setValue("e6b/rate", m_e6bWheelTab->speedRate());
        settings.setValue("e6b/hairlineOuter", m_e6bWheelTab->hairlineOuterValue());
    }

    if (m_runwayHoldTab) {
        settings.setValue("runwayHold/runwayNumber", m_runwayHoldTab->runwayNumber());
        settings.setValue("runwayHold/runwayMagHdg", m_runwayHoldTab->runwayMagHeadingDeg());
        settings.setValue("runwayHold/windDir", m_runwayHoldTab->windDirDeg());
        settings.setValue("runwayHold/windSpeed", m_runwayHoldTab->windSpeedKts());
        settings.setValue("runwayHold/windGust", m_runwayHoldTab->windGustKts());
        settings.setValue("runwayHold/maxXwLimit", m_runwayHoldTab->maxCrosswindLimit());
        settings.setValue("runwayHold/holdInbound", m_runwayHoldTab->holdInboundCourseDeg());
        settings.setValue("runwayHold/holdStandardRight", m_runwayHoldTab->holdIsStandardRight());
        settings.setValue("runwayHold/holdAcHeading", m_runwayHoldTab->holdAircraftHeadingDeg());
    }
}
