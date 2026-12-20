#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>
#include <unistd.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Zapret2 Manager");
    QApplication::setOrganizationName("Zapret2Manager");

    if (geteuid() != 0) {
        QMessageBox::critical(nullptr, "Требуются права root",
            "Для управления ipfw и dvtws2 запустите приложение от root:\n\n"
            "doas zapret2-manager");
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
