#include "profilemanager.h"

#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <QUuid>

ProfileManager::ProfileManager(const QString &dir)
    : m_dir(dir)
{
}

QString ProfileManager::normalizeName(const QString &username)
{
    return username.trimmed().toLower();
}

bool ProfileManager::isValidUsername(const QString &username)
{
    const QString n = normalizeName(username);
    if (n.size() < MinUsernameLength || n.size() > MaxUsernameLength)
        return false;
    for (const QChar c : n) {
        const bool ok = (c >= QLatin1Char('a') && c <= QLatin1Char('z'))
                     || (c >= QLatin1Char('0') && c <= QLatin1Char('9'))
                     || c == QLatin1Char('_');
        if (!ok)
            return false;
    }
    return true;
}

QString ProfileManager::messageFor(Result result)
{
    switch (result) {
    case Result::Ok:
        return QString();
    case Result::InvalidName:
        return QString("Username must be %1-%2 characters: letters, digits or underscore.")
                   .arg(MinUsernameLength).arg(MaxUsernameLength);
    case Result::InvalidPassword:
        return QString("Password must be at least %1 characters.").arg(MinPasswordLength);
    case Result::AlreadyExists:
        return "That username is already taken.";
    case Result::NotFound:
        return "No profile with that username.";
    case Result::WrongPassword:
        return "Wrong password.";
    case Result::SaveError:
        return "Could not save the profile to disk.";
    }
    return QString();
}

QString ProfileManager::profilesFilePath() const
{
    const QString dir = m_dir.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        : m_dir;
    if (dir.isEmpty())
        return QString();
    return QDir(dir).filePath("profiles.txt");
}

QString ProfileManager::hashPassword(const QString &salt, const QString &password)
{
    const QByteArray data = (salt + password).toUtf8();
    return QString::fromLatin1(
        QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

QVector<ProfileManager::Entry> ProfileManager::readAll() const
{
    QVector<Entry> entries;

    const QString path = profilesFilePath();
    if (path.isEmpty() || !QFileInfo::exists(path))
        return entries;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "ProfileManager: cannot open" << path << file.errorString();
        return entries;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;
        const QStringList parts = line.split(QLatin1Char(';'));
        if (parts.size() != 3 || !isValidUsername(parts[0])) {
            qWarning() << "ProfileManager: skipping malformed line";
            continue;
        }
        entries.append({ parts[0], parts[1], parts[2] });
    }
    return entries;
}

QStringList ProfileManager::profileNames() const
{
    QStringList names;
    for (const Entry &e : readAll())
        names.append(e.name);
    names.sort();
    return names;
}

bool ProfileManager::profileExists(const QString &username) const
{
    const QString n = normalizeName(username);
    for (const Entry &e : readAll()) {
        if (e.name == n)
            return true;
    }
    return false;
}

ProfileManager::Result ProfileManager::createProfile(const QString &username,
                                                     const QString &password)
{
    if (!isValidUsername(username))
        return Result::InvalidName;
    if (password.size() < MinPasswordLength)
        return Result::InvalidPassword;
    if (profileExists(username))
        return Result::AlreadyExists;

    QVector<Entry> entries = readAll();
    const QString salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    entries.append({ normalizeName(username), salt, hashPassword(salt, password) });

    const QString path = profilesFilePath();
    if (path.isEmpty() || !QDir().mkpath(QFileInfo(path).absolutePath()))
        return Result::SaveError;

    // QSaveFile: the old file is replaced only if the whole write succeeds.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return Result::SaveError;

    QTextStream out(&file);
    for (const Entry &e : entries)
        out << e.name << ';' << e.salt << ';' << e.hash << '\n';
    out.flush();

    return file.commit() ? Result::Ok : Result::SaveError;
}

ProfileManager::Result ProfileManager::signIn(const QString &username,
                                              const QString &password) const
{
    const QString n = normalizeName(username);
    if (n.isEmpty())
        return Result::InvalidName;

    for (const Entry &e : readAll()) {
        if (e.name == n)
            return hashPassword(e.salt, password) == e.hash ? Result::Ok
                                                            : Result::WrongPassword;
    }
    return Result::NotFound;
}
