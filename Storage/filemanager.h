#pragma once

#include <QString>
#include <QStringList>


struct Statistics
{
    int gamesPlayed = 0;
    int gamesWon    = 0;
    int gamesLost   = 0;
    int guessDistribution[6] = {0, 0, 0, 0, 0, 0};

    // Win percentage rounded down (0 if no games were played).
    int winPercentage() const
    {
        return gamesPlayed > 0 ? (gamesWon * 100) / gamesPlayed : 0;
    }
};


class FileManager
{
public:
   
    explicit FileManager(const QString &wordListDir = QString(),
                         const QString &statisticsDir = QString());

    QStringList loadAnswerWords() const;
    QStringList loadValidWords() const;

   
    bool loadStatistics(Statistics &stats) const;

  
    bool saveStatistics(const Statistics &stats) const;

  
    void setProfile(const QString &profileName);

    // Where statistics are stored (documented in README, handy for tests).
    QString statisticsFilePath() const;

private:
    QStringList readWordFile(const QString &fileName) const;
    QString     findWordFile(const QString &fileName) const;
    QString     statisticsDirectory() const;
    static bool isValidWordLine(const QString &line);

    QString m_wordListDir;     // empty = search the default places
    QString m_statisticsDir;   // empty = QStandardPaths::AppDataLocation
    QString m_profile;         // empty = guest
};
