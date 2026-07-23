#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("PacketBuilder"));
    QApplication::setOrganizationName(QStringLiteral("LocalTools"));

    MainWindow window;
    window.show();
    return application.exec();
}
