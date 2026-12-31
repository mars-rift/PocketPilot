#pragma once

#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include <QtWidgets/QFrame>
#include <QtGui/QValidator>
#include <QtCore/QString>
#include <cmath>

#include "../AeroCore/NavigationCore.h"
#include "../Widgets/ThemeManager.h"

namespace UiHelpers {

struct TelemetryCard {
    QLabel* title = nullptr;
    QLabel* value = nullptr;
};

// Updates card value color only when the hex actually changes (avoids QSS reparsing during drags)
inline void setCardValueColor(QLabel* label, const QString& colorHex)
{
    if (!label) return;
    if (label->property("currentColorHex").toString() == colorHex) return;
    const double fontPt = label->property("baseFontPt").isValid()
        ? label->property("baseFontPt").toDouble()
        : 10.5;
    label->setProperty("currentColorHex", colorHex);
    label->setStyleSheet(QString("color: %1; font-size: %2pt; font-weight: bold;")
        .arg(colorHex)
        .arg(fontPt, 0, 'f', 1));
}

inline void setCardValueRole(QLabel* label, CardRole role)
{
    if (!label) return;
    label->setProperty("cardRole", static_cast<int>(role));
    setCardValueColor(label, ThemeManager::roleColorHex(ThemeManager::currentPalette(), role));
}

inline void refreshTelemetryCards(QWidget* root, const ThemePalette& pal)
{
    if (!root) return;
    const auto labels = root->findChildren<QLabel*>();
    for (QLabel* lbl : labels) {
        const QVariant roleVar = lbl->property("cardRole");
        if (!roleVar.isValid()) continue;
        const auto role = static_cast<CardRole>(roleVar.toInt());
        setCardValueColor(lbl, ThemeManager::roleColorHex(pal, role));
    }
}

inline TelemetryCard createTelemetryCard(
    const QString& title,
    const QString& initialVal,
    CardRole role,
    QGridLayout* grid,
    int row,
    int col,
    int rowSpan = 1,
    int colSpan = 1,
    bool wordWrap = false,
    bool compact = false)
{
    QWidget *card = new QWidget();
    card->setObjectName("telemetryCard");
    QVBoxLayout *vbox = new QVBoxLayout(card);
    if (compact) {
        vbox->setContentsMargins(6, 5, 6, 5);
    } else {
        vbox->setContentsMargins(8, 6, 8, 6);
    }
    vbox->setSpacing(2);

    QLabel *lblTitle = new QLabel(title, card);
    lblTitle->setObjectName(compact ? "telemetryCardTitleCompact" : "telemetryCardTitle");
    vbox->addWidget(lblTitle);

    QLabel *lblVal = new QLabel(initialVal, card);
    lblVal->setWordWrap(wordWrap);
    const double valFontPt = wordWrap ? 9.0 : (compact ? 10.5 : 11.0);
    lblVal->setProperty("baseFontPt", valFontPt);
    setCardValueRole(lblVal, role);
    vbox->addWidget(lblVal);

    grid->addWidget(card, row, col, rowSpan, colSpan);
    return {lblTitle, lblVal};
}

inline QString formatSigned(double val, int decimals = 1)
{
    const double scale = std::pow(10.0, decimals);
    const double rounded = std::round(val * scale) / scale;
    if (std::abs(rounded) < 1e-9) {
        return QString("+%1").arg(0.0, 0, 'f', decimals);
    }
    return QString("%1%2").arg(rounded > 0.0 ? "+" : "").arg(rounded, 0, 'f', decimals);
}

inline QScrollArea* wrapInScrollArea(QWidget* content, bool disableHorizontalScroll = false)
{
    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    if (disableHorizontalScroll) {
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
    scroll->setWidget(content);
    return scroll;
}

// Aviation heading/course spinbox: accepts 001°..360° (and maps typed 0 / 000 -> 360°),
// wraps cleanly 360° <-> 001°, and formats with standard 3-digit zero padding (e.g. "090°", "360°").
class HeadingSpinBox : public QDoubleSpinBox {
public:
    explicit HeadingSpinBox(QWidget* parent = nullptr)
        : QDoubleSpinBox(parent)
    {
        setRange(1.0, 360.0);
        setDecimals(0);
        setSingleStep(1.0);
        setWrapping(true);
        setSuffix(QString::fromUtf8("°"));
        setValue(360.0);
    }

    void setHeading(double deg)
    {
        setValue(static_cast<double>(AeroCore::NavigationCore::toAviationHeading(deg)));
    }

    double headingDeg() const
    {
        return AeroCore::NavigationCore::normalizeHeading(value());
    }

protected:
    QString textFromValue(double val) const override
    {
        const int hdg = AeroCore::NavigationCore::toAviationHeading(val);
        return QString("%1").arg(hdg, 3, 10, QChar('0'));
    }

    double valueFromText(const QString& text) const override
    {
        QString cleaned = text.trimmed();
        cleaned.remove(QString::fromUtf8("°"));
        bool ok = false;
        const int parsed = cleaned.toInt(&ok);
        if (!ok) return value();
        return static_cast<double>(AeroCore::NavigationCore::toAviationHeading(static_cast<double>(parsed)));
    }

    QValidator::State validate(QString& input, int& pos) const override
    {
        QString cleaned = input.trimmed();
        cleaned.remove(QString::fromUtf8("°"));
        if (cleaned.isEmpty()) {
            return QValidator::Intermediate;
        }
        bool ok = false;
        const int parsed = cleaned.toInt(&ok);
        if (!ok || parsed < 0 || parsed > 360) {
            return QValidator::Invalid;
        }
        if (parsed == 0) {
            return QValidator::Intermediate;
        }
        Q_UNUSED(pos);
        return QValidator::Acceptable;
    }

    void fixup(QString& input) const override
    {
        QString cleaned = input.trimmed();
        cleaned.remove(QString::fromUtf8("°"));
        bool ok = false;
        const int parsed = cleaned.toInt(&ok);
        if (ok && parsed == 0) {
            input = QStringLiteral("360") + suffix();
        } else {
            QDoubleSpinBox::fixup(input);
        }
    }
};

} // namespace UiHelpers
