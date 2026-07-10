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

    emit sessionsChanged(); // сообщаем QML: список изменился -> перечитай свойство
}

void SessionManager::deleteSession(const QString &name)
{
    // защита: пустое имя дало бы путь на сам корень — снесли бы все сессии
    if (name.isEmpty())
        return;

    QString path = m_sessionsRoot + "/" + name;
    QDir dir(path);
    if (dir.removeRecursively()) {   // удаляет папку со всем содержимым
        qDebug() << "Удалена сессия:" << path;
        emit sessionsChanged();      // список изменился → QML перечитает
    } else {
        qDebug() << "Не удалось удалить сессию:" << path;
    }
}

QStringList SessionManager::sessions() const
{
    QDir dir(m_sessionsRoot);
    // берём только папки, исключая служебные "." и ".."
    QStringList result = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    qDebug() << "Найдено сессий:" << result.size();
    return result;
}
