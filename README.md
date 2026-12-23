# WordQuest Project

An offline desktop WordQuest game for Windows, written in C++ with Qt 6 Widgets and CMake.

- 6 attempts, 5-letter words (board: 6 rows x 5 columns)
- Green = correct position, yellow = wrong position, gray = not in the word
- Physical keyboard and on-screen keyboard
- Local word lists and local statistics. No internet, server or login.

## Requirements

- Qt 6 (with the Widgets module), installed with the Qt Maintenance Tool
- Qt Creator
- A C++17 compiler (MinGW or MSVC, installed together with the Qt kit)
- CMake 3.16 or newer (included with Qt Creator)

## How to open, build and run

1. Open Qt Creator.
2. Choose **File > Open File or Project...** and select `CMakeLists.txt` from this folder.
3. Select a **Qt 6 kit** (for example "Desktop Qt 6.x MinGW 64-bit") and click **Configure Project**.
4. Press **Ctrl+B** to build.
5. Press **Ctrl+R** to run.



## Start page and profiles

When the program starts, a start page appears before the game:

- **Create Profile**: choose a username (3-16 letters, digits or `_`) and a password (at least 4 characters).
- **Sign In**: open an existing profile with its username and password.
- **Play as Guest**: start right away without a profile.

Profiles exist only on this computer (no internet or online account). Each profile has its own
statistics file. Passwords are stored only as a salted SHA-256 hash. This is a simple local
feature, not strong security. Closing the start page closes the program.

In the game, the bottom-right button is **Sign Out** (profiles) or **Back to Start** (guests). It returns
to the start page so another player can sign in. If a game is in progress, a confirmation box appears and
the unfinished game is not counted in the statistics. Closing the game window with the X button exits
the program.

## How to play

- Type letters with your keyboard or click the on-screen keys.
- **Enter** submits a 5-letter word. **Backspace** deletes a letter.
- Only words from the valid-word list are accepted.
- Click **New Game** to start again. Click **Statistics** to see your results.
- Click **Sign Out** to return to the start page.

## Project structure

```
WordQuestProject/
|-- CMakeLists.txt        build instructions
|-- main.cpp              program start
|-- README.md             this file
|-- UI/                   start page, window, board, keyboard
|   |-- startwindow.h / .cpp
|   |-- mainwindow.h / .cpp / .ui
|-- Game/                 game rules
|   |-- game.h / .cpp
|   |-- wordchecker.h / .cpp
|   |-- wordmanager.h / .cpp
|-- Storage/              files and statistics
|   |-- filemanager.h / .cpp
|   |-- profilemanager.h / .cpp
|-- Data/
|   |-- answers.txt       words that can become the secret answer
|   |-- valid_words.txt   words accepted as guesses
|-- Tests/
    |-- manual_test_checklist.txt
```

## Who owns what

| Member | Role | Files |
|---|---|---|
| Madhusudan Biswas | Team leader, setup, integration | `CMakeLists.txt`, `main.cpp`, `README,.md`,`Game/game.*` |
| Jarin Afroz | Game rules and core logic | , `Game/wordchecker.*`, `Game/wordmanager.*` |
| Arshadul Wahab Akib | Qt graphical user interface | `UI/mainwindow.h`, `.cpp`, `.ui` |
| Al Zahir Rifat | Files, statistics, testing | `Storage/filemanager.*`, `Data/*.txt`, `Tests/*` |
|ZM Tahmid Rahman |Login page storage|`Storage/profilemanager.*`
## Where data is stored

- **Word lists** (`answers.txt`, `valid_words.txt`): kept in the `Data/` folder in the source.
  CMake copies them next to the built program after every build.
- **Profiles**: `profiles.txt` in the same folder as the statistics (usernames and password hashes).
- **Statistics**: one file per player, `statistics_<username>.txt` (guests use `statistics.txt`), saved in the user's application-data folder, not in the program folder.
  On Windows this is:

  ```
  C:\Users\<your-user-name>\AppData\Roaming\WordQuestTeam\WordQuest\
  ```

  The folder name comes from the organization name (`WordQuestTeam`) and application name
  (`WordQuest`) set in `main.cpp`. If either is changed, old statistics will not be found.

To reset statistics, close the game and delete the statistics file in that folder.

## Agreed interfaces 

- `Game`: `startNewGame(const QString&)`, `submitGuess(const QString&)` returning five
  `LetterStatus` values, `isGameWon()`, `isGameOver()`, `currentAttempt()`
- `WordManager`: `loadWords(answers, valid)`, `pickRandomAnswer()`, `isValidWord(guess)`
- `FileManager`: `loadAnswerWords()`, `loadValidWords()`, `loadStatistics(Statistics&)`,
  `saveStatistics(const Statistics&)`
- `Statistics`: `gamesPlayed`, `gamesWon`, `gamesLost`, `guessDistribution[6]`
- Words are passed to the game logic in lowercase; the board shows uppercase.


## Common build errors

| Error | Usual cause |
|---|---|
| `No such file or directory` for an `#include` | Wrong file or folder name or case; check the path |
| `undefined reference to ...` / `unresolved external symbol` | A `.cpp` file is missing from `CMakeLists.txt`, or a function is declared but never defined |
| `multiple definition of ...` | A function is defined in a `.h` file or in two `.cpp` files |
| `ui_mainwindow.h: No such file` | `mainwindow.ui` is not listed in CMake, or CMake was not re-run |
| `vtable for ... undefined` | A class with `Q_OBJECT` is not listed in CMake; run CMake again |
| Game says it could not load word lists | `answers.txt` or `valid_words.txt` is missing or empty in `Data/` |

## Running on another Windows computer

Run `windeployqt` (found in the Qt `bin` folder of your kit) on the built `.exe` to collect
the Qt DLLs, then copy the whole folder, including `answers.txt` and `valid_words.txt`.

## Backups

No Git is used. Before every milestone, copy the whole project folder and add the date to
its name, for example `WordQuestProject_2026-11-17`.
