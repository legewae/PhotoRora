#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include <QObject>
#include <QDebug>
#include <QString>
#include <QStringList>
#include <QFileInfo>

class SessionManager : public QObject
{
    Q_OBJECT
    // Свойство "sessions": QML читает его через геттер sessions(),
    // а при сигнале sessionsChanged() перечитывает автоматически.
    Q_PROPERTY(QStringList sessions READ sessions NOTIFY sessionsChanged)
public:
    explicit SessionManager(QObject *parent = nullptr);

    Q_INVOKABLE QString createSession(const QString &sourceImagePath); // создать сессию из фото, вернуть её имя
    Q_INVOKABLE void deleteSession(const QString &name);   // удалить папку сессии
    Q_INVOKABLE QString sessionImagePath(const QString &name) const;   // файл ТЕКУЩЕЙ версии (по указателю)
    Q_INVOKABLE int currentVersion(const QString &name) const;         // указатель: 0 = оригинал, N = vN
    Q_INVOKABLE int maxVersion(const QString &name) const;             // самая старшая версия на диске
    Q_INVOKABLE QString prepareNextVersion(const QString &name);       // отрезать "будущее", вернуть путь новой версии
    Q_INVOKABLE void commitCurrent(const QString &name);               // после записи файла: указатель на неё
    Q_INVOKABLE void undo(const QString &name);                        // указатель на шаг назад (файлы целы)
    Q_INVOKABLE void redo(const QString &name);                        // указатель на шаг вперёд
    Q_INVOKABLE void resetToOriginal(const QString &name);             // указатель на оригинал (файлы целы)
    // скопировать текущую версию в галерею (папка Pictures); вернуть путь или "" при ошибке
    Q_INVOKABLE QString exportToGallery(const QString &name) const;
    QStringList sessions() const;   // геттер свойства sessions

signals:
    void sessionsChanged();         // "список сессий изменился"

private:
    void setCurrentVersion(const QString &name, int n);   // записать указатель (с зажимом 0..max)

    QString m_sessionsRoot; //Все сессии лежат в этой папке
};

#endif // SESSIONMANAGER_H
