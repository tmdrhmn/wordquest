#include "startwindow.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

StartWindow::StartWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("WordQuest");
    setFixedSize(380, 420);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 30, 40, 30); //left right up
    layout->setSpacing(14);

    auto *title = new QLabel("WORDQUEST", this);
    QFont titleFont = title->font();  //title font return 
    titleFont.setPointSize(26);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);  //alignment flag

    auto *subtitle = new QLabel("Guess the five-letter word\nin six tries", this);
    subtitle->setAlignment(Qt::AlignCenter);

    auto *createButton = new QPushButton("Create Profile", this);
    auto *signInButton = new QPushButton("Sign In", this);
    auto *guestButton = new QPushButton("Play as Guest", this);
    for (QPushButton *b : {createButton, signInButton, guestButton}) //range based for loop
    {
        b->setMinimumHeight(46);
        b->setFocusPolicy(Qt::NoFocus);  // keyboard tab will not work to select button
    }

        // Bright green = main action, same green as the "Start Game" button.
    createButton->setStyleSheet(
        "QPushButton { background-color: #4ade80; color: #121213; border: none;"
        " border-radius: 4px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #86efac; }");

    auto *note = new QLabel("Profiles are saved only on this computer.", this);
    note->setAlignment(Qt::AlignCenter);
    note->setStyleSheet("color: #787c7e; font-size: 11px;");

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(10);
    layout->addWidget(createButton);
    layout->addWidget(signInButton);
    layout->addWidget(guestButton);
    layout->addStretch(); // expandable empty space  
    layout->addWidget(note);

    connect(createButton, &QPushButton::clicked, this, &StartWindow::onCreateProfile);
    connect(signInButton, &QPushButton::clicked, this, &StartWindow::onSignIn);
    connect(guestButton, &QPushButton::clicked, this, &StartWindow::onGuest);
}

bool StartWindow::askCredentials(const QString &title, bool askConfirm,
                                 QString &username, QString &password)
{
    QDialog dialog(this);  // dialog box create
    dialog.setWindowTitle(title);   // from parameter
    dialog.setMinimumWidth(320);

    auto *form = new QFormLayout();  // label and input field horaizontally 

    auto *userEdit = new QLineEdit(username, &dialog); // username initial text.
    userEdit->setMaxLength(ProfileManager::MaxUsernameLength);
    userEdit->setPlaceholderText("letters, digits, _");

    auto *passEdit = new QLineEdit(&dialog);
    passEdit->setEchoMode(QLineEdit::Password);  //password hide. QLineEdit::Password-->build in enum
    form->addRow("Username:", userEdit);
    form->addRow("Password:", passEdit);

    QLineEdit *confirmEdit = nullptr;
    if (askConfirm)
    {
        confirmEdit = new QLineEdit(&dialog);
        confirmEdit->setEchoMode(QLineEdit::Password);
        form->addRow("Confirm password:", confirmEdit);
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,  //bitwisw or operator-> |
                                         &dialog);
    auto *outer = new QVBoxLayout(&dialog);  //horizontally arrange
    outer->addLayout(form);
    outer->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]()
            {
        if (confirmEdit && confirmEdit->text() != passEdit->text()) {
            QMessageBox::warning(&dialog, title, "The two passwords do not match.");
            return;
        }
        dialog.accept(); });

    if (userEdit->text().isEmpty())
        userEdit->setFocus();
    else
        passEdit->setFocus();

    if (dialog.exec() != QDialog::Accepted)
        return false;

    username = userEdit->text();
    password = passEdit->text();
    return true;
}

void StartWindow::onCreateProfile()
{
    QString user, pass;
  
    while (askCredentials("Create Profile", true, user, pass))
    {
        const ProfileManager::Result r = m_profiles.createProfile(user, pass);
        if (r == ProfileManager::Result::Ok)
        {
            m_profileName = ProfileManager::normalizeName(user);
            QMessageBox::information(this, "Create Profile",
                                     QString("Profile created. Welcome, %1!")  //%1 placeholder of username
                                         .arg(m_profileName));
            accept();
            return;
        }
        QMessageBox::warning(this, "Create Profile", ProfileManager::messageFor(r));
    }
}

void StartWindow::onSignIn()
{
    if (m_profiles.profileNames().isEmpty()) //check if profile exists
    {
        QMessageBox::information(this, "Sign In",
                                 "There are no profiles yet.\nPlease create one first.");
        return;
    }

    QString user, pass;
    while (askCredentials("Sign In", false, user, pass))
    {
        const ProfileManager::Result r = m_profiles.signIn(user, pass);
        if (r == ProfileManager::Result::Ok)
        {
            m_profileName = ProfileManager::normalizeName(user);
            accept();
            return;
        }
        QMessageBox::warning(this, "Sign In", ProfileManager::messageFor(r));
    }
}

void StartWindow::onGuest()
{
    m_profileName.clear();
    accept();
}
void StartWindow::accept()
{
    QDialog help(this);
    help.setWindowTitle("How to Play");
    help.setFixedSize(380, 420);
    help.setStyleSheet("QDialog { background-color: #121213; }"
                       "QLabel { color: #ffffff; }");

    auto *layout = new QVBoxLayout(&help);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->setSpacing(14);

    auto *title = new QLabel("HOW TO PLAY", &help);
    QFont titleFont = title->font();
    titleFont.setPointSize(26);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto *text = new QLabel(
        "Guess the five-letter word in six tries.<br><br>"
        "<b style='color:#4ade80'>GREEN</b> = right letter, right place<br><br>"
        "<b style='color:#facc15'>YELLOW</b> = right letter, wrong place<br><br>"
        "<b style='color:#cbd5e1'>GRAY</b> = letter is not in the word", &help);
    text->setAlignment(Qt::AlignCenter);
    text->setWordWrap(true);

    auto *startButton = new QPushButton("Start Game", &help);
    startButton->setMinimumHeight(46);
    startButton->setFocusPolicy(Qt::NoFocus);
    startButton->setStyleSheet(
        "QPushButton { background-color: #4ade80; color: #121213; border: none;"
        " border-radius: 4px; font-weight: bold; font-size: 14px; }"
        "QPushButton:hover { background-color: #86efac; }");
    connect(startButton, &QPushButton::clicked, &help, &QDialog::accept);

    layout->addWidget(title);
    layout->addWidget(text);
    layout->addStretch();  //flexible empty space 
    layout->addWidget(startButton);

    help.exec();
    QDialog::accept();//startwindow accept funtion
}
