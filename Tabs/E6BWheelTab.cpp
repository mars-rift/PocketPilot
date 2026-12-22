#include "E6BWheelTab.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>

E6BWheelTab::E6BWheelTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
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
    vRight->setContentsMargins(0, 0, 0, 0);

    QGroupBox* quickGroup = new QGroupBox("Quick Rate & Preset Alignment", rightPanel);
    QVBoxLayout* vQuick = new QVBoxLayout(quickGroup);
    vQuick->setSpacing(8);

    auto addAlignBtn = [this, vQuick](const QString& title, double rateVal) {
        QPushButton* btn = new QPushButton(title);
        connect(btn, &QPushButton::clicked, this, [this, rateVal]() {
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

    QTextEdit* wheelGuide = new QTextEdit(rightPanel);
    wheelGuide->setReadOnly(true);
    wheelGuide->setHtml(R"(
        <h3 style='color: #00d2ff;'>How to Use the Circular Slide Rule</h3>
        <ul>
            <li><b>Outer Ring (Stator):</b> Distance (NM), Ground Speed (KT), or Fuel Quantity (Gal/lbs).</li>
            <li><b>Inner Ring (Rotor):</b> Time in minutes (outer ring) and hours:minutes (inner ring).</li>
            <li><b>Speed Index (RATE 60):</b> Drag the inner rotor or scroll mouse wheel to set your continuous ground speed or fuel flow (smoothly tracks decades across the 10/100 index).</li>
            <li><b>Hairline Cursor:</b> Drag anywhere on the outer scale (or hold <b>Shift</b> + drag/scroll) to read exact paired distance/fuel vs. time without 10× wrap errors.</li>
        </ul>
    )");
    vRight->addWidget(wheelGuide);

    hLayout->addWidget(rightPanel, 1);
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
}

double E6BWheelTab::speedRate() const
{
    return m_e6bWidget ? m_e6bWidget->currentRateValue() : 150.0;
}

double E6BWheelTab::hairlineOuterValue() const
{
    return m_e6bWidget ? m_e6bWidget->currentOuterValue() : 15.0;
}
