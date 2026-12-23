#pragma once

#include <QString>
#include <QVector>

#include "letterstatus.h"


class WordChecker
{
public:
    static constexpr int WordLength = 5;

   
    static QVector<LetterStatus> check(const QString &guess,
                                       const QString &answer);
};
