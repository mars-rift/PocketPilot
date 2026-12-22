#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QTextEdit>

class ConverterLogTab : public QWidget {
    Q_OBJECT

public:
    explicit ConverterLogTab(QWidget* parent = nullptr);

    void setBriefingHtml(const QString& html);
    void resetDefaults();

signals:
    void refreshBriefingRequested();

private:
    void setupUI();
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

    QTextEdit* m_briefingText = nullptr;
};
