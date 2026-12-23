#pragma once

#include <QString>
#include <QStringList>
#include <QVector>


class ProfileManager
{
public:
    enum class Result {
        Ok,
        InvalidName,
        InvalidPassword,
        AlreadyExists,
        NotFound,
        WrongPassword,
        SaveError
    };

    static constexpr int MinUsernameLength = 3;
    static constexpr int MaxUsernameLength = 16;
    static constexpr int MinPasswordLength = 4;

    // 'dir' overrides the storage folder (used by tests). Empty = app-data folder.
    explicit ProfileManager(const QString &dir = QString());

    static QString normalizeName(const QString &username);   // trim + lowercase
    static bool    isValidUsername(const QString &username);
    static QString messageFor(Result result);                // text for the user

    Result      createProfile(const QString &username, const QString &password);
    Result      signIn(const QString &username, const QString &password) const;
    bool        profileExists(const QString &username) const;
    QStringList profileNames() const;
    QString     profilesFilePath() const;

private:
    struct Entry { QString name, salt, hash; };

    QVector<Entry> readAll() const;
    static QString hashPassword(const QString &salt, const QString &password);

    QString m_dir;
};
