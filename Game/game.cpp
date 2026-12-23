#include "game.h"
#include "wordchecker.h"

void Game::startNewGame(const QString &answer)
{
    m_answer = answer.trimmed().toLower();
    m_guesses.clear();
    m_won = false;

    m_over = (m_answer.size() != WordLength);
}

QVector<LetterStatus> Game::submitGuess(const QString &guess)
{
    if (m_over)
        return QVector<LetterStatus>();

    const QString g = guess.trimmed().toLower();
    if (g.size() != WordLength)
        return QVector<LetterStatus>();

    // WordChecker does all letter comparison (including repeated letters).
    const QVector<LetterStatus> result = WordChecker::check(g, m_answer);
    if (result.size() != WordLength)
        return QVector<LetterStatus>();

    m_guesses.append(g);  //add guess in vector

    if (g == m_answer) {
        m_won  = true;
        m_over = true;
    } else if (m_guesses.size() >= MaxAttempts) {
        m_over = true;   // used all six attempts without winning
    }

    return result;
}

bool Game::isGameWon() const
{
    return m_won;
}

bool Game::isGameOver() const
{
    return m_over;
}

int Game::currentAttempt() const
{
    return m_guesses.size();
}

QString Game::answer() const
{
    return m_answer;
}

int Game::attemptsRemaining() const
{
    return m_over ? 0 : MaxAttempts - m_guesses.size();
}

const QVector<QString> &Game::guesses() const
{
    return m_guesses;
}
