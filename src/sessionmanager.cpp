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

int SessionManager::maxVersion(const QString &name) const
{
    QDir dir(m_sessionsRoot + "/" + name);
    QStringList versions = dir.entryList(QStringList() << "v*.jpg", QDir::Files);
    int maxN = 0;
    for (const QString &f : versions) {
        int n = f.mid(1, f.indexOf('.') - 1).toInt();   // "v3.jpg" -> 3
        if (n > maxN)
            maxN = n;
    }
    return maxN;   // 0 = версий ещё нет
}

int SessionManager::currentVersion(const QString &name) const
{
    // указатель хранится в current.txt; нет файла -> 0 (оригинал)
    QFile f(m_sessionsRoot + "/" + name + "/current.txt");
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0;
    return f.readAll().trimmed().toInt();
}

void SessionManager::setCurrentVersion(const QString &name, int n)
{
    int mx = maxVersion(name);
    if (n < 0) n = 0;
    if (n > mx) n = mx;          // зажимаем в допустимый диапазон [0..max]
    QFile f(m_sessionsRoot + "/" + name + "/current.txt");
    if (f.open(QIODevice::WriteOnly | QIODevice::Text))
        f.write(QByteArray::number(n));
    qDebug() << "Сессия" << name << "-> текущая версия" << n;
}

QString SessionManager::sessionImagePath(const QString &name) const
{
    QString dir = m_sessionsRoot + "/" + name;
    int cur = currentVersion(name);
    if (cur >= 1)
        return dir + "/v" + QString::number(cur) + ".jpg";   // текущая версия по указателю
    return dir + "/original.jpg";                             // указатель на оригинал
}

QString SessionManager::prepareNextVersion(const QString &name)
{
    QString dir = m_sessionsRoot + "/" + name;
    int cur = currentVersion(name);
    int mx = maxVersion(name);

    // мы стоим не на последней версии и начинаем НОВОЕ изменение ->
    // "будущее" (версии выше текущей) отрезаем: дальше идём с чистого листа отсюда
    for (int v = cur + 1; v <= mx; ++v)
        QFile::remove(dir + "/v" + QString::number(v) + ".jpg");

    int next = cur + 1;
    return dir + "/v" + QString::number(next) + ".jpg";
}

void SessionManager::commitCurrent(const QString &name)
{
    // новый файл только что записан и стал самым старшим -> двигаем на него указатель
    setCurrentVersion(name, maxVersion(name));
}

void SessionManager::undo(const QString &name)
{
    setCurrentVersion(name, currentVersion(name) - 1);   // шаг назад; setCurrentVersion зажмёт до 0
}

void SessionManager::redo(const QString &name)
{
    setCurrentVersion(name, currentVersion(name) + 1);   // шаг вперёд; зажмётся до max
}

void SessionManager::resetToOriginal(const QString &name)
{
    setCurrentVersion(name, 0);   // просто перевести указатель на оригинал, файлы целы
}

QString SessionManager::exportToGallery(const QString &name) const
{
    const QString src = sessionImagePath(name);
    if (!QFileInfo::exists(src)) {
        qWarning() << "Экспорт: нет файла" << src;
        return QString();
    }

    // стандартная папка изображений пользователя — её индексирует галерея
    const QString picturesDir =
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QDir().mkpath(picturesDir);

    // уникальное имя, чтобы повторный экспорт не перезаписал прошлый
    const QString dst = picturesDir + "/PhotoRora_"
        + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".jpg";

    if (!QFile::copy(src, dst)) {
        qWarning() << "Экспорт: не удалось скопировать в" << dst;
        return QString();
    }
    qDebug() << "Экспортировано в галерею:" << dst;
    return dst;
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
