#pragma once
#include <QMainWindow>
#include <QStringList>
class QLineEdit; class QPlainTextEdit; class QLabel;
class MainWindow:public QMainWindow{
 Q_OBJECT
public: explicit MainWindow(QWidget* parent=nullptr);
private slots: void startZapret(); void stopZapret(); void restartZapret(); void refreshStatus(); void saveSettings();
private:
 struct Result{int code;QString output;bool ok;};
 Result run(const QString&,const QStringList&);
 bool running(qint64* pid=nullptr); void load(); void log(const QString&);
 QLabel *status=nullptr,*pidLabel=nullptr; QLineEdit *queue=nullptr,*binary=nullptr,*lua=nullptr,*payload=nullptr,*desync1=nullptr,*desync2=nullptr;
 QPlainTextEdit *hosts=nullptr,*output=nullptr;
};
