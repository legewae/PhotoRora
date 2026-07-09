#include "sessionmanager.h"
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QDebug>

SessionManager::SessionManager(QObject *parent) : QObject(parent)
{
    // приватная папка приложения + подпапка "sessions"
    m_sessionsRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                     + "/sessions";
    QDir().mkpath(m_sessionsRoot); // создаём её, если ещё нет
    qDebug() << "Корень сессий:" << m_sessionsRoot;
}

void SessionManager::createSession()
{
    // уникальное имя по текущему времени (миллисекунды никогда не повторятся)
    QString name = "session_" + QString::number(QDateTime::currentMSecsSinceEpoch());
    QString path = m_sessionsRoot + "/" + name;

    QDir().mkpath(path); // создаём папку сессии
    qDebug() << "Создана сессия:" << path;
}

QStringList SessionManager::listSessions()
{
    QDir dir(m_sessionsRoot);
    // берём только папки, исключая служебные "." и ".."
    QStringList sessions = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    qDebug() << "Найдено сессий:" << sessions.size();
    return sessions;
}
