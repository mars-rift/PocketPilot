#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QLabel>

class AirspeedLabTab : public QWidget {
    Q_OBJECT

public:
    explicit AirspeedLabTab(QWidget* parent = nullptr);

    void setProbeRecovery(double recovery, bool notify = true);
    void resetDefaults();
    double probeRecovery() const;

public slots:
    void recalculate();

signals:
    void probeRecoveryChanged(double recovery);

private:
    void setupUI();

    QDoubleSpinBox* m_casSpin = nullptr;
    QDoubleSpinBox* m_altSpin = nullptr;
    QDoubleSpinBox* m_oatSpin = nullptr;
    QDoubleSpinBox* m_recoverySpin = nullptr;

    QLabel* m_casLabel = nullptr;
    QLabel* m_easLabel = nullptr;
    QLabel* m_tasLabel = nullptr;
    QLabel* m_machLabel = nullptr;
    QLabel* m_dynPressLabel = nullptr;
    QLabel* m_compCorrLabel = nullptr;
    QLabel* m_isaDevLabel = nullptr;
    QLabel* m_tatLabel = nullptr;
    QLabel* m_fcLabel = nullptr;
};
