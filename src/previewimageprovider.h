#ifndef PREVIEWIMAGEPROVIDER_H
#define PREVIEWIMAGEPROVIDER_H

#include <QQuickImageProvider>
#include "imagecontroller.h"

// Отдаёт QML-элементу Image картинку превью прямо из памяти (без файлов на диске).
// В QML к ней обращаются по адресу "image://preview/<любой id>"
class PreviewImageProvider : public QQuickImageProvider
{
public:
    explicit PreviewImageProvider(ImageController *controller)
        : QQuickImageProvider(QQuickImageProvider::Image)
        , m_controller(controller) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        Q_UNUSED(id)
        Q_UNUSED(requestedSize)
        QImage img = m_controller->previewImage();
        if (size)
            *size = img.size();
        return img;
    }

private:
    ImageController *m_controller;   // не владеем, просто читаем превью
};

#endif // PREVIEWIMAGEPROVIDER_H
