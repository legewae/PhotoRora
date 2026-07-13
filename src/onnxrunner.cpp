#include "onnxrunner.h"

#include <QtConcurrent>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QDebug>

// Какие модели грузим при старте: идентификатор -> имя файла в папке models/
// Идентификаторы потом станут ключами инструментов ("background" и т.д.)
static const QMap<QString, QString> kModelFiles = {
    { "background",   "u2netp.onnx" },
    { "style_candy",  "candy-9.onnx" },
    { "style_mosaic", "mosaic-9.onnx" },
    { "enhance_dce",  "zero_dce_improve_480x640.onnx" },
};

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
            m_sessions.insert(modelId, session);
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
    return m_sessions.contains(modelId);
#else
    Q_UNUSED(modelId)
    return false;
#endif
}
