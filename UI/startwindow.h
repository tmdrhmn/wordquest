#pragma once

#include <QDialog>
#include <QString>

#include "../Storage/profilemanager.h"

class StartWindow : public QDialog
{
    Q_OBJECT   // build in marco.enables meta object functions or features for this class

public:
    explicit StartWindow(QWidget *parent = nullptr);  // disables impicit conversion
    void accept() override;

    QString profileName() const { return m_profileName; }
    bool isGuest() const { return m_profileName.isEmpty(); }

private slots:   //button signal response functions
    void onCreateProfile();
    void onSignIn();
    void onGuest();

private:
    
    bool askCredentials(const QString &title, bool askConfirm,
                        QString &username, QString &password);

    ProfileManager m_profiles;
    QString m_profileName; // empty = guest
};
