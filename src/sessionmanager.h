#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include <QObject>
#include <QDebug>
#include <QString>
#include <QFileInfo>

class SessionManager : public QObject
{
    Q_OBJECT
public:
    explicit SessionManager(QObject *parent = nullptr);

    Q_INVOKABLE void createSession();
    Q_INVOKABLE QStringList listSessions();

private:
    QString m_sessionsRoot; //Все сессии лежат в этой папке
};

#endif // SESSIONMANAGER_H
