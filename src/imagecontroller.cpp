#include "imagecontroller.h"
#include <QFileInfo>

ImageController::ImageController(QObject *parent) : QObject(parent) {}

void ImageController::loadImage(const QString &filePath)
{
    if (filePath.isEmpty()) {
        emit errorOccurred("Путь к файлу пуст");
        return;
    }

    // Проверяем существование файла (учитывая песочницу ОС Аврора)
    QFileInfo checkFile(filePath);
    if (!checkFile.exists() || !checkFile.isFile()) {
        emit errorOccurred("Файл не найден или недоступен");
        return;
    }

    // Загружаем изображение
    QImage img;
    if (!img.load(filePath)) {
        emit errorOccurred("Не удалось загрузить изображение через QImage");
        return;
    }

    // Сохраняем во внутреннее свойство для инференса
    m_currentImage = img;

    qDebug() << "Изображение успешно импортировано. Размер:" << m_currentImage.size();
    emit imageLoadedSuccessfully();

    // ДАЛЬШЕ: Здесь вы можете вызвать метод вашего OnnxRunner,
    // предварительно преобразовав QImage в нужный для нейросети формат (RGB, Float32 и т.д.)
}

bool ImageController::enhance(const QString &inputPath, const QString &outputPath)
{
    QImage img;
    if (!img.load(inputPath)) {
        emit errorOccurred("enhance: не удалось загрузить " + inputPath);
        return false;
    }

    // работаем в простом формате с гарантированными R,G,B
    QImage out = img.convertToFormat(QImage::Format_RGB32);

    const double contrast = 1.2;   // >1 — усилить контраст
    const int brightness = 10;     // сдвиг яркости

    for (int y = 0; y < out.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));   // строка пикселей
        for (int x = 0; x < out.width(); ++x) {
            int r = qRed(line[x]);
            int g = qGreen(line[x]);
            int b = qBlue(line[x]);
            // формула контраста относительно середины (128) + яркость, с зажимом в [0..255]
            r = qBound(0, int((r - 128) * contrast + 128 + brightness), 255);
            g = qBound(0, int((g - 128) * contrast + 128 + brightness), 255);
            b = qBound(0, int((b - 128) * contrast + 128 + brightness), 255);
            line[x] = qRgb(r, g, b);
        }
    }

    if (!out.save(outputPath)) {
        emit errorOccurred("enhance: не удалось сохранить " + outputPath);
        return false;
    }

    qDebug() << "enhance: сохранена версия" << outputPath;
    return true;
}
