#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

// ---------------------------------------------------------------------
// Construction(Main Window)
// ---------------------------------------------------------------------

MainWindow::MainWindow(const QString &profileName, QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), m_profileName(profileName)
{
    ui->setupUi(this);

    // Each profile has its own statistics file; guests share one.
    m_fileManager.setProfile(m_profileName);
    setWindowTitle(m_profileName.isEmpty()
                       ? QString("WordQuest - Guest")
                       : QString("WordQuest - Player: %1").arg(m_profileName));

    // Keep Enter/letters going to the window, not to a focused button.
    ui->newGameButton->setFocusPolicy(Qt::NoFocus);
    ui->statsButton->setFocusPolicy(Qt::NoFocus);
    ui->signOutButton->setFocusPolicy(Qt::NoFocus);
    if (m_profileName.isEmpty())
        ui->signOutButton->setText("Back to Start"); // guests have nothing to sign out of

    ui->verticalLayout->setAlignment(ui->boardContainer, Qt::AlignHCenter);

    createBoard();
    createKeyboard();

    connect(ui->newGameButton, &QPushButton::clicked,
            this, &MainWindow::onNewGameClicked);
    connect(ui->statsButton, &QPushButton::clicked,
            this, &MainWindow::onStatsClicked);
    connect(ui->signOutButton, &QPushButton::clicked,
            this, &MainWindow::onSignOutClicked);

    loadWordLists();
    startNewGame();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------------------------------------------------------------
// Setup helpers(30 tiles in a 6-row x 5-column grid.)
// ---------------------------------------------------------------------

void MainWindow::createBoard()
{
    auto *grid = new QGridLayout(ui->boardContainer);
    grid->setSpacing(6);
    grid->setContentsMargins(0, 0, 0, 0);

    QFont tileFont;
    tileFont.setPointSize(28);
    tileFont.setBold(true);

    for (int row = 0; row < kRows; ++row)
    {
        for (int col = 0; col < kCols; ++col)
        {
            auto *tile = new QLabel(ui->boardContainer);
            tile->setFixedSize(60, 60);
            tile->setAlignment(Qt::AlignCenter);
            tile->setFont(tileFont);
            tile->setStyleSheet(tileStyle("#d3d6da", "#000000", "#A0AF5A"));//(background, textColor, borderColor)=("#ffffff", "#000000", "#d3d6da")
            grid->addWidget(tile, row, col);
            m_tiles[row][col] = tile;
        }
    }
}

// Stage 3: on-screen keyboard (A-Z, Enter, Backspace).
void MainWindow::createKeyboard()
{
    auto *layout = new QVBoxLayout(ui->keyboardContainer);
    layout->setSpacing(6);
    layout->setContentsMargins(0, 0, 0, 0);

    const QStringList letterRows = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};

    for (int r = 0; r < letterRows.size(); ++r)
    {
        auto *rowLayout = new QHBoxLayout();
        rowLayout->setSpacing(5);
        rowLayout->addStretch();

        // Enter sits at the left of the bottom row.
        if (r == 2)
        {
            auto *enter = new QPushButton("ENTER", ui->keyboardContainer);
            enter->setFixedSize(64, 50);
            enter->setFocusPolicy(Qt::NoFocus);
            connect(enter, &QPushButton::clicked,
                    this, [this]()
                    { handleEnter(); });
            rowLayout->addWidget(enter);
        }

        for (const QChar letter : letterRows[r])
        {
            auto *key = new QPushButton(QString(letter), ui->keyboardContainer);
            key->setFixedSize(40, 50);
            key->setFocusPolicy(Qt::NoFocus);
            key->setStyleSheet(tileStyle("#d3d6da", "#000000", "#d3d6da"));//("#aed6f1", "#000000", "#000000")
            connect(key, &QPushButton::clicked,
                    this, [this, letter]()
                    { handleLetter(letter); });
            rowLayout->addWidget(key);
            m_keyButtons.insert(letter, key);
        }

        // Backspace sits at the right of the bottom row.
        if (r == 2)
        {
            auto *back = new QPushButton(QString::fromUtf8("\xE2\x8C\xAB"),
                                         ui->keyboardContainer);
            back->setFixedSize(64, 50);
            back->setFocusPolicy(Qt::NoFocus);
            connect(back, &QPushButton::clicked,
                    this, [this]()
                    { handleBackspace(); });
            rowLayout->addWidget(back);
        }

        rowLayout->addStretch();
        layout->addLayout(rowLayout);
    }
}

// FileManager reads the files; WordManager stores the lists.
void MainWindow::loadWordLists()
{
    const QStringList answers = m_fileManager.loadAnswerWords();
    const QStringList valid = m_fileManager.loadValidWords();
    m_wordManager.loadWords(answers, valid);

    m_wordManager.setDemoMode(true); // start demo mode
}

// ---------------------------------------------------------------------
// Input handling
// ---------------------------------------------------------------------

// Stage 4: physical keyboard.
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key())
    {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        handleEnter();
        return;
    case Qt::Key_Backspace:
        handleBackspace();
        return;
    default:
        break;
    }

    // Ignore Ctrl/Alt shortcuts; accept plain A-Z.
    if (!(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier)))
    {
        const QString text = event->text().toUpper();
        if (text.size() == 1 && text[0] >= QLatin1Char('A') && text[0] <= QLatin1Char('Z'))
        {
            handleLetter(text[0]);
            return;
        }
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::handleLetter(QChar letter)
{
    if (!m_inputEnabled || m_currentGuess.size() >= kCols)
        return;

    m_currentGuess.append(letter.toUpper());
    showMessage(QString());
    refreshCurrentRow();
}

void MainWindow::handleBackspace()
{
    if (!m_inputEnabled || m_currentGuess.isEmpty())
        return;

    m_currentGuess.chop(1);
    showMessage(QString());
    refreshCurrentRow();
}

void MainWindow::handleEnter()
{
    if (!m_inputEnabled)
        return;
    submitCurrentGuess();
}

void MainWindow::submitCurrentGuess()
{
    if (m_currentGuess.size() < kCols)
    {
        showMessage("Not enough letters");
        return;
    }

    const QString guess = m_currentGuess.toLower();

    // [ASSUMPTION] WordManager::isValidWord
    if (!m_wordManager.isValidWord(guess))
    {
        showMessage("Not in word list");
        return;
    }

    // [ASSUMPTION] Game::submitGuess returns exactly 5 statuses.
    const QVector<LetterStatus> statuses = m_game.submitGuess(guess);
    if (statuses.size() != kCols)
    {
        showMessage("Internal error: unexpected result from game");
        return;
    }

    paintRow(m_currentRow, statuses);
    updateKeyboardColors(m_currentGuess, statuses);

    if (m_game.isGameWon())
    {
        finishGame(true);
    }
    else if (m_game.isGameOver())
    {
        finishGame(false);
    }
    else
    {
        ++m_currentRow;
        m_currentGuess.clear();
    }
}

// ---------------------------------------------------------------------
// Game flow
// ---------------------------------------------------------------------

void MainWindow::startNewGame()
{
    // Clear board.
    for (int row = 0; row < kRows; ++row)
    {
        for (int col = 0; col < kCols; ++col)
        {
            m_tiles[row][col]->setText(QString());
            m_tiles[row][col]->setStyleSheet(
               tileStyle("#d3d6da", "#000000", "#A0AF5A"));
        }
    }

    // Clear keyboard colors.
    m_keyStatus.clear();
    for (auto it = m_keyButtons.begin(); it != m_keyButtons.end(); ++it)
        it.value()->setStyleSheet(tileStyle("#d3d6da", "#000000", "#d3d6da"));//

    m_currentGuess.clear();
    m_currentRow = 0;

    // [ASSUMP] WordManager::pickRandomAnswer returns lowercase, or empty.
    m_answer = m_wordManager.pickRandomAnswer();
    if (m_answer.isEmpty())
    {
        m_inputEnabled = false;
        showMessage("Could not load word lists. Check Data/answers.txt");
        return;
    }

    m_game.startNewGame(m_answer);
    m_inputEnabled = true;
    showMessage(QString());
}

void MainWindow::finishGame(bool won)
{
    m_inputEnabled = false;

    if (won)
        showMessage("You won!");
    else
        showMessage("Game over. The word was " + m_answer.toUpper());

    // Rows used = index of the current row + 1.
    recordResult(won, m_currentRow + 1);
}

// Stats are loaded/saved through FileManager only.
void MainWindow::recordResult(bool won, int attemptsUsed)
{
    // [ASSUMPTION] Statistics struct and FileManager load/save signatures.
    Statistics stats;
    m_fileManager.loadStatistics(stats); // first launch: stays at defaults

    ++stats.gamesPlayed;
    if (won)
    {
        ++stats.gamesWon;
        if (attemptsUsed >= 1 && attemptsUsed <= kRows)
            ++stats.guessDistribution[attemptsUsed - 1];
    }
    else
    {
        ++stats.gamesLost;
    }

    if (!m_fileManager.saveStatistics(stats))
    {
        QMessageBox::warning(this, "Statistics",
                             "Could not save statistics to disk.");
    }
}

void MainWindow::onNewGameClicked()
{
    startNewGame();
}

void MainWindow::onSignOutClicked()
{
    // A game is "in progress" if the player has already started playing it.
    const bool inProgress = m_inputEnabled && (m_currentRow > 0 || !m_currentGuess.isEmpty());
    if (inProgress)
    {
        const auto answer = QMessageBox::question(
            this, "Sign Out",
            "A game is in progress. If you leave now, it will not be counted.\n\n"
            "Do you want to leave?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
    }

    emit signOutRequested(); // main.cpp remembers this and shows the start page
    close();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    emit closed();
    QMainWindow::closeEvent(event);
}

void MainWindow::onStatsClicked()
{
    Statistics stats;
    const bool ok = m_fileManager.loadStatistics(stats);

    const int played = stats.gamesPlayed;
    const int winPct = played > 0 ? (stats.gamesWon * 100) / played : 0;

    const QString player = m_profileName.isEmpty() ? QString("Guest") : m_profileName;
    QString text = QString("Player: %1\n\nGames played: %2\nWins: %3\nLosses: %4\n"
                           "Win rate: %5%\n\nGuess distribution:\n")
                       .arg(player)
                       .arg(played)
                       .arg(stats.gamesWon)
                       .arg(stats.gamesLost)
                       .arg(winPct);
    for (int i = 0; i < kRows; ++i)
        text += QString("  %1: %2\n").arg(i + 1).arg(stats.guessDistribution[i]);

    if (!ok)
        text += "\n(No saved statistics yet.)";

    QMessageBox::information(this, "Statistics", text);
}

// ---------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------

// Shows the letters typed so far in the current row (not yet submitted).
void MainWindow::refreshCurrentRow()
{
    if (m_currentRow >= kRows)
        return;

    for (int col = 0; col < kCols; ++col)
    {
        QLabel *tile = m_tiles[m_currentRow][col];
        if (col < m_currentGuess.size())
        {
            tile->setText(QString(m_currentGuess[col]));
            tile->setStyleSheet(tileStyle("#d3d6da", "#000000", "#A0AF5A"));
        }
        else
        {
            tile->setText(QString());
            tile->setStyleSheet(tileStyle("#d3d6da", "#000000", "#A0AF5A"));
        }
    }
}

//  color the five tiles after submition of a row.
void MainWindow::paintRow(int row, const QVector<LetterStatus> &statuses)
{
    for (int col = 0; col < kCols; ++col)
    {
        const QString color = colorForStatus(statuses[col]);
        m_tiles[row][col]->setStyleSheet(tileStyle(color, "#000000", color));
    }
}

// A key keeps its best color: green > yellow > gray.
void MainWindow::updateKeyboardColors(const QString &guess,
                                      const QVector<LetterStatus> &statuses)
{
    for (int i = 0; i < kCols && i < guess.size(); ++i)
    {
        const QChar letter = guess[i].toUpper();
        const LetterStatus newStatus = statuses[i];

        if (!m_keyStatus.contains(letter) || statusRank(newStatus) > statusRank(m_keyStatus.value(letter)))
        {
            m_keyStatus.insert(letter, newStatus);
        }
    }

    for (auto it = m_keyStatus.begin(); it != m_keyStatus.end(); ++it)
    {
        QPushButton *button = m_keyButtons.value(it.key(), nullptr);
        if (!button)
            continue;
        const QString color = colorForStatus(it.value());
        button->setStyleSheet(tileStyle(color, "#000000", color));
    }
}

void MainWindow::showMessage(const QString &text)
{
    ui->messageLabel->setText(text);
}

// Single place for the Correct/Present/Absent -> color mapping.
QString MainWindow::colorForStatus(LetterStatus status)
{
    switch (status)
    {
    case LetterStatus::Correct:
        return "#6aaa64"; // green  //#010165(Dark blue), #655B01(deep yellow)
    case LetterStatus::Present:
        return "#c9b458"; // yellow
    case LetterStatus::Absent:
        return "#787c7e"; // gray
    }
    return "#787c7e";
}

QString MainWindow::tileStyle(const QString &background,
                              const QString &textColor,
                              const QString &borderColor)
{
    return QString("background-color: %1; color: %2; "
                   "border: 2px solid %3; font-weight: bold;")
        .arg(background, textColor, borderColor);
}

int MainWindow::statusRank(LetterStatus status)
{
    switch (status)
    {
    case LetterStatus::Absent:
        return 1;
    case LetterStatus::Present:
        return 2;
    case LetterStatus::Correct:
        return 3;
    }
    return 0;
}
