#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QTextEdit>

#include "../AeroCore/AtmosphereModel.h"

class AltimetryTab : public QWidget {
    Q_OBJECT

public:
    explicit AltimetryTab(QWidget* parent = nullptr);

    void resetDefaults();
    void restoreState(double indAltFt, double stationElevFt, double pressurePa, double oatC);

    double indicatedAltFt() const;
    double stationElevFt() const;
    double pressurePa() const { return m_altPressurePa; }
    double oatC() const;
    double pressureAltFt() const;
    double densityAltFt() const;
    double trueAltIcaoFt() const;
    double trueAltE6BFt() const;

public slots:
    void recalculate();

signals:
    void stateChanged();

private:
    void setupUI();
    void updateGuideHtml();

    QDoubleSpinBox* m_indAltSpin = nullptr;
    QDoubleSpinBox* m_stationElevSpin = nullptr;
    QDoubleSpinBox* m_settingInHgSpin = nullptr;
    QDoubleSpinBox* m_settingHpaSpin = nullptr;
    QDoubleSpinBox* m_oatSpin = nullptr;
    QTextEdit* m_infoBox = nullptr;
    double m_altPressurePa = AeroCore::AtmosphereModel::P0_PA;

    QLabel* m_paLabel = nullptr;
    QLabel* m_daLabel = nullptr;
    QLabel* m_trueAltIcaoLabel = nullptr;
    QLabel* m_trueAltE6BLabel = nullptr;
    QLabel* m_isaDevLabel = nullptr;
    QLabel* m_stdTempLabel = nullptr;
    QLabel* m_densityRatioLabel = nullptr;
    QLabel* m_geomAltLabel = nullptr;
};
