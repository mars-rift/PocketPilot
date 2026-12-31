#include "PocketPilot.h"
#include "AeroCore/Version.h"
#include "Widgets/ThemeManager.h"
#include <QtWidgets/QApplication>
#include <QtGui/QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle(ThemeManager::createApplicationStyle());
    app.setApplicationName("PocketPilot");
    app.setOrganizationName("PocketPilot");
    app.setApplicationVersion(QStringLiteral(POCKETPILOT_VERSION_STR));
    app.setWindowIcon(QIcon(":/resources/app_icon.png"));
    PocketPilot window;
    window.show();
    return app.exec();
}
