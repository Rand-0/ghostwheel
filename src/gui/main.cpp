#include "chessgui.hpp"
#include "gamecontroller.hpp"
#include <QGuiApplication>
#include <QQuickView>
#include <QDebug>
#include <QQmlEngine>
#include <QQmlContext>
#include <iostream>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQuickView view(QUrl("qrc:/resources/Chessboard.qml"));
    ChessGui chess_gui(view.engine(), view.rootObject());
    view.engine()->rootContext()->setContextProperty("chess_gui", &chess_gui);

    if (view.status() != QQuickView::Ready)
    {
        qDebug() << "Error loading Chessboard.qml";
    }

    GameController controller(chess_gui);
    QObject::connect(
                &controller, &GameController::titleChanged,
                &view, &QQuickView::setTitle);
    controller.start();

    view.show();

    return app.exec();
}
