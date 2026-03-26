#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "ModbusController.h"
#include "RuleModel.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("mbus_tester"));
    app.setApplicationVersion(QStringLiteral("0.1"));

    // Register RuleModel so QML delegates can access role names via model data
    qmlRegisterUncreatableType<RuleModel>("MbusTester", 1, 0, "RuleModel",
                                         QStringLiteral("Created by ModbusController"));

    ModbusController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);

    const QUrl url(QStringLiteral("qrc:/mbus_tester/Main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);

    engine.load(url);
    return app.exec();
}
