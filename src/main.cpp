#include "mainwindow.h"
#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <unistd.h>
int main(int argc,char *argv[]){
 QApplication app(argc,argv);
 QApplication::setApplicationName("Zapret2 Manager");
 QApplication::setOrganizationName("Zapret2Manager");
 QApplication::setWindowIcon(QIcon(":/icons/zapret2-manager.svg"));
 if(geteuid()!=0){
  QMessageBox::critical(nullptr,"Требуются права root",
   "Для управления NFQUEUE и nftables запустите приложение от root:\n\nsudo zapret2-manager");
  return 1;
 }
 MainWindow window;window.setWindowIcon(QIcon(":/icons/zapret2-manager.svg"));window.show();return app.exec();
}
