#ifndef ONNXRUNNER_H
#define ONNXRUNNER_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QFutureWatcher>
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

signals:
    void modelsReadyChanged();
    void modelLoadFailed(const QString &modelId, const QString &message);

private:
    void loadAllModels();   // сама загрузка; выполняется в фоновом потоке

    QString m_modelsDir;
    bool m_modelsReady = false;
    QFutureWatcher<void> m_loadWatcher;

#ifdef HAVE_ONNXRUNTIME
    std::unique_ptr<Ort::Env> m_env;                       // окружение — одно на приложение
    std::unique_ptr<Ort::SessionOptions> m_sessionOptions; // общие настройки сессий
    QMap<QString, std::shared_ptr<Ort::Session>> m_sessions;  // modelId -> загруженная модель
#endif
};

#endif // ONNXRUNNER_H
