#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QLabel>
#include <functional>

#include "../AeroCore/NavigationCore.h"
#include "../Widgets/WindTriangleWidget.h"
#include "UiHelpers.h"

class WindNavTab : public QWidget {
    Q_OBJECT

public:
    explicit WindNavTab(QWidget* parent = nullptr);

    void setHighAltTasProvider(std::function<double()> provider);
    void resetDefaults();
    void restoreState(double tc, double tas, double wdir, double wspd, double magVar, bool useDev);
    void restoreSecondaryState(
        double invCourse, double invHdg, double invTas, double invGs,
        double ocDistFlown, double ocDistOff, double ocDistRem, double ocCurHdg, bool ocIsRight);

    AeroCore::WindTriangleResult currentWindResult() const;
    double trueCourseDeg() const;
    double tasKts() const;
    double windDirDeg() const;
    double windSpeedKts() const;
    double magVarDeg() const;
    bool useDeviationCard() const;

    // Secondary solver getters for session persistence
    double invCourseDeg() const;
    double invHeadingDeg() const;
    double invTasKts() const;
    double invGsKts() const;
    double ocDistFlownNm() const;
    double ocDistOffNm() const;
    double ocDistRemNm() const;
    double ocCurrentHeadingDeg() const;
    bool ocIsRightOfCourse() const;

public slots:
    void onWindTriangleInputsChanged();
    void onInverseWindInputsChanged();
    void onOffCourseInputsChanged();
    void onViewDeviationCard();

signals:
    void stateChanged();

private:
    void setupUI();

    std::function<double()> m_highAltTasProvider;

    // Forward Wind Triangle
    UiHelpers::HeadingSpinBox* m_wtCourseSpin = nullptr;
    QDoubleSpinBox* m_wtTasSpin = nullptr;
    UiHelpers::HeadingSpinBox* m_wtWindDirSpin = nullptr;
    QDoubleSpinBox* m_wtWindSpeedSpin = nullptr;
    QDoubleSpinBox* m_wtMagVarSpin = nullptr;
    QCheckBox* m_wtUseDevCheck = nullptr;
    QLabel* m_wtHdgLabel = nullptr;
    QLabel* m_wtMagHdgLabel = nullptr;
    QLabel* m_wtDevLabel = nullptr;
    QLabel* m_wtCompassHdgLabel = nullptr;
    QLabel* m_wtGsLabel = nullptr;
    QLabel* m_wtWcaLabel = nullptr;
    QLabel* m_wtXwLabel = nullptr;
    QLabel* m_wtHwLabel = nullptr;
    WindTriangleWidget* m_windWidget = nullptr;

    // Inverse Wind Solver
    UiHelpers::HeadingSpinBox* m_invCourseSpin = nullptr;
    UiHelpers::HeadingSpinBox* m_invHdgSpin = nullptr;
    QDoubleSpinBox* m_invTasSpin = nullptr;
    QDoubleSpinBox* m_invGsSpin = nullptr;
    QLabel* m_invWindDirLabel = nullptr;
    QLabel* m_invWindSpeedLabel = nullptr;
    QLabel* m_invWindXwLabel = nullptr;
    QLabel* m_invWindHwLabel = nullptr;

    // 1-in-60 Off-Course Correction
    QDoubleSpinBox* m_ocDistFlownSpin = nullptr;
    QDoubleSpinBox* m_ocDistOffSpin = nullptr;
    QDoubleSpinBox* m_ocDistRemSpin = nullptr;
    UiHelpers::HeadingSpinBox* m_ocCurHdgSpin = nullptr;
    QComboBox* m_ocSideCombo = nullptr;
    QLabel* m_ocTeLabel = nullptr;
    QLabel* m_ocCaLabel = nullptr;
    QLabel* m_ocTotalCorrLabel = nullptr;
    QLabel* m_ocNewHdgLabel = nullptr;
};
