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

    Q_INVOKABLE void createSession();
    Q_INVOKABLE void deleteSession(const QString &name);   // удалить папку сессии
    QStringList sessions() const;   // геттер свойства sessions

signals:
    void sessionsChanged();         // "список сессий изменился"

private:
    QString m_sessionsRoot; //Все сессии лежат в этой папке
};

#endif // SESSIONMANAGER_H
