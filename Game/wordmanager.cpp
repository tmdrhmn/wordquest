#include "wordmanager.h"

#include <QRandomGenerator>
static const QStringList &demoWords()
{
    static const QStringList words = {
        "apple",
        "house",
        "water",
        "mouse",
        "bread",
        "chair",
        "plant",
        "music",
        "table",
        "smile",
        "grape",
        "train",
        "light",
        "heart",
        "beach"
    };

    return words;
}

QString WordManager::normalize(const QString &word)
{
    const QString w = word.trimmed().toLower();

    if (w.size() != WordLength)
        return QString();

    for (const QChar c : w) {
        if (c < QLatin1Char('a') || c > QLatin1Char('z'))
            return QString();
    }
    return w;
}

bool WordManager::loadWords(const QStringList &answers, const QStringList &valid)
{
    m_answers.clear();
    m_validWords.clear();

    QSet<QString> seenAnswers;
    for (const QString &raw : answers) {
        const QString w = normalize(raw);
        if (w.isEmpty() || seenAnswers.contains(w))
            continue;
        seenAnswers.insert(w);
        m_answers.append(w);
        m_validWords.insert(w);      // every answer is also a valid guess
    }

    for (const QString &raw : valid) {
        const QString w = normalize(raw);
        if (!w.isEmpty())
            m_validWords.insert(w);
    }

    return !m_answers.isEmpty();
}

QString WordManager::pickRandomAnswer() const
{
    if (m_demoMode)
    {
        const QStringList &words = demoWords();

        QString answer = words.at(m_demoIndex);

        m_demoIndex = (m_demoIndex + 1) % words.size();

        return answer;
    }

    if (m_answers.isEmpty())
        return QString();

    const int index = QRandomGenerator::global()->bounded(m_answers.size());
    return m_answers.at(index);
}

bool WordManager::isValidWord(const QString &guess) const
{
    const QString w = normalize(guess);
   return !w.isEmpty() && (m_validWords.contains(w) || (m_demoMode && demoWords().contains(w)));
}

int WordManager::answerCount() const
{
    return m_answers.size();
}

int WordManager::validWordCount() const
{
    return m_validWords.size();
}
void WordManager::setDemoMode(bool enabled)
{
    m_demoMode = enabled;
    m_demoIndex = 0;
}
