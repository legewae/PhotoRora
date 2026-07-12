#include <auroraapp.h>
#include <QtQuick>
#include "imagecontroller.h"
#include "sessionmanager.h"
#include "previewimageprovider.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    QScopedPointer<QQuickView> view(Aurora::Application::createView());

    application->setOrganizationName(QStringLiteral("ru.omgtu"));
    application->setApplicationName(QStringLiteral("PhotoRora"));

    // Создаем экземпляры классов
    ImageController imageController;
    SessionManager sessionManager;

    // Регистрируем в контексте Qt
    view->rootContext()->setContextProperty("ImageController", &imageController);
    view->rootContext()->setContextProperty("SessionManager", &sessionManager);

    // провайдер превью: QML сможет показывать картинку из памяти по адресу image://preview/...
    view->engine()->addImageProvider(QStringLiteral("preview"),
                                     new PreviewImageProvider(&imageController));

    view->setSource(Aurora::Application::pathTo("qml/PhotoRora.qml"));

    view->show();

    return application->exec();
}
