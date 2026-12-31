#pragma once

#include <QtGui/QIcon>
#include <QtCore/QString>

class QPushButton;
struct ThemePalette;

namespace AviationIcons
{

struct TabIconSet
{
    QIcon normal;
    QIcon hover;
    QIcon selected;
};

/// Loads an embedded SVG resource, swaps the primary (#00D2FF) and accent (#FFAA00)
/// semantic color tokens, and returns a crisp DPI-aware vector QIcon.
QIcon themedSvgIcon(const QString& resourcePath, const QString& primaryColorHex, const QString& accentColorHex);

/// Builds the three cockpit-themed visual states (normal, hover, selected) for a tab icon.
TabIconSet makeTabIconSet(const QString& resourcePath, const ThemePalette& palette);
TabIconSet makeTabIconSet(const QString& resourcePath);

/// Installs or updates an event filter on a button to toggle between normalIcon and hoverIcon on pointer hover.
void installHoverIcon(QPushButton* button, const QIcon& normalIcon, const QIcon& hoverIcon);

} // namespace AviationIcons
