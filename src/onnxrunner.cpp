#include "onnxrunner.h"

#include <QtConcurrent>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QDebug>
#include <array>
#include <vector>

// Какие модели грузим при старте: идентификатор -> имя файла в папке models/
// Идентификаторы совпадают с toolId инструментов в QML
static const QMap<QString, QString> kModelFiles = {
    { "background",   "u2netp.onnx" },
    { "style_candy",  "candy-9.onnx" },
    { "style_mosaic", "mosaic-9.onnx" },
    { "enhance_dce",  "zero_dce_improve_480x640.onnx" },
};

#ifdef HAVE_ONNXRUNTIME

namespace {

// QImage (уже нужного размера) -> вектор float CHW.
// scale01 - поделить на 255 (диапазон 0..1); mean/stddev - нормализация каналов, если модель её ждёт
std::vector<float> imageToCHW(const QImage &img, bool scale01,
                              const float *mean = nullptr, const float *stddev = nullptr)
{
    const int w = img.width(), h = img.height();
    std::vector<float> data(3 * size_t(w) * size_t(h));
    const float div = scale01 ? 255.0f : 1.0f;

    for (int y = 0; y < h; ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            float r = qRed(line[x]) / div;
            float g = qGreen(line[x]) / div;
            float b = qBlue(line[x]) / div;
            if (mean) {
                r = (r - mean[0]) / stddev[0];
                g = (g - mean[1]) / stddev[1];
                b = (b - mean[2]) / stddev[2];
            }
            const size_t i = size_t(y) * w + x;
            data[i] = r;                        // канал R
            data[size_t(w) * h + i] = g;        // канал G
            data[2 * size_t(w) * h + i] = b;    // канал B
        }
    }
    return data;
}

// обратно: float CHW -> QImage. scale = 255 для выхода 0..1, scale = 1 для выхода 0..255
QImage chwToImage(const float *chw, int w, int h, float scale)
{
    QImage out(w, h, QImage::Format_RGB32);
    for (int y = 0; y < h; ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const size_t i = size_t(y) * w + x;
            // qBound зажимает: сети могут выдать значения чуть за границами диапазона
            int r = qBound(0, int(chw[i] * scale + 0.5f), 255);
            int g = qBound(0, int(chw[size_t(w) * h + i] * scale + 0.5f), 255);
            int b = qBound(0, int(chw[2 * size_t(w) * h + i] * scale + 0.5f), 255);
            line[x] = qRgb(r, g, b);
        }
    }
    return out;
}

// размер входа модели из её метаданных; отрицательные размеры (динамические) -> дефолт
QSize modelInputSize(Ort::Session &session, int defW, int defH)
{
    auto shape = session.GetInputTypeInfo(0).GetTensorTypeAndShapeInfo().GetShape();
    // форма NCHW: [батч, каналы, высота, ширина]
    int h = (shape.size() == 4 && shape[2] > 0) ? int(shape[2]) : defH;
    int w = (shape.size() == 4 && shape[3] > 0) ? int(shape[3]) : defW;
    return QSize(w, h);
}

// прогнать вход через модель; наружу - данные и форма ПЕРВОГО выхода
bool runModel(Ort::Session &session, std::vector<float> &input, int h, int w,
              std::vector<float> &output, std::vector<int64_t> &outShape)
{
    Ort::AllocatorWithDefaultOptions alloc;
    // имена входа/выхода спрашиваем у самой модели - они у всех разные
    auto inName = session.GetInputNameAllocated(0, alloc);
    auto outName = session.GetOutputNameAllocated(0, alloc);
    const char *inNames[] = { inName.get() };
    const char *outNames[] = { outName.get() };

    const std::array<int64_t, 4> dims { 1, 3, h, w };
    Ort::MemoryInfo mem = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value in = Ort::Value::CreateTensor<float>(mem, input.data(), input.size(),
                                                    dims.data(), dims.size());

    auto results = session.Run(Ort::RunOptions{nullptr}, inNames, &in, 1, outNames, 1);

    auto info = results[0].GetTensorTypeAndShapeInfo();
    outShape = info.GetShape();
    const float *p = results[0].GetTensorData<float>();
    output.assign(p, p + info.GetElementCount());
    return true;
}

} // namespace
#endif // HAVE_ONNXRUNTIME

OnnxRunner::OnnxRunner(QObject *parent) : QObject(parent)
{
#ifdef HAVE_ONNXRUNTIME
    // окружение и настройки один раз
    m_env = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "PhotoRora");
    m_sessionOptions = std::make_unique<Ort::SessionOptions>();
    m_sessionOptions->SetIntraOpNumThreads(2);
    m_sessionOptions->SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
#endif

    // когда фоновая загрузка закончилась - объявляем готовность из ГЛАВНОГО потока
    connect(&m_loadWatcher, &QFutureWatcher<void>::finished, this, [this]() {
        m_modelsReady = true;
        emit modelsReadyChanged();
        qDebug() << "Модели готовы. Загружено:"
#ifdef HAVE_ONNXRUNTIME
                 << m_sessions.keys();
#else
                 << "(сборка без onnxruntime)";
#endif
    });
}

OnnxRunner::~OnnxRunner()
{
    // корректное завершение фонового потока при выходе
    m_loadWatcher.waitForFinished();
}

void OnnxRunner::setModelsDir(const QString &dir)
{
    m_modelsDir = dir;
}

void OnnxRunner::loadAllModelsAsync()
{
    m_loadWatcher.setFuture(QtConcurrent::run([this]() { loadAllModels(); }));
}

void OnnxRunner::loadAllModels()
{
#ifdef HAVE_ONNXRUNTIME
    QElapsedTimer total;
    total.start();

    for (auto it = kModelFiles.constBegin(); it != kModelFiles.constEnd(); ++it) {
        const QString modelId = it.key();
        const QString path = m_modelsDir + "/" + it.value();

        if (!QFileInfo::exists(path)) {
            qWarning() << "Модель не найдена:" << path;
            emit modelLoadFailed(modelId, "файл не найден: " + path);
            continue;
        }

        QElapsedTimer timer;
        timer.start();
        try {
            auto session = std::make_shared<Ort::Session>(
                *m_env, path.toUtf8().constData(), *m_sessionOptions);
            {
                QMutexLocker locker(&m_sessionsMutex);
                m_sessions.insert(modelId, session);
            }
            qDebug() << "Модель" << modelId << "загружена за" << timer.elapsed() << "мс";
        } catch (const Ort::Exception &e) {
            qWarning() << "Ошибка загрузки" << modelId << ":" << e.what();
            emit modelLoadFailed(modelId, QString::fromUtf8(e.what()));
        }
    }

    qDebug() << "Предзагрузка моделей заняла" << total.elapsed() << "мс";
#else
    qDebug() << "Собрано без onnxruntime - ИИ-модели недоступны. Ужас";
#endif
}

bool OnnxRunner::hasModel(const QString &modelId) const
{
#ifdef HAVE_ONNXRUNTIME
    QMutexLocker locker(&m_sessionsMutex);
    return m_sessions.contains(modelId);
#else
    Q_UNUSED(modelId)
    return false;
#endif
}

#ifdef HAVE_ONNXRUNTIME
std::shared_ptr<Ort::Session> OnnxRunner::sessionFor(const QString &modelId) const
{
    QMutexLocker locker(&m_sessionsMutex);
    return m_sessions.value(modelId, nullptr);
}
#endif

// ===== Инструмент "Фон": u2netp выдаёт маску переднего плана =====
QImage OnnxRunner::removeBackground(const QImage &src, const QString &mode)
{
#ifdef HAVE_ONNXRUNTIME
    auto session = sessionFor("background");
    if (!session || src.isNull())
        return QImage();

    try {
        QElapsedTimer t;
        t.start();

        // 1) препроцессинг: уменьшить до входа сети + нормализация ImageNet (так обучали u2net)
        const QSize inSize = modelInputSize(*session, 320, 320);
        QImage small = src.scaled(inSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                          .convertToFormat(QImage::Format_RGB32);
        static const float mean[3]   = { 0.485f, 0.456f, 0.406f };
        static const float stddev[3] = { 0.229f, 0.224f, 0.225f };
        std::vector<float> input = imageToCHW(small, true, mean, stddev);
        const qint64 preMs = t.restart();

        // 2) инференс
        std::vector<float> out;
        std::vector<int64_t> shape;
        runModel(*session, input, inSize.height(), inSize.width(), out, shape);
        const qint64 inferMs = t.restart();

        if (shape.size() != 4)
            return QImage();
        const int oh = int(shape[2]), ow = int(shape[3]);

        // 3) постобработка: выход 1x1xHxW — вероятность "это передний план".
        // Растягиваем контраст маски по мин/максу (иначе она блёклая)
        float mn = out[0], mx = out[0];
        for (float v : out) { mn = qMin(mn, v); mx = qMax(mx, v); }
        const float range = (mx - mn) > 1e-6f ? (mx - mn) : 1.0f;

        QImage mask(ow, oh, QImage::Format_Grayscale8);
        for (int y = 0; y < oh; ++y) {
            uchar *line = mask.scanLine(y);
            for (int x = 0; x < ow; ++x) {
                const float v = (out[size_t(y) * ow + x] - mn) / range;
                line[x] = uchar(qBound(0.0f, v, 1.0f) * 255.0f + 0.5f);
            }
        }

        // готовим картинку-фон по выбранному режиму
        QImage srcRgb = src.convertToFormat(QImage::Format_RGB32);
        QImage bgImage;
        if (mode == QLatin1String("blur")) {
            // дешёвое сильное размытие: ужать в ~12 раз и растянуть обратно
            const QSize tiny(qMax(1, src.width() / 12), qMax(1, src.height() / 12));
            bgImage = srcRgb.scaled(tiny, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                            .scaled(src.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        } else {
            bgImage = QImage(src.size(), QImage::Format_RGB32);
            bgImage.fill(mode == QLatin1String("black") ? Qt::black : Qt::white);
        }

        // маску — до полного размера, и смешиваем: пиксель = перед*маска + фон*(1-маска)
        QImage maskFull = mask.scaled(src.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        QImage result(src.size(), QImage::Format_RGB32);

        for (int y = 0; y < result.height(); ++y) {
            const QRgb *s = reinterpret_cast<const QRgb *>(srcRgb.constScanLine(y));
            const QRgb *b = reinterpret_cast<const QRgb *>(bgImage.constScanLine(y));
            const uchar *m = maskFull.constScanLine(y);
            QRgb *d = reinterpret_cast<QRgb *>(result.scanLine(y));
            for (int x = 0; x < result.width(); ++x) {
                const int a = m[x];   // 0..255: насколько пиксель "передний план"
                d[x] = qRgb((qRed(s[x])   * a + qRed(b[x])   * (255 - a)) / 255,
                            (qGreen(s[x]) * a + qGreen(b[x]) * (255 - a)) / 255,
                            (qBlue(s[x])  * a + qBlue(b[x])  * (255 - a)) / 255);
            }
        }

        // замеры по этапам — требование ТЗ (в лог и в поля для показа в UI)
        m_lastPreMs = preMs; m_lastInferMs = inferMs; m_lastPostMs = t.elapsed();
        qDebug() << "background: препроцессинг" << m_lastPreMs << "мс, инференс" << m_lastInferMs
                 << "мс, постобработка" << m_lastPostMs << "мс";
        return result;
    } catch (const Ort::Exception &e) {
        qWarning() << "background: ошибка инференса:" << e.what();
        return QImage();
    }
#else
    Q_UNUSED(src) Q_UNUSED(mode)
    return QImage();
#endif
}

// ===== Инструмент "Стиль": fast-neural-style (candy / mosaic) =====
QImage OnnxRunner::stylize(const QString &styleModelId, const QImage &src)
{
#ifdef HAVE_ONNXRUNTIME
    auto session = sessionFor(styleModelId);
    if (!session || src.isNull())
        return QImage();

    try {
        QElapsedTimer t;
        t.start();

        // эти модели ждут "сырые" значения 0..255, БЕЗ нормализации
        const QSize inSize = modelInputSize(*session, 224, 224);
        QImage small = src.scaled(inSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                          .convertToFormat(QImage::Format_RGB32);
        std::vector<float> input = imageToCHW(small, false);
        const qint64 preMs = t.restart();

        std::vector<float> out;
        std::vector<int64_t> shape;
        runModel(*session, input, inSize.height(), inSize.width(), out, shape);
        const qint64 inferMs = t.restart();

        if (shape.size() != 4 || shape[1] != 3)
            return QImage();
        const int oh = int(shape[2]), ow = int(shape[3]);

        // выход тоже 0..255 -> собираем картинку и растягиваем до полного размера
        QImage stylized = chwToImage(out.data(), ow, oh, 1.0f);
        QImage result = stylized.scaled(src.size(), Qt::IgnoreAspectRatio,
                                        Qt::SmoothTransformation);

        m_lastPreMs = preMs; m_lastInferMs = inferMs; m_lastPostMs = t.elapsed();
        qDebug() << styleModelId << ": препроцессинг" << m_lastPreMs << "мс, инференс" << m_lastInferMs
                 << "мс, постобработка" << m_lastPostMs << "мс";
        return result;
    } catch (const Ort::Exception &e) {
        qWarning() << styleModelId << ": ошибка инференса:" << e.what();
        return QImage();
    }
#else
    Q_UNUSED(styleModelId) Q_UNUSED(src)
    return QImage();
#endif
}

// ===== Инструмент "Свет": Zero-DCE осветляет тёмные снимки =====
QImage OnnxRunner::enhanceLowLight(const QImage &src)
{
#ifdef HAVE_ONNXRUNTIME
    auto session = sessionFor("enhance_dce");
    if (!session || src.isNull())
        return QImage();

    try {
        QElapsedTimer t;
        t.start();

        // вход 0..1 без нормализации; размер из модели (480x640 у нашего файла)
        const QSize inSize = modelInputSize(*session, 640, 480);
        QImage small = src.scaled(inSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                          .convertToFormat(QImage::Format_RGB32);
        std::vector<float> input = imageToCHW(small, true);
        const qint64 preMs = t.restart();

        std::vector<float> out;
        std::vector<int64_t> shape;
        runModel(*session, input, inSize.height(), inSize.width(), out, shape);
        const qint64 inferMs = t.restart();

        if (shape.size() != 4 || shape[1] != 3)
            return QImage();
        const int oh = int(shape[2]), ow = int(shape[3]);

        // выход 0..1 -> умножаем на 255 при сборке картинки
        QImage enhanced = chwToImage(out.data(), ow, oh, 255.0f);
        QImage result = enhanced.scaled(src.size(), Qt::IgnoreAspectRatio,
                                        Qt::SmoothTransformation);

        m_lastPreMs = preMs; m_lastInferMs = inferMs; m_lastPostMs = t.elapsed();
        qDebug() << "enhance_dce: препроцессинг" << m_lastPreMs << "мс, инференс" << m_lastInferMs
                 << "мс, постобработка" << m_lastPostMs << "мс";
        return result;
    } catch (const Ort::Exception &e) {
        qWarning() << "enhance_dce: ошибка инференса:" << e.what();
        return QImage();
    }
#else
    Q_UNUSED(src)
    return QImage();
#endif
}
