#ifndef IMAGECONTROLLER_H
#define IMAGECONTROLLER_H

#include <QObject>
#include <QImage>
#include <QDebug>
#include <QString>
#include <QMutex>
#include <QFutureWatcher>
#include <functional>
#include <atomic>

class OnnxRunner;

class ImageController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit ImageController(QObject *parent = nullptr);
    ~ImageController();

    bool busy() const { return m_busy; }

    // движку нужен доступ к загруженным моделям (задаёт main.cpp)
    void setOnnxRunner(OnnxRunner *runner) { m_onnx = runner; }

    Q_INVOKABLE void loadImage(const QString &filePath);
    // применить улучшение с силой strength (0..1) к файлу в полном разрешении
    Q_INVOKABLE bool enhance(const QString &inputPath, const QString &outputPath, double strength);
    Q_INVOKABLE void enhanceAsync(const QString &inputPath,
                                  const QString &outputPath, double strength);

    Q_INVOKABLE void grayscaleAsync(const QString &inputPath, const QString &outputPath);
    Q_INVOKABLE bool grayscale(const QString &inputPath, const QString &outputPath);

    // --- ИИ-инструменты (модели ONNX через OnnxRunner) ---
    // mode: "white" | "black" | "blur" — чем заменить удалённый фон
    Q_INVOKABLE void backgroundAsync(const QString &inputPath, const QString &outputPath,
                                     const QString &mode);
    Q_INVOKABLE void styleAsync(const QString &inputPath, const QString &outputPath,
                                const QString &styleId);   // "style_candy" | "style_mosaic"
    Q_INVOKABLE void lowLightAsync(const QString &inputPath, const QString &outputPath);

    Q_INVOKABLE void cancelOperation();   // попросить фоновую операцию остановиться

    // --- живое превью: считается на уменьшенной копии, файлы не пишутся ---
    Q_INVOKABLE void beginPreview(const QString &filePath);  // загрузить базу превью и уменьшить
    // пересчитать превью выбранным инструментом (toolId решает, какой алгоритм)
    Q_INVOKABLE void updatePreview(const QString &toolId, double strength);
    QImage previewImage() const;                             // отдать результат (для image provider)

signals:
    void imageLoadedSuccessfully();
    void errorOccurred(const QString &message);
    void previewChanged();   // превью пересчитано — QML может перерисовать
    void busyChanged();
    void operationFinished(bool success);
    void operationReport(const QString &report);   // текст с замерами времени для UI

private:
    QImage applyEnhance(const QImage &src, double strength) const;
    QImage applyGrayscale(const QImage &src) const;   // алгоритмы — внутренняя кухня, наружу их не зовут
    void runInBackground(std::function<bool()> job);   // обёртка: функцию - в фоновый поток. Сделана, чтобы можно было легко выполнять любые фоновые задачи

    // общий каркас ИИ-инструмента: загрузить файл -> infer() -> сохранить результат
    bool runAiTool(const QString &inputPath, const QString &outputPath,
                   const std::function<QImage(const QImage &)> &infer, const char *name);

    OnnxRunner *m_onnx = nullptr;   // не владеем (живёт в main)
    QString m_lastReport;           // замеры последней операции (пишет поток, читает финал)

    QFutureWatcher<bool> m_watcher;   // наблюдатель за фоновой работой
    bool m_busy = false;
    std::atomic<bool> m_cancelRequested {false};   // "просьба остановиться" (пишет UI, читает поток)

    QImage m_currentImage;
    QImage m_previewBase;     // уменьшенная копия текущей версии
    QImage m_previewResult;   // база после applyEnhance
    mutable QMutex m_previewMutex;   // QML запрашивает превью из другого потока
};

#endif
