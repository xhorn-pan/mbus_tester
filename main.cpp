#include <QApplication>
#include "MainWindow.h"
#include "ModbusController.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("mbus_tester"));
    app.setApplicationVersion(QStringLiteral("0.1"));

    ModbusController controller;
    MainWindow mw(&controller);
    mw.show();

    return app.exec();
}

