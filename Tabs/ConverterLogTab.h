#pragma once

#include <QtCore/QDateTime>
#include <QtCore/QString>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QWidget>

class ConverterLogTab : public QWidget {
    Q_OBJECT

public:
    explicit ConverterLogTab(QWidget* parent = nullptr);

    void setBriefingHtml(const QString& html, const QDateTime& updatedUtc);
    void resetDefaults();

signals:
    void briefingSyncRequested();

private:
    void setupUI();
    void updateActionButtonIcons();
    void updateStatusLabelStyle();
    void onExportBriefing();
    void onCopyBriefing();
    void updateSpeedFromKts(double kts, QDoubleSpinBox* skipSpin = nullptr);
    void updateDistFromNm(double nm, QDoubleSpinBox* skipSpin = nullptr);
    void updatePressFromInHg(double inHg, QDoubleSpinBox* skipSpin = nullptr);
    void updateFuelFromGal(double gal, QDoubleSpinBox* skipSpin = nullptr);

    QDoubleSpinBox* m_ktsSpin = nullptr;
    QDoubleSpinBox* m_mphSpin = nullptr;
    QDoubleSpinBox* m_kmhSpin = nullptr;
    QDoubleSpinBox* m_msSpin = nullptr;

    QDoubleSpinBox* m_nmSpin = nullptr;
    QDoubleSpinBox* m_smSpin = nullptr;
    QDoubleSpinBox* m_kmSpin = nullptr;
    QDoubleSpinBox* m_ftSpin = nullptr;

    QDoubleSpinBox* m_inHgSpin = nullptr;
    QDoubleSpinBox* m_hpaSpin = nullptr;
    QDoubleSpinBox* m_psiSpin = nullptr;

    QDoubleSpinBox* m_cSpin = nullptr;
    QDoubleSpinBox* m_fSpin = nullptr;

    QDoubleSpinBox* m_galSpin = nullptr;
    QDoubleSpinBox* m_literSpin = nullptr;
    QDoubleSpinBox* m_avgasLbsSpin = nullptr;
    QDoubleSpinBox* m_jetALbsSpin = nullptr;
    QDoubleSpinBox* m_avgasKgSpin = nullptr;
    QDoubleSpinBox* m_jetAKgSpin = nullptr;

    QPushButton* m_exportBtn = nullptr;
    QPushButton* m_copyBtn = nullptr;
    QTextEdit* m_briefingText = nullptr;
    QLabel* m_statusLabel = nullptr;
    bool m_statusIsSuccess = false;
    QString m_briefingHtml;
    QDateTime m_lastUpdatedUtc;
};
