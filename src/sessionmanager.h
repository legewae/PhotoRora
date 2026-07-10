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
    Q_INVOKABLE QString sessionImagePath(const QString &name) const;   // путь к ТЕКУЩЕЙ версии
    Q_INVOKABLE QString newVersionPath(const QString &name) const;     // путь, куда сохранить следующую версию
    QStringList sessions() const;   // геттер свойства sessions

signals:
    void sessionsChanged();         // "список сессий изменился"

private:
    int latestVersion(const QString &name) const;   // номер самой свежей версии (0 = только оригинал)

    QString m_sessionsRoot; //Все сессии лежат в этой папке
};

#endif // SESSIONMANAGER_H
