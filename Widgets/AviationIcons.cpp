#include "AviationIcons.h"
#include "ThemeManager.h"

#include <QtCore/QByteArray>
#include <QtCore/QEvent>
#include <QtCore/QFile>
#include <QtCore/QObject>
#include <QtGui/QIconEngine>
#include <QtGui/QPainter>
#include <QtGui/QPixmap>
#include <QtSvg/QSvgRenderer>
#include <QtWidgets/QPushButton>
#include <algorithm>
#include <cmath>

namespace {

class SvgIconEngine final : public QIconEngine
{
public:
    explicit SvgIconEngine(const QByteArray& svgData)
        : m_svgData(svgData)
        , m_renderer(m_svgData)
    {
    }

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State /*state*/) override
    {
        if (!painter || !m_renderer.isValid() || rect.isEmpty()) {
            return;
        }

        const int side = std::min(rect.width(), rect.height());
        const QRectF target(
            rect.x() + (rect.width() - side) * 0.5,
            rect.y() + (rect.height() - side) * 0.5,
            side,
            side);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        if (mode == QIcon::Disabled) {
            painter->setOpacity(0.45);
        }
        m_renderer.render(painter, target);
        painter->restore();
    }

    QSize actualSize(const QSize& size, QIcon::Mode /*mode*/, QIcon::State /*state*/) override
    {
        return size.isValid() ? size : QSize(24, 24);
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        const QSize logicalSize = size.isValid() ? size : QSize(24, 24);
        const qreal dpr = (scale > 0.0) ? scale : 1.0;
        const QSize pixelSize(
            std::max(1, static_cast<int>(std::ceil(logicalSize.width() * dpr))),
            std::max(1, static_cast<int>(std::ceil(logicalSize.height() * dpr))));

        QPixmap pm(pixelSize);
        pm.fill(Qt::transparent);
        pm.setDevicePixelRatio(dpr);

        QPainter painter(&pm);
        paint(&painter, QRect(QPoint(0, 0), logicalSize), mode, state);
        return pm;
    }

    QIconEngine* clone() const override
    {
        return new SvgIconEngine(m_svgData);
    }

private:
    QByteArray m_svgData;
    mutable QSvgRenderer m_renderer;
};

class HoverIconFilter final : public QObject
{
public:
    HoverIconFilter(QPushButton* button, const QIcon& normalIcon, const QIcon& hoverIcon)
        : QObject(button)
        , m_button(button)
        , m_normalIcon(normalIcon)
        , m_hoverIcon(hoverIcon)
    {
        setObjectName(QStringLiteral("ppHoverIconFilter"));
    }

    void setIcons(const QIcon& normalIcon, const QIcon& hoverIcon)
    {
        m_normalIcon = normalIcon;
        m_hoverIcon = hoverIcon;
        if (m_button) {
            m_button->setIcon((m_button->isEnabled() && m_button->underMouse()) ? m_hoverIcon : m_normalIcon);
        }
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_button && m_button) {
            switch (event->type()) {
            case QEvent::Enter:
                if (m_button->isEnabled()) {
                    m_button->setIcon(m_hoverIcon);
                }
                break;
            case QEvent::Leave:
                m_button->setIcon(m_normalIcon);
                break;
            case QEvent::EnabledChange:
                if (!m_button->isEnabled()) {
                    m_button->setIcon(m_normalIcon);
                } else if (m_button->underMouse()) {
                    m_button->setIcon(m_hoverIcon);
                }
                break;
            case QEvent::MouseButtonRelease:
                if (!m_button->underMouse()) {
                    m_button->setIcon(m_normalIcon);
                }
                break;
            default:
                break;
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QPushButton* m_button = nullptr;
    QIcon m_normalIcon;
    QIcon m_hoverIcon;
};

} // namespace

namespace AviationIcons
{

QIcon themedSvgIcon(const QString& resourcePath, const QString& primaryColorHex, const QString& accentColorHex)
{
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QIcon();
    }

    QString svgText = QString::fromUtf8(file.readAll());
    // Two-pass replacement prevents collision when primary and accent colors swap.
    svgText.replace(QStringLiteral("#00D2FF"), QStringLiteral("__PP_PRI__"), Qt::CaseInsensitive);
    svgText.replace(QStringLiteral("#FFAA00"), QStringLiteral("__PP_ACC__"), Qt::CaseInsensitive);
    svgText.replace(QStringLiteral("__PP_PRI__"), primaryColorHex);
    svgText.replace(QStringLiteral("__PP_ACC__"), accentColorHex);

    return QIcon(new SvgIconEngine(svgText.toUtf8()));
}

TabIconSet makeTabIconSet(const QString& resourcePath, const ThemePalette& palette)
{
    TabIconSet set;
    set.normal = themedSvgIcon(resourcePath, palette.tabTextNormal, palette.tabIconNormalAccent);
    set.hover = themedSvgIcon(resourcePath, palette.tabTextHover, palette.primary);
    set.selected = themedSvgIcon(resourcePath, palette.primary, palette.accent);
    return set;
}

TabIconSet makeTabIconSet(const QString& resourcePath)
{
    return makeTabIconSet(resourcePath, ThemeManager::currentPalette());
}

void installHoverIcon(QPushButton* button, const QIcon& normalIcon, const QIcon& hoverIcon)
{
    if (!button) {
        return;
    }
    for (QObject* child : button->children()) {
        if (child && child->objectName() == QLatin1String("ppHoverIconFilter")) {
            static_cast<HoverIconFilter*>(child)->setIcons(normalIcon, hoverIcon);
            return;
        }
    }
    button->setIcon(normalIcon);
    button->installEventFilter(new HoverIconFilter(button, normalIcon, hoverIcon));
}

} // namespace AviationIcons
