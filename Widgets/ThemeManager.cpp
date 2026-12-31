#include "ThemeManager.h"

#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtWidgets/QAbstractSpinBox>
#include <QtWidgets/QProxyStyle>
#include <QtWidgets/QStyleFactory>
#include <QtWidgets/QStyleOption>
#include <QtWidgets/QWidget>
#include <algorithm>

namespace {

class AviationProxyStyle final : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;

    QRect subControlRect(ComplexControl cc,
                         const QStyleOptionComplex* opt,
                         SubControl sc,
                         const QWidget* widget = nullptr) const override
    {
        if (cc == CC_SpinBox && opt) {
            const auto* sb = qstyleoption_cast<const QStyleOptionSpinBox*>(opt);
            if (sb && sb->buttonSymbols != QAbstractSpinBox::NoButtons) {
                const QRect r = opt->rect;
                const int btnW = std::min(20, std::max(1, r.width() / 3));
                const int halfH = r.height() / 2;
                const int btnX = std::max(r.left() + 1, r.right() - btnW);
                switch (sc) {
                case SC_SpinBoxUp:
                    return QRect(btnX, r.top() + 1, btnW, std::max(1, halfH - 1));
                case SC_SpinBoxDown:
                    return QRect(btnX, r.top() + halfH, btnW, std::max(1, r.height() - halfH - 1));
                case SC_SpinBoxEditField: {
                    const int left = r.left() + 2;
                    const int right = btnX - 2;
                    return QRect(left, r.top() + 2, std::max(1, right - left), std::max(1, r.height() - 4));
                }
                case SC_SpinBoxFrame:
                    return r;
                default:
                    break;
                }
            }
        }
        return QProxyStyle::subControlRect(cc, opt, sc, widget);
    }

    void drawPrimitive(PrimitiveElement element,
                       const QStyleOption* option,
                       QPainter* painter,
                       const QWidget* widget = nullptr) const override
    {
        if (option && painter &&
            (element == PE_IndicatorArrowDown ||
             element == PE_IndicatorSpinUp ||
             element == PE_IndicatorSpinDown)) {
            const auto& pal = ThemeManager::currentPalette();
            const bool disabled = !(option->state & QStyle::State_Enabled);
            const bool hovered = (option->state & QStyle::State_MouseOver) && !disabled;
            const bool pressed = (option->state & QStyle::State_Sunken) && !disabled;

            QColor arrowColor;
            if (disabled) {
                arrowColor = QColor(pal.textDisabled);
            } else if (pressed) {
                arrowColor = QColor(pal.primaryPressed);
            } else if (hovered) {
                arrowColor = QColor(pal.primaryHover);
            } else {
                arrowColor = QColor(pal.primary);
            }

            const QRectF r = option->rect;
            const qreal cx = r.center().x();
            const qreal cy = r.center().y();

            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);

            if (element == PE_IndicatorArrowDown) {
                const qreal hw = 4.0;
                const qreal hh = 2.2;
                QPainterPath chevron;
                chevron.moveTo(cx - hw, cy - hh);
                chevron.lineTo(cx, cy + hh);
                chevron.lineTo(cx + hw, cy - hh);
                painter->setPen(QPen(arrowColor, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter->setBrush(Qt::NoBrush);
                painter->drawPath(chevron);
            } else {
                const qreal hw = 3.5;
                const qreal hh = 2.0;
                const qreal dir = (element == PE_IndicatorSpinUp) ? -1.0 : 1.0;
                QPainterPath chevron;
                chevron.moveTo(cx - hw, cy - dir * hh);
                chevron.lineTo(cx, cy + dir * hh);
                chevron.lineTo(cx + hw, cy - dir * hh);
                painter->setPen(QPen(arrowColor, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter->setBrush(Qt::NoBrush);
                painter->drawPath(chevron);
            }

            painter->restore();
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
};

std::vector<ThemePalette> createThemes()
{
    std::vector<ThemePalette> themes;
    themes.reserve(5);

    // 1. Default (Current Avionics Dark Cyan Theme — exact v2.6.0 palette)
    {
        ThemePalette p;
        p.id = ThemeId::Default;
        p.key = QStringLiteral("default");
        p.displayName = QStringLiteral("Default (Avionics Dark)");

        p.windowBg = QStringLiteral("#12151B");
        p.paneBg = QStringLiteral("#161B24");
        p.groupBg = QStringLiteral("#181F2B");
        p.cardBg = QStringLiteral("#10141C");
        p.inputFocusBg = QStringLiteral("#131924");
        p.tabUnselectedBg = QStringLiteral("#1C232F");
        p.tabHoverBg = QStringLiteral("#242C3B");
        p.buttonBg = QStringLiteral("#1D2736");
        p.subtleBtnBg = QStringLiteral("#18202C");
        p.subtleBtnHoverBg = QStringLiteral("#202A3A");
        p.badgeBg = QStringLiteral("#1C2432");
        p.altRowBg = QStringLiteral("#151B26");
        p.disabledBg = QStringLiteral("#141923");
        p.primaryDisabledBg = QStringLiteral("#16242F");
        p.primaryDisabledBorder = QStringLiteral("#1F5C52");

        p.border = QStringLiteral("#283344");
        p.cardBorder = QStringLiteral("#253040");
        p.inputBorder = QStringLiteral("#313E52");
        p.scrollbarHandle = QStringLiteral("#2C3A4F");
        p.scrollbarBorder = QStringLiteral("#1E2633");

        p.primary = QStringLiteral("#00D2FF");
        p.primaryHover = QStringLiteral("#33DCFF");
        p.primaryPressed = QStringLiteral("#0099CC");
        p.onPrimary = QStringLiteral("#0F141D");
        p.secondary = QStringLiteral("#00FFC8");
        p.accent = QStringLiteral("#FFAA00");
        p.tertiary = QStringLiteral("#D090FF");
        p.neutralMetric = QStringLiteral("#B0C4DE");
        p.softPrimary = QStringLiteral("#66E0FF");
        p.roseMetric = QStringLiteral("#FF6080");
        p.coralMetric = QStringLiteral("#FF8080");

        p.textPrimary = QStringLiteral("#DCE4F0");
        p.textLabel = QStringLiteral("#B0C0D4");
        p.textMuted = QStringLiteral("#7D90A8");
        p.textDisabled = QStringLiteral("#5E7087");
        p.tabTextNormal = QStringLiteral("#8FA0B5");
        p.tabTextHover = QStringLiteral("#C5D4E8");
        p.tabIconNormalAccent = QStringLiteral("#5E94AE");

        p.safe = QStringLiteral("#00FF9D");
        p.caution = QStringLiteral("#FFAA00");
        p.danger = QStringLiteral("#FF4444");
        p.warnBannerDangerBg = QStringLiteral("#B42828");
        p.warnBannerCautionBg = QStringLiteral("#AA690A");
        p.warnBannerText = QStringLiteral("#FFFFFF");
        p.warnBannerBorder = QStringLiteral("#FF6060");
        p.statusActiveBg = QStringLiteral("#102420");
        p.statusBypassedBg = QStringLiteral("#241D10");

        p.plotOuterBg = QStringLiteral("#10141A");
        p.plotCanvasBg = QStringLiteral("#161B22");
        p.plotGrid = QStringLiteral("#283241");
        p.plotGridSubtle = QStringLiteral("#232D3A");
        p.plotFrame = QStringLiteral("#2E3A4C");
        p.plotOverlayBg = QStringLiteral("#101620");
        p.plotInnerGradCenter = QStringLiteral("#161B24");
        p.plotInnerGradMid = QStringLiteral("#0E1218");
        p.plotInnerGradEdge = QStringLiteral("#080A0E");
        p.vecHeading = QStringLiteral("#FF40A0");
        p.vecTrack = QStringLiteral("#00DCFF");
        p.vecWind = QStringLiteral("#FFB400");
        p.stallLine = QStringLiteral("#FF5A5A");
        p.isaRefLine = QStringLiteral("#6E9BCD");
        p.densityCurve = QStringLiteral("#00FF9D");
        p.envGradLow = QStringLiteral("#00FF9D");
        p.envGradMid = QStringLiteral("#00D2FF");
        p.envGradHigh = QStringLiteral("#FFB400");
        p.runwayFill = QStringLiteral("#28303C");
        p.runwayStroke = QStringLiteral("#64788C");
        p.runwayMarking = QStringLiteral("#FFFFFF");
        p.aircraftFill = QStringLiteral("#F0F8FF");
        p.hairlineCursor = QStringLiteral("#FF3737");

        themes.push_back(p);
    }

    // 2. Black & White (High-Contrast OLED Dark Monochrome)
    {
        ThemePalette p;
        p.id = ThemeId::BlackAndWhite;
        p.key = QStringLiteral("black_white");
        p.displayName = QStringLiteral("Black & White");

        p.windowBg = QStringLiteral("#000000");
        p.paneBg = QStringLiteral("#070707");
        p.groupBg = QStringLiteral("#0D0D0D");
        p.cardBg = QStringLiteral("#040404");
        p.inputFocusBg = QStringLiteral("#121212");
        p.tabUnselectedBg = QStringLiteral("#0F0F0F");
        p.tabHoverBg = QStringLiteral("#1C1C1C");
        p.buttonBg = QStringLiteral("#121212");
        p.subtleBtnBg = QStringLiteral("#0D0D0D");
        p.subtleBtnHoverBg = QStringLiteral("#1F1F1F");
        p.badgeBg = QStringLiteral("#111111");
        p.altRowBg = QStringLiteral("#0E0E0E");
        p.disabledBg = QStringLiteral("#080808");
        p.primaryDisabledBg = QStringLiteral("#181818");
        p.primaryDisabledBorder = QStringLiteral("#707070");

        p.border = QStringLiteral("#3D3D3D");
        p.cardBorder = QStringLiteral("#333333");
        p.inputBorder = QStringLiteral("#525252");
        p.scrollbarHandle = QStringLiteral("#4A4A4A");
        p.scrollbarBorder = QStringLiteral("#262626");

        p.primary = QStringLiteral("#FFFFFF");
        p.primaryHover = QStringLiteral("#E6E6E6");
        p.primaryPressed = QStringLiteral("#CCCCCC");
        p.onPrimary = QStringLiteral("#000000");
        p.secondary = QStringLiteral("#F0F0F0");
        p.accent = QStringLiteral("#D4D4D4");
        p.tertiary = QStringLiteral("#BDBDBD");
        p.neutralMetric = QStringLiteral("#E0E0E0");
        p.softPrimary = QStringLiteral("#FAFAFA");
        p.roseMetric = QStringLiteral("#CCCCCC");
        p.coralMetric = QStringLiteral("#C2C2C2");

        p.textPrimary = QStringLiteral("#FFFFFF");
        p.textLabel = QStringLiteral("#DCDCDC");
        p.textMuted = QStringLiteral("#9E9E9E");
        p.textDisabled = QStringLiteral("#5C5C5C");
        p.tabTextNormal = QStringLiteral("#A6A6A6");
        p.tabTextHover = QStringLiteral("#E8E8E8");
        p.tabIconNormalAccent = QStringLiteral("#757575");

        p.safe = QStringLiteral("#FFFFFF");
        p.caution = QStringLiteral("#D4D4D4");
        p.danger = QStringLiteral("#E8E8E8");
        p.warnBannerDangerBg = QStringLiteral("#1F1F1F");
        p.warnBannerCautionBg = QStringLiteral("#171717");
        p.warnBannerText = QStringLiteral("#FFFFFF");
        p.warnBannerBorder = QStringLiteral("#FFFFFF");
        p.statusActiveBg = QStringLiteral("#181818");
        p.statusBypassedBg = QStringLiteral("#121212");

        p.plotOuterBg = QStringLiteral("#000000");
        p.plotCanvasBg = QStringLiteral("#080808");
        p.plotGrid = QStringLiteral("#262626");
        p.plotGridSubtle = QStringLiteral("#1C1C1C");
        p.plotFrame = QStringLiteral("#454545");
        p.plotOverlayBg = QStringLiteral("#0A0A0A");
        p.plotInnerGradCenter = QStringLiteral("#141414");
        p.plotInnerGradMid = QStringLiteral("#0A0A0A");
        p.plotInnerGradEdge = QStringLiteral("#020202");
        p.vecHeading = QStringLiteral("#CCCCCC");
        p.vecTrack = QStringLiteral("#FFFFFF");
        p.vecWind = QStringLiteral("#9E9E9E");
        p.stallLine = QStringLiteral("#B8B8B8");
        p.isaRefLine = QStringLiteral("#8C8C8C");
        p.densityCurve = QStringLiteral("#D8D8D8");
        p.envGradLow = QStringLiteral("#FFFFFF");
        p.envGradMid = QStringLiteral("#B8B8B8");
        p.envGradHigh = QStringLiteral("#7A7A7A");
        p.runwayFill = QStringLiteral("#171717");
        p.runwayStroke = QStringLiteral("#8A8A8A");
        p.runwayMarking = QStringLiteral("#FFFFFF");
        p.aircraftFill = QStringLiteral("#FFFFFF");
        p.hairlineCursor = QStringLiteral("#FFFFFF");

        themes.push_back(p);
    }

    // 3. Dark Red Tech Neon (Obsidian Crimson & Neon Red HUD)
    {
        ThemePalette p;
        p.id = ThemeId::DarkRedTechNeon;
        p.key = QStringLiteral("dark_red_neon");
        p.displayName = QStringLiteral("Dark Red Tech Neon");

        p.windowBg = QStringLiteral("#0B0406");
        p.paneBg = QStringLiteral("#12070A");
        p.groupBg = QStringLiteral("#190A0F");
        p.cardBg = QStringLiteral("#0E0508");
        p.inputFocusBg = QStringLiteral("#1F0C12");
        p.tabUnselectedBg = QStringLiteral("#18090E");
        p.tabHoverBg = QStringLiteral("#260F17");
        p.buttonBg = QStringLiteral("#220C13");
        p.subtleBtnBg = QStringLiteral("#17090D");
        p.subtleBtnHoverBg = QStringLiteral("#291018");
        p.badgeBg = QStringLiteral("#1E0B11");
        p.altRowBg = QStringLiteral("#15080C");
        p.disabledBg = QStringLiteral("#12060A");
        p.primaryDisabledBg = QStringLiteral("#290C15");
        p.primaryDisabledBorder = QStringLiteral("#7A2036");

        p.border = QStringLiteral("#3E1520");
        p.cardBorder = QStringLiteral("#36121C");
        p.inputBorder = QStringLiteral("#541C2B");
        p.scrollbarHandle = QStringLiteral("#5C1F30");
        p.scrollbarBorder = QStringLiteral("#2A0E16");

        p.primary = QStringLiteral("#FF1E42");
        p.primaryHover = QStringLiteral("#FF4764");
        p.primaryPressed = QStringLiteral("#D91434");
        p.onPrimary = QStringLiteral("#0B0406");
        p.secondary = QStringLiteral("#FF6B81");
        p.accent = QStringLiteral("#FF8C38");
        p.tertiary = QStringLiteral("#FF499E");
        p.neutralMetric = QStringLiteral("#E0A8B2");
        p.softPrimary = QStringLiteral("#FF526D");
        p.roseMetric = QStringLiteral("#FF9478");
        p.coralMetric = QStringLiteral("#FF758F");

        p.textPrimary = QStringLiteral("#F8E2E6");
        p.textLabel = QStringLiteral("#D9AEB7");
        p.textMuted = QStringLiteral("#9E6B76");
        p.textDisabled = QStringLiteral("#664049");
        p.tabTextNormal = QStringLiteral("#B07A85");
        p.tabTextHover = QStringLiteral("#F5CED6");
        p.tabIconNormalAccent = QStringLiteral("#99384D");

        p.safe = QStringLiteral("#2EE59D");
        p.caution = QStringLiteral("#FFA826");
        p.danger = QStringLiteral("#FF3355");
        p.warnBannerDangerBg = QStringLiteral("#590A18");
        p.warnBannerCautionBg = QStringLiteral("#4D2A06");
        p.warnBannerText = QStringLiteral("#FFFFFF");
        p.warnBannerBorder = QStringLiteral("#FFB3C0");
        p.statusActiveBg = QStringLiteral("#0E261C");
        p.statusBypassedBg = QStringLiteral("#2B1C08");

        p.plotOuterBg = QStringLiteral("#0A0406");
        p.plotCanvasBg = QStringLiteral("#12070B");
        p.plotGrid = QStringLiteral("#30111A");
        p.plotGridSubtle = QStringLiteral("#240C13");
        p.plotFrame = QStringLiteral("#4A1927");
        p.plotOverlayBg = QStringLiteral("#17080D");
        p.plotInnerGradCenter = QStringLiteral("#1C0A10");
        p.plotInnerGradMid = QStringLiteral("#12060A");
        p.plotInnerGradEdge = QStringLiteral("#080305");
        p.vecHeading = QStringLiteral("#FF8C38");
        p.vecTrack = QStringLiteral("#FF1E42");
        p.vecWind = QStringLiteral("#FFD166");
        p.stallLine = QStringLiteral("#FF5C77");
        p.isaRefLine = QStringLiteral("#B86B7D");
        p.densityCurve = QStringLiteral("#FF8C38");
        p.envGradLow = QStringLiteral("#FF1E42");
        p.envGradMid = QStringLiteral("#FF499E");
        p.envGradHigh = QStringLiteral("#FF8C38");
        p.runwayFill = QStringLiteral("#241016");
        p.runwayStroke = QStringLiteral("#7A3548");
        p.runwayMarking = QStringLiteral("#FFE8EC");
        p.aircraftFill = QStringLiteral("#FFF0F3");
        p.hairlineCursor = QStringLiteral("#FF1E42");

        themes.push_back(p);
    }

    // 4. Blue Sky & Dusk (Twilight Horizon Navy, Sky Blue & Sunset Apricot)
    {
        ThemePalette p;
        p.id = ThemeId::BlueSkyDusk;
        p.key = QStringLiteral("blue_sky_dusk");
        p.displayName = QStringLiteral("Blue Sky & Dusk");

        p.windowBg = QStringLiteral("#111A2B");
        p.paneBg = QStringLiteral("#162238");
        p.groupBg = QStringLiteral("#1C2B47");
        p.cardBg = QStringLiteral("#0E1726");
        p.inputFocusBg = QStringLiteral("#192842");
        p.tabUnselectedBg = QStringLiteral("#192740");
        p.tabHoverBg = QStringLiteral("#233657");
        p.buttonBg = QStringLiteral("#1F3150");
        p.subtleBtnBg = QStringLiteral("#182740");
        p.subtleBtnHoverBg = QStringLiteral("#24395C");
        p.badgeBg = QStringLiteral("#1D2E4C");
        p.altRowBg = QStringLiteral("#142034");
        p.disabledBg = QStringLiteral("#121D30");
        p.primaryDisabledBg = QStringLiteral("#17304A");
        p.primaryDisabledBorder = QStringLiteral("#3B78A3");

        p.border = QStringLiteral("#2F4770");
        p.cardBorder = QStringLiteral("#293E63");
        p.inputBorder = QStringLiteral("#3B598A");
        p.scrollbarHandle = QStringLiteral("#3D5B8C");
        p.scrollbarBorder = QStringLiteral("#213454");

        p.primary = QStringLiteral("#56C8FF");
        p.primaryHover = QStringLiteral("#7DD6FF");
        p.primaryPressed = QStringLiteral("#33B1F0");
        p.onPrimary = QStringLiteral("#0D1626");
        p.secondary = QStringLiteral("#99E2FF");
        p.accent = QStringLiteral("#FF9E5E");
        p.tertiary = QStringLiteral("#E29EFF");
        p.neutralMetric = QStringLiteral("#B8D0F0");
        p.softPrimary = QStringLiteral("#78D5FF");
        p.roseMetric = QStringLiteral("#FF858D");
        p.coralMetric = QStringLiteral("#FFB07A");

        p.textPrimary = QStringLiteral("#ECF3FF");
        p.textLabel = QStringLiteral("#B8CCE8");
        p.textMuted = QStringLiteral("#85A0C4");
        p.textDisabled = QStringLiteral("#566E91");
        p.tabTextNormal = QStringLiteral("#94B0D6");
        p.tabTextHover = QStringLiteral("#DCEBFA");
        p.tabIconNormalAccent = QStringLiteral("#B37E62");

        p.safe = QStringLiteral("#4AE8B8");
        p.caution = QStringLiteral("#FFB35C");
        p.danger = QStringLiteral("#FF616E");
        p.warnBannerDangerBg = QStringLiteral("#9E2A35");
        p.warnBannerCautionBg = QStringLiteral("#99581A");
        p.warnBannerText = QStringLiteral("#FFFFFF");
        p.warnBannerBorder = QStringLiteral("#FF8A94");
        p.statusActiveBg = QStringLiteral("#12302B");
        p.statusBypassedBg = QStringLiteral("#332215");

        p.plotOuterBg = QStringLiteral("#0F1828");
        p.plotCanvasBg = QStringLiteral("#152136");
        p.plotGrid = QStringLiteral("#273C5E");
        p.plotGridSubtle = QStringLiteral("#1E304D");
        p.plotFrame = QStringLiteral("#365280");
        p.plotOverlayBg = QStringLiteral("#121D30");
        p.plotInnerGradCenter = QStringLiteral("#1B2A45");
        p.plotInnerGradMid = QStringLiteral("#131F33");
        p.plotInnerGradEdge = QStringLiteral("#0C1424");
        p.vecHeading = QStringLiteral("#FF8A9E");
        p.vecTrack = QStringLiteral("#56C8FF");
        p.vecWind = QStringLiteral("#FFB067");
        p.stallLine = QStringLiteral("#FF6B7A");
        p.isaRefLine = QStringLiteral("#84A9D6");
        p.densityCurve = QStringLiteral("#4AE8B8");
        p.envGradLow = QStringLiteral("#56C8FF");
        p.envGradMid = QStringLiteral("#A992FF");
        p.envGradHigh = QStringLiteral("#FF9E5E");
        p.runwayFill = QStringLiteral("#243552");
        p.runwayStroke = QStringLiteral("#6583B0");
        p.runwayMarking = QStringLiteral("#F2F7FF");
        p.aircraftFill = QStringLiteral("#F0F6FF");
        p.hairlineCursor = QStringLiteral("#56C8FF");

        themes.push_back(p);
    }

    // 5. Gold & Black (Executive Obsidian Flight Deck & 24k Brushed Gold)
    {
        ThemePalette p;
        p.id = ThemeId::GoldAndBlack;
        p.key = QStringLiteral("gold_black");
        p.displayName = QStringLiteral("Gold & Black");

        p.windowBg = QStringLiteral("#09090B");
        p.paneBg = QStringLiteral("#0F0F12");
        p.groupBg = QStringLiteral("#151411");
        p.cardBg = QStringLiteral("#0B0B0D");
        p.inputFocusBg = QStringLiteral("#191712");
        p.tabUnselectedBg = QStringLiteral("#131316");
        p.tabHoverBg = QStringLiteral("#1E1C17");
        p.buttonBg = QStringLiteral("#1C1912");
        p.subtleBtnBg = QStringLiteral("#141310");
        p.subtleBtnHoverBg = QStringLiteral("#221E15");
        p.badgeBg = QStringLiteral("#181610");
        p.altRowBg = QStringLiteral("#12110E");
        p.disabledBg = QStringLiteral("#0E0E10");
        p.primaryDisabledBg = QStringLiteral("#241F11");
        p.primaryDisabledBorder = QStringLiteral("#705B20");

        p.border = QStringLiteral("#332D1E");
        p.cardBorder = QStringLiteral("#2B261A");
        p.inputBorder = QStringLiteral("#473E28");
        p.scrollbarHandle = QStringLiteral("#4D422A");
        p.scrollbarBorder = QStringLiteral("#242016");

        p.primary = QStringLiteral("#F0B90B");
        p.primaryHover = QStringLiteral("#F8CA38");
        p.primaryPressed = QStringLiteral("#C99700");
        p.onPrimary = QStringLiteral("#0B0B0D");
        p.secondary = QStringLiteral("#FFE082");
        p.accent = QStringLiteral("#EA8C1E");
        p.tertiary = QStringLiteral("#D6B87C");
        p.neutralMetric = QStringLiteral("#D4CBB8");
        p.softPrimary = QStringLiteral("#F5CB42");
        p.roseMetric = QStringLiteral("#F08060");
        p.coralMetric = QStringLiteral("#E69A5C");

        p.textPrimary = QStringLiteral("#F4EFE4");
        p.textLabel = QStringLiteral("#C9C0AE");
        p.textMuted = QStringLiteral("#918775");
        p.textDisabled = QStringLiteral("#5C5549");
        p.tabTextNormal = QStringLiteral("#A39883");
        p.tabTextHover = QStringLiteral("#EAE1CE");
        p.tabIconNormalAccent = QStringLiteral("#8A7032");

        p.safe = QStringLiteral("#52E09B");
        p.caution = QStringLiteral("#F59E0B");
        p.danger = QStringLiteral("#FF4D4D");
        p.warnBannerDangerBg = QStringLiteral("#8F1F1F");
        p.warnBannerCautionBg = QStringLiteral("#7D4E08");
        p.warnBannerText = QStringLiteral("#FFFFFF");
        p.warnBannerBorder = QStringLiteral("#FF7A7A");
        p.statusActiveBg = QStringLiteral("#12261C");
        p.statusBypassedBg = QStringLiteral("#261D0B");

        p.plotOuterBg = QStringLiteral("#0A0A0C");
        p.plotCanvasBg = QStringLiteral("#111114");
        p.plotGrid = QStringLiteral("#292419");
        p.plotGridSubtle = QStringLiteral("#1F1C14");
        p.plotFrame = QStringLiteral("#3D3523");
        p.plotOverlayBg = QStringLiteral("#13120F");
        p.plotInnerGradCenter = QStringLiteral("#1A1813");
        p.plotInnerGradMid = QStringLiteral("#11100D");
        p.plotInnerGradEdge = QStringLiteral("#080809");
        p.vecHeading = QStringLiteral("#FF8C42");
        p.vecTrack = QStringLiteral("#F0B90B");
        p.vecWind = QStringLiteral("#FFE082");
        p.stallLine = QStringLiteral("#FF5757");
        p.isaRefLine = QStringLiteral("#9E9176");
        p.densityCurve = QStringLiteral("#FFE082");
        p.envGradLow = QStringLiteral("#F0B90B");
        p.envGradMid = QStringLiteral("#D6B87C");
        p.envGradHigh = QStringLiteral("#EA8C1E");
        p.runwayFill = QStringLiteral("#211F1A");
        p.runwayStroke = QStringLiteral("#736851");
        p.runwayMarking = QStringLiteral("#FAF5E8");
        p.aircraftFill = QStringLiteral("#FFF8E6");
        p.hairlineCursor = QStringLiteral("#F0B90B");

        themes.push_back(p);
    }

    return themes;
}

} // namespace

ThemeManager::ThemeManager(QObject* parent)
    : QObject(parent)
{
}

ThemeManager& ThemeManager::instance()
{
    static ThemeManager mgr;
    return mgr;
}

const std::vector<ThemePalette>& ThemeManager::allThemes()
{
    static const std::vector<ThemePalette> themes = createThemes();
    return themes;
}

const ThemePalette& ThemeManager::paletteFor(ThemeId id)
{
    const auto& themes = allThemes();
    const size_t idx = static_cast<size_t>(id);
    if (idx < themes.size()) {
        return themes[idx];
    }
    return themes.front();
}

const ThemePalette& ThemeManager::currentPalette()
{
    return paletteFor(instance().currentThemeId());
}

void ThemeManager::setTheme(ThemeId id)
{
    if (m_currentId == id) {
        return;
    }
    m_currentId = id;
    emit themeChanged(paletteFor(m_currentId));
}

ThemeId ThemeManager::themeFromKey(const QString& key)
{
    const QString cleaned = key.trimmed().toLower();
    for (const auto& pal : allThemes()) {
        if (pal.key == cleaned) {
            return pal.id;
        }
    }
    return ThemeId::Default;
}

QString ThemeManager::themeToKey(ThemeId id)
{
    return paletteFor(id).key;
}

QString ThemeManager::roleColorHex(const ThemePalette& pal, CardRole role)
{
    switch (role) {
    case CardRole::Primary:     return pal.primary;
    case CardRole::Secondary:   return pal.secondary;
    case CardRole::Accent:      return pal.accent;
    case CardRole::Tertiary:    return pal.tertiary;
    case CardRole::Neutral:     return pal.neutralMetric;
    case CardRole::SoftPrimary: return pal.softPrimary;
    case CardRole::Rose:        return pal.roseMetric;
    case CardRole::Coral:       return pal.coralMetric;
    case CardRole::Positive:    return pal.safe;
    case CardRole::Caution:     return pal.caution;
    case CardRole::Danger:      return pal.danger;
    }
    return pal.primary;
}

QStyle* ThemeManager::createApplicationStyle()
{
    return new AviationProxyStyle(QStyleFactory::create(QStringLiteral("Fusion")));
}

QString ThemeManager::buildStyleSheet(const ThemePalette& pal)
{
    QString qss = QStringLiteral(R"(
        QMainWindow {
            background-color: @WINDOW_BG@;
        }
        QDialog, QMessageBox {
            background-color: @WINDOW_BG@;
            color: @TEXT_PRIMARY@;
        }
        QMessageBox QLabel {
            color: @TEXT_PRIMARY@;
        }
        QWidget {
            color: @TEXT_PRIMARY@;
            font-family: 'Segoe UI', 'SF Pro Display', Roboto, sans-serif;
            font-size: 9.5pt;
        }
        QWidget#telemetryCard {
            background-color: @CARD_BG@;
            border: 1px solid @CARD_BORDER@;
            border-radius: 6px;
        }
        QLabel#telemetryCardTitle {
            color: @TEXT_MUTED@;
            font-size: 8.0pt;
            font-weight: bold;
        }
        QLabel#telemetryCardTitleCompact {
            color: @TEXT_MUTED@;
            font-size: 7.5pt;
            font-weight: bold;
        }
        QLabel#appLogoLabel {
            color: @PRIMARY@;
            font-size: 13pt;
            font-weight: bold;
            letter-spacing: 1.4px;
        }
        QLabel#headerFieldLabel {
            color: @TAB_TEXT_NORMAL@;
            font-weight: bold;
            font-size: 8.8pt;
        }
        QLabel#aircraftInfoBadge {
            background-color: @BADGE_BG@;
            color: @SECONDARY@;
            padding: 4px 8px;
            border-radius: 4px;
            font-weight: bold;
            font-size: 8.5pt;
            border: 1px solid @BORDER@;
        }
        QLabel#mutedNoteLabel {
            color: @TEXT_MUTED@;
            font-size: 8.5pt;
        }
        QLabel#disclaimerFooterLabel {
            color: @TEXT_MUTED@;
            font-size: 8pt;
            padding: 1px 4px;
        }
        QTabWidget::pane {
            border: 1px solid @BORDER@;
            background-color: @PANE_BG@;
            border-radius: 6px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: @TAB_UNSELECTED_BG@;
            color: @TAB_TEXT_NORMAL@;
            padding: 8px 5px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            border: 1px solid @BORDER@;
            border-bottom: none;
            margin-right: 1px;
            font-size: 9pt;
            font-weight: bold;
        }
        QTabBar::tab:selected {
            background-color: @PANE_BG@;
            color: @PRIMARY@;
            border-top: 3px solid @PRIMARY@;
        }
        QTabBar::tab:hover:!selected {
            background-color: @TAB_HOVER_BG@;
            color: @TAB_TEXT_HOVER@;
        }
        QTabBar QToolButton {
            background-color: @TAB_UNSELECTED_BG@;
            color: @PRIMARY@;
            border: 1px solid @BORDER@;
            border-radius: 4px;
            margin: 2px;
        }
        QTabBar QToolButton:hover {
            background-color: @TAB_HOVER_BG@;
            border-color: @PRIMARY@;
        }
        QTabBar QToolButton:disabled {
            color: @TEXT_DISABLED@;
            border-color: @SCROLLBAR_BORDER@;
        }
        QGroupBox {
            background-color: @GROUP_BG@;
            border: 1px solid @BORDER@;
            border-radius: 8px;
            margin-top: 14px;
            font-weight: bold;
            color: @PRIMARY@;
            padding: 12px 8px 8px 8px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 12px;
            padding: 0 6px;
            background-color: @GROUP_BG@;
        }
        QLabel {
            color: @TEXT_LABEL@;
            background: transparent;
            border: none;
        }
        QCheckBox {
            color: @TEXT_LABEL@;
            font-weight: bold;
            spacing: 6px;
        }
        QCheckBox::indicator {
            width: 15px;
            height: 15px;
            border: 1px solid @INPUT_BORDER@;
            border-radius: 3px;
            background-color: @CARD_BG@;
        }
        QCheckBox::indicator:checked {
            background-color: @PRIMARY@;
            border-color: @PRIMARY@;
        }
        QComboBox {
            background-color: @CARD_BG@;
            border: 1px solid @INPUT_BORDER@;
            border-radius: 5px;
            padding: 5px 6px 5px 10px;
            color: @SECONDARY@;
            font-weight: bold;
            selection-background-color: @PRIMARY@;
            selection-color: @ON_PRIMARY@;
        }
        QLineEdit {
            background-color: @CARD_BG@;
            border: 1px solid @INPUT_BORDER@;
            border-radius: 5px;
            padding: 5px 8px;
            color: @SECONDARY@;
            font-weight: bold;
            selection-background-color: @PRIMARY@;
            selection-color: @ON_PRIMARY@;
        }
        QComboBox:focus, QLineEdit:focus {
            border: 1px solid @PRIMARY@;
            background-color: @INPUT_FOCUS_BG@;
        }
        QDoubleSpinBox, QSpinBox {
            background-color: @CARD_BG@;
            border: 1px solid @INPUT_BORDER@;
            border-radius: 5px;
            padding-top: 4px;
            padding-bottom: 4px;
            padding-left: 6px;
            padding-right: 6px;
            color: @SECONDARY@;
            font-weight: bold;
            selection-background-color: @PRIMARY@;
            selection-color: @ON_PRIMARY@;
            min-height: 22px;
        }
        QDoubleSpinBox:focus, QSpinBox:focus {
            border: 1px solid @PRIMARY@;
            background-color: @INPUT_FOCUS_BG@;
        }
        QDoubleSpinBox:disabled, QSpinBox:disabled {
            color: @TEXT_DISABLED@;
            background-color: @DISABLED_BG@;
            border-color: @SCROLLBAR_BORDER@;
        }
        QComboBox QAbstractItemView {
            background-color: @GROUP_BG@;
            color: @TEXT_PRIMARY@;
            selection-background-color: @PRIMARY@;
            selection-color: @ON_PRIMARY@;
            border: 1px solid @INPUT_BORDER@;
            padding: 4px;
            outline: 0px;
        }
        QComboBox QAbstractItemView::item {
            min-height: 24px;
            padding: 3px 10px;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: @BORDER@;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: @PRIMARY@;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: @TEXT_PRIMARY@;
            border: 2px solid @PRIMARY@;
            width: 16px;
            margin-top: -6px;
            margin-bottom: -6px;
            border-radius: 8px;
        }
        QPushButton {
            background-color: @BUTTON_BG@;
            color: @PRIMARY@;
            border: 1px solid @PRIMARY@;
            border-radius: 5px;
            padding: 6px 12px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: @PRIMARY@;
            color: @ON_PRIMARY@;
        }
        QPushButton:pressed {
            background-color: @PRIMARY_PRESSED@;
            color: @ON_PRIMARY@;
        }
        QPushButton#primaryActionBtn {
            background-color: @PRIMARY@;
            color: @ON_PRIMARY@;
            border: none;
            border-radius: 4px;
            padding: 6px 12px;
            font-weight: bold;
        }
        QPushButton#primaryActionBtn:hover {
            background-color: @PRIMARY_HOVER@;
            color: @ON_PRIMARY@;
        }
        QPushButton#primaryActionBtn:pressed {
            background-color: @PRIMARY_PRESSED@;
            color: @ON_PRIMARY@;
        }
        QPushButton#primaryActionBtn:disabled {
            background-color: @PRIMARY_DISABLED_BG@;
            color: @SECONDARY@;
            border: 1px solid @PRIMARY_DISABLED_BORDER@;
        }
        QPushButton#subtleHeaderBtn {
            background-color: @SUBTLE_BTN_BG@;
            color: @TAB_TEXT_NORMAL@;
            border: 1px solid @BORDER@;
            border-radius: 4px;
            padding: 5px 8px;
            font-weight: bold;
            font-size: 8.5pt;
        }
        QPushButton#subtleHeaderBtn:hover {
            border-color: @PRIMARY@;
            color: @TEXT_PRIMARY@;
            background-color: @SUBTLE_BTN_HOVER_BG@;
        }
        QTextEdit {
            background-color: @CARD_BG@;
            border: 1px solid @BORDER@;
            border-radius: 6px;
            color: @TEXT_LABEL@;
            font-family: 'Consolas', 'Courier New', monospace;
            padding: 8px;
        }
        QScrollArea {
            border: none;
            background-color: transparent;
        }
        QScrollArea > QWidget > QWidget {
            background-color: transparent;
        }
        QAbstractScrollArea::corner {
            background-color: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background-color: @CARD_BG@;
            width: 10px;
            margin: 2px 0px 2px 0px;
            border: 1px solid @SCROLLBAR_BORDER@;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background-color: @SCROLLBAR_HANDLE@;
            min-height: 28px;
            border-radius: 4px;
            margin: 1px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: @PRIMARY@;
        }
        QScrollBar::handle:vertical:pressed {
            background-color: @PRIMARY_PRESSED@;
        }
        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
            border: none;
            background: none;
        }
        QScrollBar::add-page:vertical,
        QScrollBar::sub-page:vertical {
            background: none;
        }
        QScrollBar:horizontal {
            background-color: @CARD_BG@;
            height: 10px;
            margin: 0px 2px 0px 2px;
            border: 1px solid @SCROLLBAR_BORDER@;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal {
            background-color: @SCROLLBAR_HANDLE@;
            min-width: 28px;
            border-radius: 4px;
            margin: 1px;
        }
        QScrollBar::handle:horizontal:hover {
            background-color: @PRIMARY@;
        }
        QScrollBar::handle:horizontal:pressed {
            background-color: @PRIMARY_PRESSED@;
        }
        QScrollBar::add-line:horizontal,
        QScrollBar::sub-line:horizontal {
            width: 0px;
            border: none;
            background: none;
        }
        QScrollBar::add-page:horizontal,
        QScrollBar::sub-page:horizontal {
            background: none;
        }
    )");

    qss.replace(QStringLiteral("@WINDOW_BG@"), pal.windowBg);
    qss.replace(QStringLiteral("@PANE_BG@"), pal.paneBg);
    qss.replace(QStringLiteral("@GROUP_BG@"), pal.groupBg);
    qss.replace(QStringLiteral("@CARD_BG@"), pal.cardBg);
    qss.replace(QStringLiteral("@INPUT_FOCUS_BG@"), pal.inputFocusBg);
    qss.replace(QStringLiteral("@TAB_UNSELECTED_BG@"), pal.tabUnselectedBg);
    qss.replace(QStringLiteral("@TAB_HOVER_BG@"), pal.tabHoverBg);
    qss.replace(QStringLiteral("@BUTTON_BG@"), pal.buttonBg);
    qss.replace(QStringLiteral("@SUBTLE_BTN_BG@"), pal.subtleBtnBg);
    qss.replace(QStringLiteral("@SUBTLE_BTN_HOVER_BG@"), pal.subtleBtnHoverBg);
    qss.replace(QStringLiteral("@BADGE_BG@"), pal.badgeBg);
    qss.replace(QStringLiteral("@DISABLED_BG@"), pal.disabledBg);
    qss.replace(QStringLiteral("@PRIMARY_DISABLED_BG@"), pal.primaryDisabledBg);
    qss.replace(QStringLiteral("@PRIMARY_DISABLED_BORDER@"), pal.primaryDisabledBorder);

    qss.replace(QStringLiteral("@BORDER@"), pal.border);
    qss.replace(QStringLiteral("@CARD_BORDER@"), pal.cardBorder);
    qss.replace(QStringLiteral("@INPUT_BORDER@"), pal.inputBorder);
    qss.replace(QStringLiteral("@SCROLLBAR_HANDLE@"), pal.scrollbarHandle);
    qss.replace(QStringLiteral("@SCROLLBAR_BORDER@"), pal.scrollbarBorder);

    qss.replace(QStringLiteral("@PRIMARY@"), pal.primary);
    qss.replace(QStringLiteral("@PRIMARY_HOVER@"), pal.primaryHover);
    qss.replace(QStringLiteral("@PRIMARY_PRESSED@"), pal.primaryPressed);
    qss.replace(QStringLiteral("@ON_PRIMARY@"), pal.onPrimary);
    qss.replace(QStringLiteral("@SECONDARY@"), pal.secondary);

    qss.replace(QStringLiteral("@TEXT_PRIMARY@"), pal.textPrimary);
    qss.replace(QStringLiteral("@TEXT_LABEL@"), pal.textLabel);
    qss.replace(QStringLiteral("@TEXT_MUTED@"), pal.textMuted);
    qss.replace(QStringLiteral("@TEXT_DISABLED@"), pal.textDisabled);
    qss.replace(QStringLiteral("@TAB_TEXT_NORMAL@"), pal.tabTextNormal);
    qss.replace(QStringLiteral("@TAB_TEXT_HOVER@"), pal.tabTextHover);

    return qss;
}
