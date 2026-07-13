#include <auroraapp.h>
#include <QtQuick>
#include "imagecontroller.h"
#include "sessionmanager.h"
#include "previewimageprovider.h"
#include "onnxrunner.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    QScopedPointer<QQuickView> view(Aurora::Application::createView());

    application->setOrganizationName(QStringLiteral("ru.omgtu"));
    application->setApplicationName(QStringLiteral("PhotoRora"));

    // Создаем экземпляры классов
    ImageController imageController;
    SessionManager sessionManager;
    OnnxRunner onnxRunner;

    // модели лежат в /usr/share/<имя>/models (мы их туда деплоим через CMake install)
    onnxRunner.setModelsDir(Aurora::Application::pathTo(QStringLiteral("models")).toLocalFile());

    // Регистрируем в контексте Qt
    view->rootContext()->setContextProperty("ImageController", &imageController);
    view->rootContext()->setContextProperty("SessionManager", &sessionManager);
    view->rootContext()->setContextProperty("OnnxRunner", &onnxRunner);

    // провайдер превью: QML сможет показывать картинку из памяти по адресу image://preview/...
    view->engine()->addImageProvider(QStringLiteral("preview"),
                                     new PreviewImageProvider(&imageController));

    view->setSource(Aurora::Application::pathTo("qml/PhotoRora.qml"));

    view->show();

    // предзагрузка моделей в фоне: UI уже показан, кнопки разблокируются по готовности
    onnxRunner.loadAllModelsAsync();

    return application->exec();
}
