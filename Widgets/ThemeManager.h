#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtGui/QColor>
#include <vector>

class QStyle;

enum class ThemeId {
    Default = 0,
    BlackAndWhite = 1,
    DarkRedTechNeon = 2,
    BlueSkyDusk = 3,
    GoldAndBlack = 4
};

enum class CardRole {
    Primary = 0,
    Secondary,
    Accent,
    Tertiary,
    Neutral,
    SoftPrimary,
    Rose,
    Coral,
    Positive,
    Caution,
    Danger
};

struct ThemePalette {
    ThemeId id = ThemeId::Default;
    QString key;
    QString displayName;

    // Chrome & surfaces
    QString windowBg;
    QString paneBg;
    QString groupBg;
    QString cardBg;
    QString inputFocusBg;
    QString tabUnselectedBg;
    QString tabHoverBg;
    QString buttonBg;
    QString subtleBtnBg;
    QString subtleBtnHoverBg;
    QString badgeBg;
    QString altRowBg;
    QString disabledBg;
    QString primaryDisabledBg;
    QString primaryDisabledBorder;

    // Borders & scrollbars
    QString border;
    QString cardBorder;
    QString inputBorder;
    QString scrollbarHandle;
    QString scrollbarBorder;

    // Accents & telemetry metric roles
    QString primary;
    QString primaryHover;
    QString primaryPressed;
    QString onPrimary;
    QString secondary;
    QString accent;
    QString tertiary;
    QString neutralMetric;
    QString softPrimary;
    QString roseMetric;
    QString coralMetric;

    // Text hierarchy
    QString textPrimary;
    QString textLabel;
    QString textMuted;
    QString textDisabled;
    QString tabTextNormal;
    QString tabTextHover;
    QString tabIconNormalAccent;

    // Operational status & warning banners
    QString safe;
    QString caution;
    QString danger;
    QString warnBannerDangerBg;
    QString warnBannerCautionBg;
    QString warnBannerText;
    QString warnBannerBorder;
    QString statusActiveBg;
    QString statusBypassedBg;

    // Plots & custom QPainter instruments
    QString plotOuterBg;
    QString plotCanvasBg;
    QString plotGrid;
    QString plotGridSubtle;
    QString plotFrame;
    QString plotOverlayBg;
    QString plotInnerGradCenter;
    QString plotInnerGradMid;
    QString plotInnerGradEdge;
    QString vecHeading;
    QString vecTrack;
    QString vecWind;
    QString stallLine;
    QString isaRefLine;
    QString densityCurve;
    QString envGradLow;
    QString envGradMid;
    QString envGradHigh;
    QString runwayFill;
    QString runwayStroke;
    QString runwayMarking;
    QString aircraftFill;
    QString hairlineCursor;

    static QColor color(const QString& hex, int alpha = 255)
    {
        QColor c(hex);
        if (alpha < 255) {
            c.setAlpha(alpha);
        }
        return c;
    }
};

class ThemeManager : public QObject {
    Q_OBJECT

public:
    static ThemeManager& instance();
    static const ThemePalette& currentPalette();
    static const std::vector<ThemePalette>& allThemes();
    static const ThemePalette& paletteFor(ThemeId id);

    ThemeId currentThemeId() const { return m_currentId; }
    void setTheme(ThemeId id);

    static QString buildStyleSheet(const ThemePalette& pal);
    static QStyle* createApplicationStyle();
    static QString roleColorHex(const ThemePalette& pal, CardRole role);
    static ThemeId themeFromKey(const QString& key);
    static QString themeToKey(ThemeId id);

signals:
    void themeChanged(const ThemePalette& palette);

private:
    explicit ThemeManager(QObject* parent = nullptr);

    ThemeId m_currentId = ThemeId::Default;
};
