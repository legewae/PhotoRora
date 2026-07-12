#include "imagecontroller.h"
#include <QFileInfo>
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QtConcurrent>

ImageController::ImageController(QObject *parent) : QObject(parent)
{
    // когда фоновая работа закончится — вернуться в "свободен" и оповестить QML
    connect(&m_watcher, &QFutureWatcher<bool>::finished, this, [this]() {
        m_busy = false;
        m_cancelRequested = false;   // операция кончилась — просьба об отмене исчерпана
        emit busyChanged();
        emit operationFinished(m_watcher.result());   // result() = что вернула job
    });
}

ImageController::~ImageController()
{
    // корректное завершение фонового потока при выходе (требование ТЗ)
    m_watcher.waitForFinished();
}

void ImageController::runInBackground(std::function<bool()> job)
{
    if (m_busy)
        return;                    // одна операция за раз
    m_busy = true;
    m_cancelRequested = false;     // новая операция - старая просьба об отмене не в счёт
    emit busyChanged();            // QML: "занят!" -> панель выезжает
    m_watcher.setFuture(QtConcurrent::run(job));   // функцию - в фоновый поток
}

void ImageController::cancelOperation()
{
    if (m_busy)
        m_cancelRequested = true;   // только просим; поток сам выйдет в удобном месте
}

void ImageController::enhanceAsync(const QString &inputPath,
                                   const QString &outputPath, double strength)
{
    // упаковываем вызов в лямбду и отдаём обёртке
    runInBackground([this, inputPath, outputPath, strength]() {
        QThread::sleep(3); // ТЕСТ: Убрать, когда будут реальные инструменты;
        return enhance(inputPath, outputPath, strength);
    });
}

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
}

QImage ImageController::applyEnhance(const QImage &src, double strength) const
{
    // работаем в простом формате с гарантированными R,G,B
    QImage out = src.convertToFormat(QImage::Format_RGB32);

    // сила 0..1 управляет и контрастом, и яркостью
    const double contrast = 1.0 + 0.6 * strength;   // 0% -> без изменений, 100% -> x1.6
    const int brightness = int(30 * strength);      // 0% -> 0, 100% -> +30

    for (int y = 0; y < out.height(); ++y) {
        // Каждую строку проверяем, не отменяют ли операцию
        if (m_cancelRequested.load())
            return QImage();   // бросаем работу, возвращаем пустышку
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));   // строка пикселей
        for (int x = 0; x < out.width(); ++x) {
            // формула контраста относительно середины (128) + яркость, с зажимом в [0..255]
            int r = qBound(0, int((qRed(line[x])   - 128) * contrast + 128 + brightness), 255);
            int g = qBound(0, int((qGreen(line[x]) - 128) * contrast + 128 + brightness), 255);
            int b = qBound(0, int((qBlue(line[x])  - 128) * contrast + 128 + brightness), 255);
            line[x] = qRgb(r, g, b);
        }
    }
    return out;
}

bool ImageController::enhance(const QString &inputPath, const QString &outputPath, double strength)
{
    QElapsedTimer timer;
    timer.start();

    QImage img;
    if (!img.load(inputPath)) {
        emit errorOccurred("enhance: не удалось загрузить " + inputPath);
        return false;
    }
    qint64 loadMs = timer.restart();

    QImage out = applyEnhance(img, strength);
    qint64 processMs = timer.restart();

    if (out.isNull()) {
        // работа была отменена — ничего не сохраняем, версия не появится
        qDebug() << "enhance: отменено пользователем";
        return false;
    }

    if (!out.save(outputPath)) {
        emit errorOccurred("enhance: не удалось сохранить " + outputPath);
        return false;
    }

    // замеры по этапам
    qDebug() << "enhance: загрузка" << loadMs << "мс, обработка" << processMs
             << "мс, сохранение" << timer.elapsed() << "мс, сила" << strength;
    return true;
}

QImage ImageController::applyGrayscale(const QImage &src) const
{
    QImage out = src.convertToFormat(QImage::Format_RGB32);
    for (int y = 0; y < out.height(); ++y) {
        if (m_cancelRequested.load())      // Если инструмент отменяют, то возвращаем пустышку. Это уже надо как шаблон к каждому инструменту применять
            return QImage();
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            int gray = qGray(line[x]);
            line[x] = qRgb(gray, gray, gray);
        }
    }
    return out;
}

bool ImageController::grayscale(const QString &inputPath, const QString &outputPath){
    QElapsedTimer timer;
    timer.start();

    QImage img;
    if (!img.load(inputPath)) {
        emit errorOccurred("grayscale: не удалось загрузить " + inputPath);
        return false;
    }
    qint64 loadMs = timer.restart();

    QImage out = applyGrayscale(img);
    qint64 processMs = timer.restart();

    if (out.isNull()) {
        // работа была отменена — ничего не сохраняем, версия не появится
        qDebug() << "grayscale: отменено пользователем";
        return false;
    }

    if (!out.save(outputPath)) {
        emit errorOccurred("grayscale: не удалось сохранить " + outputPath);
        return false;
    }

    // замеры по этапам
    qDebug() << "grayscale: загрузка" << loadMs << "мс, обработка" << processMs
             << "мс, сохранение" << timer.elapsed();
    return true;
}

void ImageController::grayscaleAsync(const QString &inputPath, const QString &outputPath)
{
    runInBackground([this, inputPath, outputPath]() {
        return grayscale(inputPath, outputPath);
    });
}

void ImageController::beginPreview(const QString &filePath)
{
    QImage img;
    if (!img.load(filePath)) {
        emit errorOccurred("превью: не удалось загрузить " + filePath);
        return;
    }

    QMutexLocker locker(&m_previewMutex);
    // уменьшенная копия: быстрые пересчёты при движении слайдера
    m_previewBase = img.scaled(512, 512, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_previewResult = m_previewBase;
    locker.unlock();

    emit previewChanged();
}

void ImageController::updatePreview(const QString &toolId, double strength)
{
    if (m_previewBase.isNull())
        return;

    QElapsedTimer timer;
    timer.start();

    // единая точка ветвления превью: каждый новый инструмент добавляет сюда строчку
    QImage result;
    if (toolId == "enhance")
        result = applyEnhance(m_previewBase, strength);
    else if (toolId == "grayscale")
        result = applyGrayscale(m_previewBase);
    else
        return;   // у инструмента (пока) нет превью — показ не трогаем

    if (result.isNull())
        return;   // защита: пустышку (например, из-за отмены) в превью не кладём

    {
        QMutexLocker locker(&m_previewMutex);
        m_previewResult = result;
    }

    qDebug() << "превью пересчитано за" << timer.elapsed() << "мс (сила" << strength << ")";
    emit previewChanged();
}

QImage ImageController::previewImage() const
{
    QMutexLocker locker(&m_previewMutex);
    return m_previewResult;
}
