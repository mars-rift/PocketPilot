#pragma once

#include <QtWidgets/QWidget>
#include "../Widgets/E6BCircularWidget.h"

class E6BWheelTab : public QWidget {
    Q_OBJECT

public:
    explicit E6BWheelTab(QWidget* parent = nullptr);

    void resetDefaults();

private:
    void setupUI();
    E6BCircularWidget* m_e6bWidget = nullptr;
};
