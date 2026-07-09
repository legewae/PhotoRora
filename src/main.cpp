#include <auroraapp.h>
#include <QtQuick>
#include "imagecontroller.h"
#include "sessionmanager.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    QScopedPointer<QQuickView> view(Aurora::Application::createView());

    // Создаем экземпляры классов
    ImageController imageController;
    SessionManager sessionManager;

    // Регистрируем в контексте Qt
    view->rootContext()->setContextProperty("ImageController", &imageController);
    view->rootContext()->setContextProperty("SessionManager", &sessionManager);

    view->setSource(Aurora::Application::pathTo("qml/PhotoRora.qml"));

    view->show();

    return application->exec();
}
