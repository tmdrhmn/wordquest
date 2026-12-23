#pragma once

#include <QSet>
#include <QString>
#include <QStringList>


class WordManager
{
public:
    static constexpr int WordLength = 5;

    WordManager() = default;

   
    bool loadWords(const QStringList &answers, const QStringList &valid);

  
    QString pickRandomAnswer() const;
    void setDemoMode(bool enabled);

   
    bool isValidWord(const QString &guess) const;

    int answerCount() const;
    int validWordCount() const;

private:
   
    static QString normalize(const QString &word);

    QStringList     m_answers;
    QSet<QString>   m_validWords;   // fast lookup; includes all answers
    bool m_demoMode = true;
mutable int m_demoIndex = 0;
};
