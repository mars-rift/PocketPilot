#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QTextEdit>
#include <functional>

class AirspeedLabTab : public QWidget {
    Q_OBJECT

public:
    struct HighAltSyncState {
        double cas_kts = 280.0;
        double alt_ft = 35000.0;
        double oat_c = -54.3;
    };

    explicit AirspeedLabTab(QWidget* parent = nullptr);

    void setHighAltStateProvider(std::function<HighAltSyncState()> provider);
    void setProbeRecovery(double recovery, bool notify = true);
    void resetDefaults();
    void restoreState(double casKts, double altFt, double oatC, double recovery);

    double casKts() const;
    double altitudeFt() const;
    double oatC() const;
    double probeRecovery() const;

public slots:
    void recalculate();

signals:
    void probeRecoveryChanged(double recovery);

private:
    void setupUI();
    void updateGuideHtml();

    std::function<HighAltSyncState()> m_highAltProvider;

    QDoubleSpinBox* m_casSpin = nullptr;
    QDoubleSpinBox* m_altSpin = nullptr;
    QDoubleSpinBox* m_oatSpin = nullptr;
    QDoubleSpinBox* m_recoverySpin = nullptr;
    QTextEdit* m_explText = nullptr;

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
