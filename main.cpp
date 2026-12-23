
#include <QApplication>
#include <QCoreApplication>
#include <QEventLoop>

#include "UI/mainwindow.h"
#include "UI/startwindow.h"

int main(int argc, char *argv[])//command line argument 
{
    QApplication app(argc, argv);

    //   C:\Users\<user>\AppData\Roaming\WordQuestTeam\WordQuest
    QCoreApplication::setOrganizationName("WordQuestTeam");
    QCoreApplication::setApplicationName("WordQuest");


    app.setQuitOnLastWindowClosed(false);

    while (true)  
    {
      
        StartWindow start;
        if (start.exec() != QDialog::Accepted)
            break;

        MainWindow window(start.profileName()); // empty name = guest

        bool signedOut = false;
        QEventLoop loop;
        QObject::connect(&window, &MainWindow::signOutRequested,
                         [&signedOut]()
                         { signedOut = true; });
        QObject::connect(&window, &MainWindow::closed, &loop, &QEventLoop::quit);

        window.show();
        loop.exec(); 

        if (!signedOut) 
            break;
        
    }

    return 0;
}
