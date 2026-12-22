#include "ConverterLogTab.h"
#include "UiHelpers.h"
#include "../AeroCore/UnitConverter.h"
#include "../Widgets/AviationIcons.h"

#include <QtWidgets/QApplication>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QVBoxLayout>
#include <QtGui/QClipboard>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>
#include <QtCore/QSettings>
#include <QtCore/QSignalBlocker>
#include <QtCore/QStandardPaths>
#include <QtCore/QStringConverter>
#include <QtCore/QTextStream>
#include <algorithm>

namespace {
// Canonical base maximums so all bidirectional sibling spinboxes share exact physical upper limits
constexpr double MAX_CONV_KTS = 10000.0;
constexpr double MAX_CONV_NM = 100000.0;
constexpr double MAX_CONV_INHG = 50.0;
constexpr double MAX_CONV_GAL = 1000000.0;

QString buildStandaloneHtmlDocument(const QString& bodyHtml, const QDateTime& updatedUtc)
{
    const QString ts = updatedUtc.isValid()
        ? updatedUtc.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss 'UTC'"))
        : QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss 'UTC'"));

    return QStringLiteral(
        "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "  <meta charset=\"utf-8\">\n"
        "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
        "  <title>PocketPilot Flight Briefing — %1</title>\n"
        "  <style>\n"
        "    body {\n"
        "      background-color: #10141c;\n"
        "      color: #dce4f0;\n"
        "      font-family: 'Segoe UI', -apple-system, BlinkMacSystemFont, Roboto, sans-serif;\n"
        "      line-height: 1.55;\n"
        "      max-width: 900px;\n"
        "      margin: 24px auto;\n"
        "      padding: 24px 28px;\n"
        "      border: 1px solid #283344;\n"
        "      border-radius: 8px;\n"
        "    }\n"
        "    h2 { margin-top: 0; letter-spacing: 0.5px; }\n"
        "    h3 { margin-top: 18px; margin-bottom: 6px; }\n"
        "    ul { margin-top: 4px; padding-left: 22px; }\n"
        "    li { margin-bottom: 4px; }\n"
        "    hr { border: none; border-top: 1px solid #283344; margin: 14px 0; }\n"
        "    @media print {\n"
        "      body {\n"
        "        background-color: #ffffff;\n"
        "        color: #111827;\n"
        "        border: none;\n"
        "        margin: 0;\n"
        "        padding: 12px;\n"
        "        max-width: none;\n"
        "      }\n"
        "      h2, h3 { color: #0f3d63 !important; }\n"
        "      hr { border-top-color: #cbd5e1; }\n"
        "      p, li { color: #111827; }\n"
        "    }\n"
        "  </style>\n"
        "</head>\n"
        "<body>\n"
        "%2\n"
        "</body>\n"
        "</html>\n").arg(ts.toHtmlEscaped(), bodyHtml);
}
} // namespace

ConverterLogTab::ConverterLogTab(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    resetDefaults();
}

void ConverterLogTab::setupUI()
{
    QHBoxLayout* hLayout = new QHBoxLayout(this);
    hLayout->setContentsMargins(10, 10, 10, 10);
    hLayout->setSpacing(12);

    QWidget* leftPanel = new QWidget();
    QVBoxLayout* vLeft = new QVBoxLayout(leftPanel);
    vLeft->setContentsMargins(0, 0, 4, 0);

    // 1. Bidirectional Speed Conversions (canonical base: 0..10,000 kt)
    QGroupBox* spdGroup = new QGroupBox("Speed Conversions (Bidirectional)", leftPanel);
    QGridLayout* gSpd = new QGridLayout(spdGroup);
    m_ktsSpin = new QDoubleSpinBox(); m_ktsSpin->setRange(0.0, MAX_CONV_KTS); m_ktsSpin->setDecimals(2); m_ktsSpin->setSuffix(" kt");
    m_mphSpin = new QDoubleSpinBox(); m_mphSpin->setRange(0.0, AeroCore::UnitConverter::ktsToMph(MAX_CONV_KTS)); m_mphSpin->setDecimals(2); m_mphSpin->setSuffix(" mph");
    m_kmhSpin = new QDoubleSpinBox(); m_kmhSpin->setRange(0.0, AeroCore::UnitConverter::ktsToKmh(MAX_CONV_KTS)); m_kmhSpin->setDecimals(2); m_kmhSpin->setSuffix(" km/h");
    m_msSpin = new QDoubleSpinBox();  m_msSpin->setRange(0.0, AeroCore::UnitConverter::ktsToMs(MAX_CONV_KTS));   m_msSpin->setDecimals(2);  m_msSpin->setSuffix(" m/s");
    gSpd->addWidget(new QLabel("Knots:"), 0, 0); gSpd->addWidget(m_ktsSpin, 0, 1);
    gSpd->addWidget(new QLabel("Miles/hr:"), 0, 2); gSpd->addWidget(m_mphSpin, 0, 3);
    gSpd->addWidget(new QLabel("Km/hr:"), 1, 0); gSpd->addWidget(m_kmhSpin, 1, 1);
    gSpd->addWidget(new QLabel("Meters/sec:"), 1, 2); gSpd->addWidget(m_msSpin, 1, 3);
    connect(m_ktsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateSpeedFromKts(v, m_ktsSpin); });
    connect(m_mphSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateSpeedFromKts(AeroCore::UnitConverter::mphToKts(v), m_mphSpin); });
    connect(m_kmhSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateSpeedFromKts(AeroCore::UnitConverter::kmhToKts(v), m_kmhSpin); });
    connect(m_msSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateSpeedFromKts(AeroCore::UnitConverter::msToKts(v), m_msSpin); });
    vLeft->addWidget(spdGroup);

    // 2. Bidirectional Distance Conversions (canonical base: 0..100,000 NM)
    QGroupBox* distGroup = new QGroupBox("Distance Conversions (Bidirectional)", leftPanel);
    QGridLayout* gDist = new QGridLayout(distGroup);
    m_nmSpin = new QDoubleSpinBox(); m_nmSpin->setRange(0.0, MAX_CONV_NM); m_nmSpin->setDecimals(2); m_nmSpin->setSuffix(" NM");
    m_smSpin = new QDoubleSpinBox(); m_smSpin->setRange(0.0, AeroCore::UnitConverter::nmToSm(MAX_CONV_NM)); m_smSpin->setDecimals(2); m_smSpin->setSuffix(" SM");
    m_kmSpin = new QDoubleSpinBox(); m_kmSpin->setRange(0.0, AeroCore::UnitConverter::nmToKm(MAX_CONV_NM)); m_kmSpin->setDecimals(2); m_kmSpin->setSuffix(" km");
    m_ftSpin = new QDoubleSpinBox(); m_ftSpin->setRange(0.0, AeroCore::UnitConverter::nmToFt(MAX_CONV_NM)); m_ftSpin->setDecimals(0); m_ftSpin->setSuffix(" ft");
    gDist->addWidget(new QLabel("Nautical Miles:"), 0, 0); gDist->addWidget(m_nmSpin, 0, 1);
    gDist->addWidget(new QLabel("Statute Miles:"), 0, 2); gDist->addWidget(m_smSpin, 0, 3);
    gDist->addWidget(new QLabel("Kilometers:"), 1, 0); gDist->addWidget(m_kmSpin, 1, 1);
    gDist->addWidget(new QLabel("Feet:"), 1, 2); gDist->addWidget(m_ftSpin, 1, 3);
    connect(m_nmSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateDistFromNm(v, m_nmSpin); });
    connect(m_smSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateDistFromNm(AeroCore::UnitConverter::smToNm(v), m_smSpin); });
    connect(m_kmSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateDistFromNm(AeroCore::UnitConverter::kmToNm(v), m_kmSpin); });
    connect(m_ftSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateDistFromNm(AeroCore::UnitConverter::ftToNm(v), m_ftSpin); });
    vLeft->addWidget(distGroup);

    // 3. Bidirectional Pressure & Temperature (canonical pressure base: 0..50 inHg)
    QGroupBox* ptGroup = new QGroupBox("Pressure & Temperature (Bidirectional)", leftPanel);
    QGridLayout* gPt = new QGridLayout(ptGroup);
    m_inHgSpin = new QDoubleSpinBox(); m_inHgSpin->setRange(0.0, MAX_CONV_INHG); m_inHgSpin->setDecimals(2); m_inHgSpin->setSuffix(" inHg");
    m_hpaSpin = new QDoubleSpinBox();  m_hpaSpin->setRange(0.0, AeroCore::UnitConverter::inHgToHpa(MAX_CONV_INHG)); m_hpaSpin->setDecimals(2); m_hpaSpin->setSuffix(" hPa");
    m_psiSpin = new QDoubleSpinBox();  m_psiSpin->setRange(0.0, AeroCore::UnitConverter::inHgToPsi(MAX_CONV_INHG)); m_psiSpin->setDecimals(3); m_psiSpin->setSuffix(" psi");
    m_cSpin = new QDoubleSpinBox();    m_cSpin->setRange(-100.0, 100.0); m_cSpin->setDecimals(1); m_cSpin->setSuffix(" °C");
    m_fSpin = new QDoubleSpinBox();    m_fSpin->setRange(-148.0, 212.0); m_fSpin->setDecimals(1); m_fSpin->setSuffix(" °F");
    gPt->addWidget(new QLabel("inHg:"), 0, 0); gPt->addWidget(m_inHgSpin, 0, 1);
    gPt->addWidget(new QLabel("hPa:"), 0, 2); gPt->addWidget(m_hpaSpin, 0, 3);
    gPt->addWidget(new QLabel("psi:"), 1, 0); gPt->addWidget(m_psiSpin, 1, 1);
    gPt->addWidget(new QLabel("Celsius:"), 1, 2); gPt->addWidget(m_cSpin, 1, 3);
    gPt->addWidget(new QLabel("Fahrenheit:"), 2, 2); gPt->addWidget(m_fSpin, 2, 3);
    connect(m_inHgSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updatePressFromInHg(v, m_inHgSpin); });
    connect(m_hpaSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updatePressFromInHg(AeroCore::UnitConverter::hpaToInHg(v), m_hpaSpin); });
    connect(m_psiSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updatePressFromInHg(AeroCore::UnitConverter::psiToInHg(v), m_psiSpin); });
    connect(m_cSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double c) {
        QSignalBlocker b(m_fSpin);
        m_fSpin->setValue(AeroCore::UnitConverter::cToF(c));
    });
    connect(m_fSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double f) {
        QSignalBlocker b(m_cSpin);
        m_cSpin->setValue(AeroCore::UnitConverter::fToC(f));
    });
    vLeft->addWidget(ptGroup);

    // 4. Bidirectional Fuel Volume & Weight (canonical base: 0..1,000,000 US Gal)
    QGroupBox* fuelGroup = new QGroupBox("Fuel Volume & Weight (Bidirectional)", leftPanel);
    QGridLayout* gFuel = new QGridLayout(fuelGroup);
    m_galSpin = new QDoubleSpinBox();      m_galSpin->setRange(0.0, MAX_CONV_GAL); m_galSpin->setDecimals(1); m_galSpin->setSuffix(" Gal");
    m_literSpin = new QDoubleSpinBox();    m_literSpin->setRange(0.0, AeroCore::UnitConverter::galToLiters(MAX_CONV_GAL)); m_literSpin->setDecimals(1); m_literSpin->setSuffix(" L");
    m_avgasLbsSpin = new QDoubleSpinBox(); m_avgasLbsSpin->setRange(0.0, AeroCore::UnitConverter::avgasGalToLbs(MAX_CONV_GAL)); m_avgasLbsSpin->setDecimals(1); m_avgasLbsSpin->setSuffix(" lbs (100LL)");
    m_jetALbsSpin = new QDoubleSpinBox();  m_jetALbsSpin->setRange(0.0, AeroCore::UnitConverter::jetAGalToLbs(MAX_CONV_GAL)); m_jetALbsSpin->setDecimals(1); m_jetALbsSpin->setSuffix(" lbs (Jet-A)");
    gFuel->addWidget(new QLabel("US Gallons:"), 0, 0); gFuel->addWidget(m_galSpin, 0, 1);
    gFuel->addWidget(new QLabel("Liters:"), 0, 2); gFuel->addWidget(m_literSpin, 0, 3);
    gFuel->addWidget(new QLabel("Avgas 100LL:"), 1, 0); gFuel->addWidget(m_avgasLbsSpin, 1, 1);
    gFuel->addWidget(new QLabel("Jet-A:"), 1, 2); gFuel->addWidget(m_jetALbsSpin, 1, 3);
    connect(m_galSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateFuelFromGal(v, m_galSpin); });
    connect(m_literSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateFuelFromGal(AeroCore::UnitConverter::litersToGal(v), m_literSpin); });
    connect(m_avgasLbsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateFuelFromGal(AeroCore::UnitConverter::avgasLbsToGal(v), m_avgasLbsSpin); });
    connect(m_jetALbsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) { updateFuelFromGal(AeroCore::UnitConverter::jetALbsToGal(v), m_jetALbsSpin); });
    vLeft->addWidget(fuelGroup);
    vLeft->addStretch();

    hLayout->addWidget(UiHelpers::wrapInScrollArea(leftPanel), 1);

    // Right: Flight Briefing Output
    QWidget* rightPanel = new QWidget();
    QVBoxLayout* vRight = new QVBoxLayout(rightPanel);
    vRight->setContentsMargins(0, 0, 0, 0);

    QGroupBox* brGroup = new QGroupBox("Live Flight Briefing & Log", rightPanel);
    QVBoxLayout* vBr = new QVBoxLayout(brGroup);
    m_briefingText = new QTextEdit(brGroup);
    m_briefingText->setReadOnly(true);
    vBr->addWidget(m_briefingText, 1);

    m_statusLabel = new QLabel("Live briefing synced automatically", brGroup);
    m_statusLabel->setStyleSheet("color: #7d90a8; font-size: 8.5pt; padding: 2px 2px;");
    vBr->addWidget(m_statusLabel);

    QHBoxLayout* hBtn = new QHBoxLayout();
    QPushButton* exportBtn = new QPushButton("Export Briefing...");
    exportBtn->setToolTip("Save the live Flight Briefing as a standalone HTML or plain-text file");
    exportBtn->setIconSize(QSize(15, 15));
    AviationIcons::installHoverIcon(
        exportBtn,
        AviationIcons::themedSvgIcon(":/resources/icons/action_export.svg", "#00D2FF", "#FFAA00"),
        AviationIcons::themedSvgIcon(":/resources/icons/action_export.svg", "#10141C", "#10141C"));
    connect(exportBtn, &QPushButton::clicked, this, &ConverterLogTab::onExportBriefing);

    QPushButton* copyBtn = new QPushButton("Copy to Clipboard");
    copyBtn->setToolTip("Copy the current Flight Briefing text to the clipboard");
    copyBtn->setIconSize(QSize(15, 15));
    AviationIcons::installHoverIcon(
        copyBtn,
        AviationIcons::themedSvgIcon(":/resources/icons/action_copy.svg", "#00D2FF", "#FFAA00"),
        AviationIcons::themedSvgIcon(":/resources/icons/action_copy.svg", "#10141C", "#10141C"));
    connect(copyBtn, &QPushButton::clicked, this, &ConverterLogTab::onCopyBriefing);

    hBtn->addWidget(exportBtn);
    hBtn->addWidget(copyBtn);
    vBr->addLayout(hBtn);

    vRight->addWidget(brGroup);
    hLayout->addWidget(rightPanel, 1);
}

void ConverterLogTab::setBriefingHtml(const QString& html, const QDateTime& updatedUtc)
{
    m_briefingHtml = html;
    m_lastUpdatedUtc = updatedUtc.isValid() ? updatedUtc : QDateTime::currentDateTimeUtc();

    if (m_briefingText) {
        int prevScroll = 0;
        if (QScrollBar* sb = m_briefingText->verticalScrollBar()) {
            prevScroll = sb->value();
        }
        m_briefingText->setHtml(html);
        if (QScrollBar* sb = m_briefingText->verticalScrollBar()) {
            sb->setValue(std::min(prevScroll, sb->maximum()));
        }
    }

    if (m_statusLabel) {
        m_statusLabel->setStyleSheet("color: #7d90a8; font-size: 8.5pt; padding: 2px 2px;");
        m_statusLabel->setText(
            QString("● Live synced · %1 UTC").arg(m_lastUpdatedUtc.toString("yyyy-MM-dd HH:mm:ss")));
    }
}

void ConverterLogTab::onExportBriefing()
{
    emit briefingSyncRequested();

    const QDateTime ts = m_lastUpdatedUtc.isValid() ? m_lastUpdatedUtc : QDateTime::currentDateTimeUtc();
    QSettings settings;
    QString defaultDir = settings.value("export/lastDir").toString();
    if (defaultDir.isEmpty() || !QDir(defaultDir).exists()) {
        defaultDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }

    const QString defaultFile = QDir(defaultDir).filePath(
        QString("PocketPilot_Briefing_%1Z.html").arg(ts.toString("yyyyMMdd_HHmmss")));

    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Export Flight Briefing",
        defaultFile,
        "HTML Flight Briefing (*.html *.htm);;Plain Text Briefing (*.txt)",
        &selectedFilter);

    if (filePath.isEmpty()) {
        return;
    }

    bool exportAsText = false;
    if (filePath.endsWith(".txt", Qt::CaseInsensitive)) {
        exportAsText = true;
    } else if (filePath.endsWith(".html", Qt::CaseInsensitive) ||
               filePath.endsWith(".htm", Qt::CaseInsensitive)) {
        exportAsText = false;
    } else {
        exportAsText = selectedFilter.contains("*.txt", Qt::CaseInsensitive);
        filePath += exportAsText ? ".txt" : ".html";
    }

    QSaveFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(
            this,
            "Export Failed",
            QString("Could not open '%1' for writing:\n%2").arg(filePath, outFile.errorString()));
        return;
    }

    QTextStream stream(&outFile);
    stream.setEncoding(QStringConverter::Utf8);
    if (exportAsText) {
        stream << (m_briefingText ? m_briefingText->toPlainText() : QString());
    } else {
        stream << buildStandaloneHtmlDocument(m_briefingHtml, ts);
    }

    if (!outFile.commit()) {
        QMessageBox::warning(
            this,
            "Export Failed",
            QString("Could not save '%1':\n%2").arg(filePath, outFile.errorString()));
        return;
    }

    const QFileInfo fi(filePath);
    settings.setValue("export/lastDir", fi.absolutePath());

    if (m_statusLabel) {
        m_statusLabel->setStyleSheet("color: #00ffc8; font-weight: bold; font-size: 8.5pt; padding: 2px 2px;");
        m_statusLabel->setText(
            QString("✓ Exported %1 · %2 UTC").arg(fi.fileName(), ts.toString("HH:mm:ss")));
    }
}

void ConverterLogTab::onCopyBriefing()
{
    emit briefingSyncRequested();
    if (m_briefingText) {
        QApplication::clipboard()->setText(m_briefingText->toPlainText());
    }

    const QDateTime ts = m_lastUpdatedUtc.isValid() ? m_lastUpdatedUtc : QDateTime::currentDateTimeUtc();
    if (m_statusLabel) {
        m_statusLabel->setStyleSheet("color: #00ffc8; font-weight: bold; font-size: 8.5pt; padding: 2px 2px;");
        m_statusLabel->setText(
            QString("✓ Copied briefing to clipboard · %1 UTC").arg(ts.toString("HH:mm:ss")));
    }
}

void ConverterLogTab::resetDefaults()
{
    updateSpeedFromKts(250.0, nullptr);
    updateDistFromNm(100.0, nullptr);
    updatePressFromInHg(29.92, nullptr);
    {
        QSignalBlocker b1(m_cSpin), b2(m_fSpin);
        m_cSpin->setValue(15.0);
        m_fSpin->setValue(AeroCore::UnitConverter::cToF(15.0));
    }
    updateFuelFromGal(100.0, nullptr);
}

void ConverterLogTab::updateSpeedFromKts(double kts, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_ktsSpin) { QSignalBlocker b(m_ktsSpin); m_ktsSpin->setValue(kts); }
    if (skipSpin != m_mphSpin) { QSignalBlocker b(m_mphSpin); m_mphSpin->setValue(AeroCore::UnitConverter::ktsToMph(kts)); }
    if (skipSpin != m_kmhSpin) { QSignalBlocker b(m_kmhSpin); m_kmhSpin->setValue(AeroCore::UnitConverter::ktsToKmh(kts)); }
    if (skipSpin != m_msSpin)  { QSignalBlocker b(m_msSpin);  m_msSpin->setValue(AeroCore::UnitConverter::ktsToMs(kts)); }
}

void ConverterLogTab::updateDistFromNm(double nm, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_nmSpin) { QSignalBlocker b(m_nmSpin); m_nmSpin->setValue(nm); }
    if (skipSpin != m_smSpin) { QSignalBlocker b(m_smSpin); m_smSpin->setValue(AeroCore::UnitConverter::nmToSm(nm)); }
    if (skipSpin != m_kmSpin) { QSignalBlocker b(m_kmSpin); m_kmSpin->setValue(AeroCore::UnitConverter::nmToKm(nm)); }
    if (skipSpin != m_ftSpin) { QSignalBlocker b(m_ftSpin); m_ftSpin->setValue(AeroCore::UnitConverter::nmToFt(nm)); }
}

void ConverterLogTab::updatePressFromInHg(double inHg, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_inHgSpin) { QSignalBlocker b(m_inHgSpin); m_inHgSpin->setValue(inHg); }
    if (skipSpin != m_hpaSpin)  { QSignalBlocker b(m_hpaSpin);  m_hpaSpin->setValue(AeroCore::UnitConverter::inHgToHpa(inHg)); }
    if (skipSpin != m_psiSpin)  { QSignalBlocker b(m_psiSpin);  m_psiSpin->setValue(AeroCore::UnitConverter::inHgToPsi(inHg)); }
}

void ConverterLogTab::updateFuelFromGal(double gal, QDoubleSpinBox* skipSpin)
{
    if (skipSpin != m_galSpin)      { QSignalBlocker b(m_galSpin);      m_galSpin->setValue(gal); }
    if (skipSpin != m_literSpin)    { QSignalBlocker b(m_literSpin);    m_literSpin->setValue(AeroCore::UnitConverter::galToLiters(gal)); }
    if (skipSpin != m_avgasLbsSpin) { QSignalBlocker b(m_avgasLbsSpin); m_avgasLbsSpin->setValue(AeroCore::UnitConverter::avgasGalToLbs(gal)); }
    if (skipSpin != m_jetALbsSpin)  { QSignalBlocker b(m_jetALbsSpin);  m_jetALbsSpin->setValue(AeroCore::UnitConverter::jetAGalToLbs(gal)); }
}
