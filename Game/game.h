#pragma once

#include <QString>
#include <QVector>

#include "letterstatus.h"  

class Game
{
public:
    static constexpr int MaxAttempts = 6;  
    static constexpr int WordLength  = 5;

    Game() = default;

    
    void startNewGame(const QString &answer);

  
    QVector<LetterStatus> submitGuess(const QString &guess);

    bool isGameWon() const;
    bool isGameOver() const;
    int  currentAttempt() const;

    
    QString answer() const;                   // lowercase secret word
    int     attemptsRemaining() const;
    const QVector<QString> &guesses() const;  // submitted guesses, lowercase

private:
    QString          m_answer;
    QVector<QString> m_guesses;
    bool             m_won     = false;
    bool             m_over    = true;   
};
