#include "wordchecker.h"

#include <QHash>
#include <QChar>

QVector<LetterStatus> WordChecker::check(const QString &guess,
                                         const QString &answer)
{
    const QString g = guess.trimmed().toLower();
    const QString a = answer.trimmed().toLower();

    if (g.size() != WordLength || a.size() != WordLength)
        return QVector<LetterStatus>();

    
    QVector<LetterStatus> result(WordLength, LetterStatus::Absent);

  
    QHash<QChar, int> unmatched;

    // ---- Pass 1: exact-position matches (green) ----
    for (int i = 0; i < WordLength; ++i)
    {
        if (g[i] == a[i])
        {
            result[i] = LetterStatus::Correct;
        }
        else
        {
            unmatched[a[i]] += 1; // this answer letter is still available
        }
    }

    
    for (int i = 0; i < WordLength; ++i)
    {
        if (result[i] == LetterStatus::Correct)
            continue;

        auto it = unmatched.find(g[i]);
        if (it != unmatched.end() && it.value() > 0)
        {
            result[i] = LetterStatus::Present;
            it.value() -= 1; // use up one copy of the letter
        }
        
    }

    return result;
}
