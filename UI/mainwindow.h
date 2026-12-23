#pragma once

#include <QMainWindow>
#include <QHash>
#include <QString>
#include <QVector>

#include "../Game/game.h"
#include "../Game/wordmanager.h"
#include "../Storage/filemanager.h"

/*
 * MainWindow  (owner: Arshadul Wahab Akib)
 *
 * Presentation and user input ONLY.
 *  - Builds the 6x5 board and the on-screen keyboard.
 *  - Collects typed letters (physical + on-screen keyboard).
 *  - Asks WordManager if a guess is valid, asks Game for the statuses,
 *    then paints them. It never calculates colors/duplicate letters itself.
 *  - Asks FileManager to load/save statistics (no raw file code here).
 *
 * ------------------------------------------------------------------
 * INTERFACE ASSUMPTIONS (confirm with Jarin and Rifat; only the places
 * marked [ASSUMPTION] in mainwindow.cpp need to change if they differ):
 *
 *  Game (Jarin) - exactly as in the guideline:
 *      void startNewGame(const QString &answer);
 *      QVector<LetterStatus> submitGuess(const QString &guess);
 *      bool isGameWon() const;  bool isGameOver() const;
 *      LetterStatus { Absent, Present, Correct }
 *
 *  WordManager (Jarin):
 *      bool    loadWords(const QStringList &answers, const QStringList &valid);
 *      QString pickRandomAnswer() const;          // empty if no answers
 *      bool    isValidWord(const QString &guess) const;
 *
 *  FileManager (Rifat):
 *      struct Statistics { int gamesPlayed; int gamesWon; int gamesLost;
 *                          int guessDistribution[6]; };   // all default 0
 *      QStringList loadAnswerWords() const;
 *      QStringList loadValidWords() const;
 *      bool loadStatistics(Statistics &stats) const;
 *      bool saveStatistics(const Statistics &stats) const;
 *
 *  Letter case: words are passed to Game/WordManager in LOWERCASE
 *  (matching the sample word files); the board displays UPPERCASE.
 * ------------------------------------------------------------------
 */

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QLabel;
class QPushButton;
class QKeyEvent;
class QCloseEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // profileName: the signed-in player. Empty = guest.
    explicit MainWindow(const QString &profileName = QString(),
                        QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    // The player chose Sign Out (or "Back to Start" as a guest): main.cpp
    // should show the start page again.
    void signOutRequested();
    // Emitted whenever the window is closed, for any reason.
    void closed();

protected:
    // Physical keyboard: letters, Enter, Backspace.
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onNewGameClicked();
    void onStatsClicked();
    void onSignOutClicked();

private:
    // ---- setup ----
    void createBoard();
    void createKeyboard();
    void loadWordLists();

    // ---- input handling (shared by physical and on-screen keyboard) ----
    void handleLetter(QChar letter);
    void handleBackspace();
    void handleEnter();
    void submitCurrentGuess();

    // ---- game flow ----
    void startNewGame();
    void finishGame(bool won);
    void recordResult(bool won, int attemptsUsed);

    // ---- display helpers ----
    void refreshCurrentRow();
    void paintRow(int row, const QVector<LetterStatus> &statuses);
    void updateKeyboardColors(const QString &guess,
                              const QVector<LetterStatus> &statuses);
    void showMessage(const QString &text);
    void setKeyboardEnabled(bool enabled);

    // The ONLY place where LetterStatus is mapped to a color.
    static QString colorForStatus(LetterStatus status);
    static QString tileStyle(const QString &background,
                             const QString &textColor,
                             const QString &borderColor);
    static int statusRank(LetterStatus status);

    static constexpr int kRows = 6;
    static constexpr int kCols = 5;

    Ui::MainWindow *ui;

    // Logic / storage objects (owned by value; MainWindow only calls them).
    Game        m_game;
    WordManager m_wordManager;
    FileManager m_fileManager;

    // Widgets created in code.
    QLabel *m_tiles[kRows][kCols] = {};
    QHash<QChar, QPushButton *> m_keyButtons;
    QHash<QChar, LetterStatus>  m_keyStatus;   // best status seen per letter

    // UI state.
    QString m_currentGuess;     // letters typed in the current row (UPPERCASE)
    QString m_answer;           // lowercase answer, shown only when the player loses
    QString m_profileName;      // empty = guest
    int     m_currentRow = 0;   // row being typed into (0..5)
    bool    m_inputEnabled = false;
};
