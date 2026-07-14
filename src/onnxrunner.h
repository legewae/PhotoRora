#ifndef ONNXRUNNER_H
#define ONNXRUNNER_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QFutureWatcher>
#include <QImage>
#include <QColor>
#include <QMutex>
#include <memory>

#ifdef HAVE_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

// Владеет окружением ONNX Runtime и всеми загруженными моделями.
// Модели предзагружаются один раз при старте приложения (в фоне) и
// живут всё время работы — создание Ort::Session дорогое (см. лекцию 4).
class OnnxRunner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool modelsReady READ modelsReady NOTIFY modelsReadyChanged)
public:
    explicit OnnxRunner(QObject *parent = nullptr);
    ~OnnxRunner();

    bool modelsReady() const { return m_modelsReady; }

    void setModelsDir(const QString &dir);   // папка с .onnx (задаёт main.cpp)
    void loadAllModelsAsync();               // предзагрузка в фоновом потоке

    // доступна ли конкретная модель (файл мог отсутствовать или не загрузиться)
    Q_INVOKABLE bool hasModel(const QString &modelId) const;

    // --- инференс-врапперы: QImage -> QImage, пустой результат = ошибка/нет модели ---
    // Все выполняются синхронно и ДОЛГО — звать только из фонового потока!
    // mode: "white" | "black" | "blur" — чем заменить фон
    QImage removeBackground(const QImage &src, const QString &mode);      // u2netp: сегментация
    QImage stylize(const QString &styleModelId, const QImage &src);       // candy/mosaic
    QImage enhanceLowLight(const QImage &src);                            // zero-dce: осветление

    // замеры ПОСЛЕДНЕГО инференса (мс). Пишутся рабочим потоком, им же и читаются —
    // операции не пересекаются (одна за раз), поэтому без мьютекса.
    qint64 lastPreMs() const { return m_lastPreMs; }
    qint64 lastInferMs() const { return m_lastInferMs; }
    qint64 lastPostMs() const { return m_lastPostMs; }

signals:
    void modelsReadyChanged();
    void modelLoadFailed(const QString &modelId, const QString &message);

private:
    void loadAllModels();   // сама загрузка; выполняется в фоновом потоке

    QString m_modelsDir;
    bool m_modelsReady = false;
    QFutureWatcher<void> m_loadWatcher;

    qint64 m_lastPreMs = 0, m_lastInferMs = 0, m_lastPostMs = 0;   // этапы последнего инференса

#ifdef HAVE_ONNXRUNTIME
    // потокобезопасно достать сессию (карта пишется потоком загрузки, читается рабочим)
    std::shared_ptr<Ort::Session> sessionFor(const QString &modelId) const;

    std::unique_ptr<Ort::Env> m_env;                       // окружение — одно на приложение
    std::unique_ptr<Ort::SessionOptions> m_sessionOptions; // общие настройки сессий
    QMap<QString, std::shared_ptr<Ort::Session>> m_sessions;  // modelId -> загруженная модель
#endif
    mutable QMutex m_sessionsMutex;   // охраняет m_sessions между потоками
};

#endif // ONNXRUNNER_H
