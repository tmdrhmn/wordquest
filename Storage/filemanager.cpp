#include "filemanager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>

FileManager::FileManager(const QString &wordListDir, const QString &statisticsDir)
    : m_wordListDir(wordListDir)
    , m_statisticsDir(statisticsDir)
{
}

// ---------------------------------------------------------------------
// Word lists
// ---------------------------------------------------------------------

QStringList FileManager::loadAnswerWords() const
{
    return readWordFile("answers.txt");
}

QStringList FileManager::loadValidWords() const
{
    return readWordFile("valid_words.txt");
}

bool FileManager::isValidWordLine(const QString &line)
{
    if (line.size() != 5)
        return false;
    for (const QChar c : line) {
        if (c < QLatin1Char('a') || c > QLatin1Char('z'))
            return false;
    }
    return true;
}

QString FileManager::findWordFile(const QString &fileName) const
{
    QStringList folders;

    if (!m_wordListDir.isEmpty()) {
        folders << m_wordListDir;
    } else {
        const QString appDir = QCoreApplication::applicationDirPath();
        folders << appDir                          // CMake copies the lists here
                << QDir::currentPath()             // Qt Creator working directory
                << appDir + "/Data"
                << appDir + "/../Data"
                << appDir + "/../../Data"
                << QDir::currentPath() + "/Data";
    }

    for (const QString &folder : folders) {
        const QFileInfo info(QDir(folder).filePath(fileName));
        if (info.isFile())
            return info.absoluteFilePath();
    }
    return QString();
}

QStringList FileManager::readWordFile(const QString &fileName) const
{
    QStringList words;

    const QString path = findWordFile(fileName);
    if (path.isEmpty()) {
        qWarning() << "FileManager: word list not found:" << fileName;
        return words;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "FileManager: cannot open" << path << file.errorString();
        return words;
    }

    QTextStream in(&file);
    QSet<QString> seen;

    while (!in.atEnd()) {
        // Trim spaces/CR, and use one letter case everywhere (lowercase).
        const QString line = in.readLine().trimmed().toLower();

        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;

        if (!isValidWordLine(line)) {
            qWarning() << "FileManager: skipping invalid line in" << fileName
                       << ":" << line;
            continue;
        }

        if (seen.contains(line))
            continue;

        seen.insert(line);
        words.append(line);
    }

    if (words.isEmpty())
        qWarning() << "FileManager: no usable words in" << path;

    return words;
}

// ---------------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------------

QString FileManager::statisticsDirectory() const
{
    if (!m_statisticsDir.isEmpty())
        return m_statisticsDir;
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString FileManager::statisticsFilePath() const
{
    const QString dir = statisticsDirectory();
    if (dir.isEmpty())
        return QString();
    return QDir(dir).filePath(m_profile.isEmpty()
                                  ? QString("statistics.txt")
                                  : QString("statistics_%1.txt").arg(m_profile));
}

void FileManager::setProfile(const QString &profileName)
{
    // Keep only characters that are safe in a file name.
    QString safe;
    for (const QChar c : profileName.trimmed().toLower()) {
        const bool ok = (c >= QLatin1Char('a') && c <= QLatin1Char('z'))
                     || (c >= QLatin1Char('0') && c <= QLatin1Char('9'))
                     || c == QLatin1Char('_');
        safe += ok ? c : QLatin1Char('_');
    }
    m_profile = safe;
}

bool FileManager::loadStatistics(Statistics &stats) const
{
    stats = Statistics();   // start from zeros

    const QString path = statisticsFilePath();
    if (path.isEmpty() || !QFileInfo::exists(path))
        return false;       // first launch: no file yet

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "FileManager: cannot open statistics:" << file.errorString();
        return false;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;

        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            qWarning() << "FileManager: malformed statistics line:" << line;
            continue;
        }

        const QString key = line.left(eq).trimmed();
        bool ok = false;
        const int value = line.mid(eq + 1).trimmed().toInt(&ok);
        if (!ok || value < 0) {
            qWarning() << "FileManager: bad statistics value:" << line;
            continue;
        }

        if (key == "gamesPlayed") {
            stats.gamesPlayed = value;
        } else if (key == "gamesWon") {
            stats.gamesWon = value;
        } else if (key == "gamesLost") {
            stats.gamesLost = value;
        } else if (key.size() == 6 && key.startsWith("guess")) {
            bool numOk = false;
            const int n = key.mid(5).toInt(&numOk);
            if (numOk && n >= 1 && n <= 6)
                stats.guessDistribution[n - 1] = value;
        }
        // unknown keys are ignored
    }

    return true;
}

bool FileManager::saveStatistics(const Statistics &stats) const
{
    const QString dirPath = statisticsDirectory();
    if (dirPath.isEmpty()) {
        qWarning() << "FileManager: no writable data location available";
        return false;
    }

    if (!QDir().mkpath(dirPath)) {
        qWarning() << "FileManager: cannot create folder" << dirPath;
        return false;
    }

   
    QSaveFile file(statisticsFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "FileManager: cannot write statistics:" << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out << "gamesPlayed=" << stats.gamesPlayed << "\n";
    out << "gamesWon="    << stats.gamesWon    << "\n";
    out << "gamesLost="   << stats.gamesLost   << "\n";
    for (int i = 0; i < 6; ++i)
        out << "guess" << (i + 1) << "=" << stats.guessDistribution[i] << "\n";
    out.flush();

    if (!file.commit()) {
        qWarning() << "FileManager: failed to save statistics:" << file.errorString();
        return false;
    }
    return true;
}
