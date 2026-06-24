#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include "AppModel.h"
#include "TravelController.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("OpenAI");
    QCoreApplication::setApplicationName("TheMoonAndStars");
    QQuickStyle::setStyle("Basic");

    AppModel model;
    TravelController travel;
    model.setTravelController(&travel);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appModel", &model);
    engine.rootContext()->setContextProperty("travelController", &travel);

    const QUrl url(QStringLiteral("qrc:/MoonStars/Main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app,
                     [url](QObject *obj, const QUrl &objUrl) {
                         if (!obj && url == objUrl)
                             QCoreApplication::exit(-1);
                     }, Qt::QueuedConnection);
    engine.load(url);
    return app.exec();
}
