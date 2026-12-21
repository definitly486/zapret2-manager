#include "mainwindow.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProcess>
#include <QThread>
#include <signal.h>
#include <cerrno>
#include <unistd.h>
#define PID "/run/zapret2-manager.pid"
#define HOSTS "/var/lib/zapret2-manager/hostlist.txt"
#ifndef ZAPRET2_MANAGER_LUA_DIR
#define ZAPRET2_MANAGER_LUA_DIR "/usr/share/zapret2-manager/lua"
#endif
#ifndef ZAPRET2_MANAGER_NFQWS2_PATH
#define ZAPRET2_MANAGER_NFQWS2_PATH "/usr/libexec/zapret2-manager/nfqws2"
#endif
MainWindow::MainWindow(QWidget*p):QMainWindow(p){
 setWindowTitle("Zapret2 Manager — Linux");resize(780,620);auto*w=new QWidget;auto*v=new QVBoxLayout(w);
 auto*g=new QGroupBox("NFQUEUE status");auto*f=new QFormLayout(g);status=new QLabel("Unknown");pidLabel=new QLabel("—");f->addRow("Service",status);f->addRow("PID",pidLabel);v->addWidget(g);
 auto*s=new QGroupBox("Settings");auto*sf=new QFormLayout(s);queue=new QLineEdit("200");binary=new QLineEdit(QStringLiteral(ZAPRET2_MANAGER_NFQWS2_PATH));lua=new QLineEdit(QStringLiteral(ZAPRET2_MANAGER_LUA_DIR));
 payload=new QLineEdit("tls_client_hello");desync1=new QLineEdit("wssize:wsize=1:scale=6");desync2=new QLineEdit("multidisorder:pos=midsld");
 sf->addRow("NFQUEUE number",queue);sf->addRow("Bundled nfqws2",binary);sf->addRow("Lua directory",lua);sf->addRow("Payload",payload);sf->addRow("Lua desync 1",desync1);sf->addRow("Lua desync 2",desync2);v->addWidget(s);
 hosts=new QPlainTextEdit;hosts->setPlainText("youtube.com\ngooglevideo.com\nytimg.com\nyoutubei.googleapis.com\nyoutube.googleapis.com\n");v->addWidget(new QLabel("Hostlist"));v->addWidget(hosts,1);
 auto*h=new QHBoxLayout;for(auto pair:{qMakePair(QString("Start"),&MainWindow::startZapret),qMakePair(QString("Stop"),&MainWindow::stopZapret),qMakePair(QString("Restart"),&MainWindow::restartZapret),qMakePair(QString("Save"),&MainWindow::saveSettings)}){auto*b=new QPushButton(pair.first);h->addWidget(b);connect(b,&QPushButton::clicked,this,pair.second);}v->addLayout(h);
 output=new QPlainTextEdit;output->setReadOnly(true);v->addWidget(output,1);setCentralWidget(w);load();refreshStatus();auto*t=new QTimer(this);connect(t,&QTimer::timeout,this,&MainWindow::refreshStatus);t->start(2000);
}
void MainWindow::log(const QString&s){output->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss ")+s);}
MainWindow::Result MainWindow::run(const QString&cmd,const QStringList&a){QProcess p;p.start(cmd,a);if(!p.waitForStarted(3000))return{-1,p.errorString(),false};if(!p.waitForFinished(10000)){p.kill();return{-1,"timeout",false};}QString o=p.readAllStandardOutput()+p.readAllStandardError();return{p.exitCode(),o,p.exitStatus()==QProcess::NormalExit&&p.exitCode()==0};}
bool MainWindow::running(qint64*outPid){QFile f(PID);if(!f.open(QIODevice::ReadOnly))return false;bool ok=false;auto n=f.readAll().trimmed().toLongLong(&ok);if(!ok||n<2)return false;if(kill((pid_t)n,0)==0||errno==EPERM){if(outPid)*outPid=n;return true;}return false;}
void MainWindow::refreshStatus(){qint64 p;if(running(&p)){status->setText("Running");pidLabel->setText(QString::number(p));}else{status->setText("Stopped");pidLabel->setText("—");}}
void MainWindow::load(){QSettings s;queue->setText(s.value("queue","200").toString());binary->setText(s.value("binary",QStringLiteral(ZAPRET2_MANAGER_NFQWS2_PATH)).toString());lua->setText(s.value("lua",QStringLiteral(ZAPRET2_MANAGER_LUA_DIR)).toString());payload->setText(s.value("payload","tls_client_hello").toString());desync1->setText(s.value("desync1","wssize:wsize=1:scale=6").toString());desync2->setText(s.value("desync2","multidisorder:pos=midsld").toString());hosts->setPlainText(s.value("hosts",hosts->toPlainText()).toString());}
void MainWindow::saveSettings(){QSettings s;s.setValue("queue",queue->text());s.setValue("binary",binary->text());s.setValue("lua",lua->text());s.setValue("payload",payload->text());s.setValue("desync1",desync1->text());s.setValue("desync2",desync2->text());s.setValue("hosts",hosts->toPlainText());log("Settings saved.");}
void MainWindow::startZapret(){
 bool ok=false;int q=queue->text().toInt(&ok);if(!ok||q<1||q>65535){QMessageBox::warning(this,"Queue","NFQUEUE must be 1–65535");return;}
 if(running()){log("Already running");return;}QFileInfo b(binary->text());if(!b.isExecutable()){QMessageBox::critical(this,"nfqws2","Bundled executable missing/not executable");return;}
 for(auto n:{"zapret-lib.lua","zapret-auto.lua","zapret-antidpi.lua","zapret-obfs.lua","zapret-pcap.lua"})if(!QFileInfo(lua->text()+"/"+n).isFile()){QMessageBox::critical(this,"Lua",QString("Missing ")+n);return;}
 if(hosts->toPlainText().trimmed().isEmpty()){QMessageBox::warning(this,"Hostlist","Hostlist is empty");return;}saveSettings();
 run("/sbin/modprobe",{"nfnetlink_queue"});QDir().mkpath("/var/lib/zapret2-manager");QFile hf(HOSTS);if(!hf.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::critical(this,"Hostlist",hf.errorString());return;}hf.write(hosts->toPlainText().toUtf8());hf.close();
 run("/usr/sbin/nft",{"delete","table","inet","zapret2_manager"});auto t=run("/usr/sbin/nft",{"add","table","inet","zapret2_manager"});if(!t.ok){QMessageBox::critical(this,"nft",t.output);return;}
 auto c1=run("/usr/sbin/nft",{"add","chain","inet","zapret2_manager","output","{","type","filter","hook","output","priority","mangle;","policy","accept;","}"});
 auto c2=run("/usr/sbin/nft",{"add","chain","inet","zapret2_manager","input","{","type","filter","hook","input","priority","mangle;","policy","accept;","}"});
 auto r1=run("/usr/sbin/nft",{"add","rule","inet","zapret2_manager","output","tcp","dport","{","80,","443","}","queue","num",QString::number(q),"bypass"});
 auto r2=run("/usr/sbin/nft",{"add","rule","inet","zapret2_manager","input","tcp","sport","{","80,","443","}","queue","num",QString::number(q),"bypass"});
 if(!c1.ok||!c2.ok||!r1.ok||!r2.ok){run("/usr/sbin/nft",{"delete","table","inet","zapret2_manager"});QMessageBox::critical(this,"nftables",c1.output+c2.output+r1.output+r2.output);return;}
 QStringList a={"--daemon","--debug=@/var/log/zapret2-manager.log","--qnum="+QString::number(q),"--pidfile="+QString(PID)};
 for(auto n:{"zapret-lib.lua","zapret-auto.lua","zapret-antidpi.lua","zapret-obfs.lua","zapret-pcap.lua"})a<<"--lua-init=@"+lua->text()+"/"+n;
 a<<"--hostlist="+QString(HOSTS)<<"--payload="+payload->text()<<"--lua-desync="+desync1->text()<<"--lua-desync="+desync2->text();
 qint64 child=0;if(!QProcess::startDetached(binary->text(),a,QString(),&child)){run("/usr/sbin/nft",{"delete","table","inet","zapret2_manager"});QMessageBox::critical(this,"nfqws2","Failed to launch bundled nfqws2");return;}
 QThread::msleep(700);if(!running()){run("/usr/sbin/nft",{"delete","table","inet","zapret2_manager"});QMessageBox::critical(this,"nfqws2","Process exited; inspect /var/log/zapret2-manager.log");return;}log("nfqws2 started; PID "+QString::number(child));
}
void MainWindow::stopZapret(){qint64 p;if(running(&p)){run("/bin/kill",{"-TERM",QString::number(p)});for(int i=0;i<30&&running();++i)QThread::msleep(100);if(running()){QMessageBox::warning(this,"Stop","nfqws2 did not stop; rules retained");return;}}QFile::remove(PID);run("/usr/sbin/nft",{"delete","table","inet","zapret2_manager"});log("Stopped; manager nftables table removed");refreshStatus();}
void MainWindow::restartZapret(){stopZapret();if(!running())startZapret();}
