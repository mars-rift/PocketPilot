#include "PocketPilot.h"
#include <QtWidgets/QApplication>
#include <QtGui/QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("PocketPilot");
    app.setOrganizationName("PocketPilot");
    app.setApplicationVersion("2.0.0");
    app.setWindowIcon(QIcon(":/resources/app_icon.png"));
    PocketPilot window;
    window.show();
    return app.exec();
}
