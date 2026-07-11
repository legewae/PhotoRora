#ifndef IMAGECONTROLLER_H
#define IMAGECONTROLLER_H

#include <QObject>
#include <QImage>   // Обязательно для QImage
#include <QDebug>   // Обязательно для QDebug
#include <QString>
#include <QMutex>

class ImageController : public QObject
{
    Q_OBJECT
public:
    explicit ImageController(QObject *parent = nullptr);

    Q_INVOKABLE void loadImage(const QString &filePath);
    // применить улучшение с силой strength (0..1) к файлу в полном разрешении
    Q_INVOKABLE bool enhance(const QString &inputPath, const QString &outputPath, double strength);

    // --- живое превью: считается на уменьшенной копии, файлы не пишутся ---
    Q_INVOKABLE void beginPreview(const QString &filePath);  // загрузить базу превью и уменьшить
    Q_INVOKABLE void updatePreview(double strength);         // пересчитать превью с новой силой
    QImage previewImage() const;                             // отдать результат (для image provider)

signals:
    void imageLoadedSuccessfully();
    void errorOccurred(const QString &message);
    void previewChanged();   // превью пересчитано — QML может перерисовать

private:
    static QImage applyEnhance(const QImage &src, double strength);   // сам алгоритм (один на превью и полный размер)

    QImage m_currentImage;
    QImage m_previewBase;     // уменьшенная копия текущей версии
    QImage m_previewResult;   // база после applyEnhance
    mutable QMutex m_previewMutex;   // QML запрашивает превью из другого потока
};

#endif // IMAGECONTROLLER_H
