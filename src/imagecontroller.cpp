#include "imagecontroller.h"
#include "onnxrunner.h"
#include <QFileInfo>
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QtConcurrent>

ImageController::ImageController(QObject *parent) : QObject(parent)
{
    // когда фоновая работа закончится — вернуться в "свободен" и оповестить QML
    connect(&m_watcher, &QFutureWatcher<bool>::finished, this, [this]() {
        const bool ok = m_watcher.result();   // что вернула job
        m_busy = false;
        m_cancelRequested = false;   // операция кончилась — просьба об отмене исчерпана
        emit busyChanged();
        // отчёт о замерах — только для успешной операции (и если он собран)
        if (ok && !m_lastReport.isEmpty())
            emit operationReport(m_lastReport);
        emit operationFinished(ok);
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
    m_lastReport.clear();          // замеры прошлой операции больше не актуальны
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
        return enhance(inputPath, outputPath, strength);
    });
}

// ===== общий каркас ИИ-инструмента =====
// Одна схема на всех: загрузить -> инференс (замеры внутри OnnxRunner) -> сохранить.
// Отмена проверяется до и после инференса: прервать саму модель на середине нельзя.
bool ImageController::runAiTool(const QString &inputPath, const QString &outputPath,
                                const std::function<QImage(const QImage &)> &infer,
                                const char *name)
{
    QElapsedTimer timer;
    timer.start();

    QImage img;
    if (!img.load(inputPath)) {
        emit errorOccurred(QString(name) + ": не удалось загрузить " + inputPath);
        return false;
    }

    if (m_cancelRequested.load()) {
        qDebug() << name << ": отменено до инференса";
        return false;
    }

    QImage out = infer(img);   // сюда подставляется конкретный враппер OnnxRunner

    if (out.isNull()) {
        emit errorOccurred(QString(name) + ": модель не отработала (не загружена или ошибка)");
        return false;
    }
    if (m_cancelRequested.load()) {
        qDebug() << name << ": отменено после инференса, результат не сохраняем";
        return false;
    }

    if (!out.save(outputPath)) {
        emit errorOccurred(QString(name) + ": не удалось сохранить " + outputPath);
        return false;
    }

    const qint64 totalMs = timer.elapsed();
    // отчёт для UI: всего + три этапа инференса из OnnxRunner
    if (m_onnx) {
        m_lastReport = QString("Готово за %1 мс  •  препроц. %2 / инференс %3 / постобр. %4 мс")
            .arg(totalMs).arg(m_onnx->lastPreMs()).arg(m_onnx->lastInferMs()).arg(m_onnx->lastPostMs());
    }
    qDebug() << name << ": весь инструмент занял" << totalMs << "мс";
    return true;
}

void ImageController::backgroundAsync(const QString &inputPath, const QString &outputPath,
                                      const QString &mode)
{
    runInBackground([this, inputPath, outputPath, mode]() {
        return runAiTool(inputPath, outputPath, [this, mode](const QImage &img) {
            return m_onnx ? m_onnx->removeBackground(img, mode) : QImage();
        }, "background");
    });
}

void ImageController::styleAsync(const QString &inputPath, const QString &outputPath,
                                 const QString &styleId)
{
    runInBackground([this, inputPath, outputPath, styleId]() {
        return runAiTool(inputPath, outputPath, [this, styleId](const QImage &img) {
            return m_onnx ? m_onnx->stylize(styleId, img) : QImage();
        }, "style");
    });
}

void ImageController::lowLightAsync(const QString &inputPath, const QString &outputPath)
{
    runInBackground([this, inputPath, outputPath]() {
        return runAiTool(inputPath, outputPath, [this](const QImage &img) {
            return m_onnx ? m_onnx->enhanceLowLight(img) : QImage();
        }, "enhance_dce");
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

// Автокоррекция яркости/контраста/баланса (требование ТЗ):
//  - авто-контраст: гистограмма яркости, отбрасываем по 1% крайних, растягиваем на 0..255;
//  - баланс белого "серый мир": средние R,G,B должны совпасть — выравниваем каналы;
//  - strength (0..1) смешивает оригинал с исправленной картинкой.
QImage ImageController::applyEnhance(const QImage &src, double strength) const
{
    QImage out = src.convertToFormat(QImage::Format_RGB32);
    const int w = out.width(), h = out.height();
    if (w == 0 || h == 0)
        return out;

    // --- проход 1: анализ. Гистограмма яркости + средние каналов ---
    int hist[256] = { 0 };
    quint64 sumR = 0, sumG = 0, sumB = 0;
    for (int y = 0; y < h; ++y) {
        if (m_cancelRequested.load())
            return QImage();
        const QRgb *line = reinterpret_cast<const QRgb *>(out.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            ++hist[qGray(line[x])];
            sumR += qRed(line[x]);
            sumG += qGreen(line[x]);
            sumB += qBlue(line[x]);
        }
    }
    const quint64 total = quint64(w) * quint64(h);

    // границы яркости, отбросив по 1% самых тёмных и самых светлых пикселей
    const quint64 clip = total / 100;
    int lo = 0, hi = 255;
    quint64 acc = 0;
    for (int v = 0; v < 256; ++v) { acc += hist[v]; if (acc > clip) { lo = v; break; } }
    acc = 0;
    for (int v = 255; v >= 0; --v) { acc += hist[v]; if (acc > clip) { hi = v; break; } }
    const double scale = (hi > lo) ? 255.0 / (hi - lo) : 1.0;

    // "серый мир": в среднем по снимку цвета должны быть нейтральны.
    // Усиление каналов зажимаем, чтобы не перекрасить и без того цветные сцены
    const double avgR = double(sumR) / total;
    const double avgG = double(sumG) / total;
    const double avgB = double(sumB) / total;
    const double avgGray = (avgR + avgG + avgB) / 3.0;
    const double gainR = qBound(0.7, avgGray / qMax(1.0, avgR), 1.4);
    const double gainG = qBound(0.7, avgGray / qMax(1.0, avgG), 1.4);
    const double gainB = qBound(0.7, avgGray / qMax(1.0, avgB), 1.4);

    // --- проход 2: применение + смешивание с оригиналом по силе ---
    const double s = qBound(0.0, strength, 1.0);
    for (int y = 0; y < h; ++y) {
        if (m_cancelRequested.load())
            return QImage();
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const int r0 = qRed(line[x]), g0 = qGreen(line[x]), b0 = qBlue(line[x]);
            // исправленное значение: растяжка контраста + баланс белого
            const double rc = (r0 - lo) * scale * gainR;
            const double gc = (g0 - lo) * scale * gainG;
            const double bc = (b0 - lo) * scale * gainB;
            // итог = оригинал*(1-сила) + исправленное*сила
            line[x] = qRgb(qBound(0, int(r0 * (1.0 - s) + rc * s + 0.5), 255),
                           qBound(0, int(g0 * (1.0 - s) + gc * s + 0.5), 255),
                           qBound(0, int(b0 * (1.0 - s) + bc * s + 0.5), 255));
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
    const qint64 saveMs = timer.elapsed();
    m_lastReport = QString("Готово за %1 мс").arg(loadMs + processMs + saveMs);
    qDebug() << "enhance: загрузка" << loadMs << "мс, обработка" << processMs
             << "мс, сохранение" << saveMs << "мс, сила" << strength;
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
    const qint64 saveMs = timer.elapsed();
    m_lastReport = QString("Готово за %1 мс").arg(loadMs + processMs + saveMs);
    qDebug() << "grayscale: загрузка" << loadMs << "мс, обработка" << processMs
             << "мс, сохранение" << saveMs;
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
