#include "sessionmanager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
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

QString SessionManager::createSession(const QString &sourceImagePath)
{
    // уникальное имя по текущему времени (миллисекунды никогда не повторятся)
    QString name = "session_" + QString::number(QDateTime::currentMSecsSinceEpoch());
    QString path = m_sessionsRoot + "/" + name;

    QDir().mkpath(path); // создаём папку сессии

    // копируем выбранное фото внутрь сессии как original.jpg
    if (!sourceImagePath.isEmpty())
        QFile::copy(sourceImagePath, path + "/original.jpg");

    qDebug() << "Создана сессия:" << path;

    emit sessionsChanged(); // сообщаем QML: список изменился -> перечитай свойство
    return name;            // отдаём имя, чтобы QML открыл именно эту сессию
}

int SessionManager::latestVersion(const QString &name) const
{
    QDir dir(m_sessionsRoot + "/" + name);
    // все файлы вида vN.jpg
    QStringList versions = dir.entryList(QStringList() << "v*.jpg", QDir::Files);
    int maxN = 0;
    for (const QString &f : versions) {
        // "v3.jpg" -> берём число между 'v' и '.'
        int n = f.mid(1, f.indexOf('.') - 1).toInt();
        if (n > maxN)
            maxN = n;
    }
    return maxN;   // 0 = версий ещё нет, есть только original.jpg
}

QString SessionManager::sessionImagePath(const QString &name) const
{
    QString dir = m_sessionsRoot + "/" + name;
    int latest = latestVersion(name);
    if (latest >= 1)
        return dir + "/v" + QString::number(latest) + ".jpg";   // текущая версия
    return dir + "/original.jpg";                                // правок ещё не было
}

QString SessionManager::newVersionPath(const QString &name) const
{
    int next = latestVersion(name) + 1;   // следующий номер
    return m_sessionsRoot + "/" + name + "/v" + QString::number(next) + ".jpg";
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
