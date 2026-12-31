#include "E6BWheelTab.h"
#include "UiHelpers.h"
#include "../Widgets/ThemeManager.h"

#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtCore/QSignalBlocker>
#include <algorithm>

E6BWheelTab::E6BWheelTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]() { updateGuideHtml(); });
    syncSpinBoxesFromWheel();
}

void E6BWheelTab::setFlightPlanProviders(std::function<double()> gsProvider, std::function<double()> ffProvider)
{
    m_gsProvider = std::move(gsProvider);
    m_ffProvider = std::move(ffProvider);
}

void E6BWheelTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    m_e6bWidget = new E6BCircularWidget(this);
    hLayout->addWidget(m_e6bWidget, 1);

    QWidget* rightPanel = new QWidget();
    QVBoxLayout* vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 4, 0);
    vRight->setSpacing(10);

    // Precision Bidirectional Digital Inputs synced to the circular wheel
    QGroupBox* digitalGroup = new QGroupBox("Precision Digital Readout & Input", rightPanel);
    QGridLayout* gDig = new QGridLayout(digitalGroup);
    gDig->setSpacing(8);

    gDig->addWidget(new QLabel("Rate [60] (KT / PPH / GPH):"), 0, 0);
    m_rateSpin = new QDoubleSpinBox(digitalGroup);
    m_rateSpin->setRange(1.0, 100000.0);
    m_rateSpin->setDecimals(1);
    m_rateSpin->setSingleStep(5.0);
    m_rateSpin->setValue(150.0);
    m_rateSpin->setSuffix(" /hr");
    gDig->addWidget(m_rateSpin, 0, 1);

    gDig->addWidget(new QLabel("Time (Minutes):"), 1, 0);
    m_timeSpin = new QDoubleSpinBox(digitalGroup);
    m_timeSpin->setRange(0.1, 6000.0);
    m_timeSpin->setDecimals(1);
    m_timeSpin->setSingleStep(1.0);
    m_timeSpin->setValue(60.0);
    m_timeSpin->setSuffix(" min");
    gDig->addWidget(m_timeSpin, 1, 1);

    gDig->addWidget(new QLabel("Distance / Fuel Quantity:"), 2, 0);
    m_qtySpin = new QDoubleSpinBox(digitalGroup);
    m_qtySpin->setRange(0.1, 1000000.0);
    m_qtySpin->setDecimals(1);
    m_qtySpin->setSingleStep(5.0);
    m_qtySpin->setValue(150.0);
    m_qtySpin->setSuffix(" units");
    gDig->addWidget(m_qtySpin, 2, 1);

    QHBoxLayout* syncRow = new QHBoxLayout();
    syncRow->setSpacing(6);
    QPushButton* syncGsBtn = new QPushButton("⇄ Sync Flight Plan GS", digitalGroup);
    syncGsBtn->setToolTip("Set E6-B Rate [60] from active Ground Speed in Flight Plan tab");
    connect(syncGsBtn, &QPushButton::clicked, this, [this]() {
        if (m_gsProvider && m_e6bWidget) {
            const double gs = m_gsProvider();
            if (gs >= 1.0) m_e6bWidget->setSpeedRate(gs);
        }
    });
    syncRow->addWidget(syncGsBtn);

    QPushButton* syncFfBtn = new QPushButton("⇄ Sync Active Fuel Flow", digitalGroup);
    syncFfBtn->setToolTip("Set E6-B Rate [60] from active Fuel Flow in Flight Plan tab");
    connect(syncFfBtn, &QPushButton::clicked, this, [this]() {
        if (m_ffProvider && m_e6bWidget) {
            const double ff = m_ffProvider();
            if (ff >= 1.0) m_e6bWidget->setSpeedRate(ff);
        }
    });
    syncRow->addWidget(syncFfBtn);
    gDig->addLayout(syncRow, 3, 0, 1, 2);

    connect(m_rateSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double val) {
        if (!m_e6bWidget) return;
        m_e6bWidget->setSpeedRate(val);
    });
    connect(m_timeSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double mins) {
        if (!m_e6bWidget) return;
        m_e6bWidget->setCursorTimeMinutes(mins);
    });
    connect(m_qtySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double qty) {
        if (!m_e6bWidget) return;
        const double rate = m_e6bWidget->currentRateValue();
        if (rate > 0.0) {
            const double mins = std::clamp((qty / rate) * 60.0, 0.1, 6000.0);
            m_e6bWidget->setCursorTimeMinutes(mins);
        }
    });

    connect(m_e6bWidget, &E6BCircularWidget::rateChanged, this, [this](double) { syncSpinBoxesFromWheel(); });
    connect(m_e6bWidget, &E6BCircularWidget::cursorChanged, this, [this](double, double) { syncSpinBoxesFromWheel(); });

    vRight->addWidget(digitalGroup);

    QGroupBox* quickGroup = new QGroupBox("Quick Rate & Preset Alignment", rightPanel);
    QGridLayout* gQuick = new QGridLayout(quickGroup);
    gQuick->setSpacing(6);

    auto addAlignBtn = [this, gQuick](int row, int col, const QString& title, double rateVal) {
        QPushButton* btn = new QPushButton(title);
        connect(btn, &QPushButton::clicked, this, [this, rateVal]() {
            m_e6bWidget->setSpeedRate(rateVal);
        });
        gQuick->addWidget(btn, row, col);
    };

    addAlignBtn(0, 0, "90 KT (C172 Slow)", 90.0);
    addAlignBtn(0, 1, "120 KT (GA Cruise)", 120.0);
    addAlignBtn(1, 0, "150 KT (Std E6-B)", 150.0);
    addAlignBtn(1, 1, "250 KT (Terminal)", 250.0);
    addAlignBtn(2, 0, "450 KT (Jet Cruise)", 450.0);
    addAlignBtn(2, 1, "12 GPH (Piston Lean)", 12.0);
    addAlignBtn(3, 0, "600 PPH (Turboprop)", 600.0);
    addAlignBtn(3, 1, "5200 PPH (B737-800)", 5200.0);

    vRight->addWidget(quickGroup);

    m_wheelGuide = new QTextEdit(rightPanel);
    m_wheelGuide->setReadOnly(true);
    updateGuideHtml();
    vRight->addWidget(m_wheelGuide, 1);

    hLayout->addWidget(UiHelpers::wrapInScrollArea(rightPanel), 1);
}

void E6BWheelTab::syncSpinBoxesFromWheel()
{
    if (!m_e6bWidget || !m_rateSpin || !m_timeSpin || !m_qtySpin) return;
    QSignalBlocker b1(m_rateSpin), b2(m_timeSpin), b3(m_qtySpin);
    m_rateSpin->setValue(std::clamp(m_e6bWidget->currentRateValue(), m_rateSpin->minimum(), m_rateSpin->maximum()));
    m_timeSpin->setValue(std::clamp(m_e6bWidget->currentTimeMinutes(), m_timeSpin->minimum(), m_timeSpin->maximum()));
    m_qtySpin->setValue(std::clamp(m_e6bWidget->currentScaledOuterValue(), m_qtySpin->minimum(), m_qtySpin->maximum()));
}

void E6BWheelTab::updateGuideHtml()
{
    if (!m_wheelGuide) return;
    const auto& pal = ThemeManager::currentPalette();
    m_wheelGuide->setHtml(QStringLiteral(R"(
        <h3 style='color: %1;'>How to Use the Circular Slide Rule</h3>
        <ul>
            <li><b>Outer Ring (Stator):</b> Distance (NM), Ground Speed (KT), or Fuel Quantity (Gal/lbs).</li>
            <li><b>Inner Ring (Rotor):</b> Time in minutes (outer ring) and hours:minutes (inner ring).</li>
            <li><b>Speed Index (RATE 60):</b> Drag the inner rotor, scroll mouse wheel, or type directly into <b>Rate [60]</b> (supports up to 100,000 PPH widebody fuel flows).</li>
            <li><b>Hairline Cursor:</b> Drag anywhere on the outer scale (or hold <b>Shift</b> + drag/scroll), or type exact <b>Time</b> / <b>Quantity</b> above for instant decade-safe solutions.</li>
        </ul>
    )").arg(pal.primary));
}

void E6BWheelTab::resetDefaults()
{
    restoreState(150.0, 15.0);
}

void E6BWheelTab::restoreState(double rateVal, double hairlineOuterVal)
{
    if (m_e6bWidget) {
        m_e6bWidget->setSpeedRate(rateVal);
        m_e6bWidget->setHairlineCursor(hairlineOuterVal);
    }
    syncSpinBoxesFromWheel();
}

double E6BWheelTab::speedRate() const
{
    return m_e6bWidget ? m_e6bWidget->currentRateValue() : 150.0;
}

double E6BWheelTab::hairlineOuterValue() const
{
    return m_e6bWidget ? m_e6bWidget->currentOuterValue() : 15.0;
}
