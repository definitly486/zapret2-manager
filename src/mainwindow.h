#pragma once

#include <QMainWindow>
#include <QProcess>
#include <QStringList>

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QLabel;
class QTabWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void startZapret();
    void stopZapret();
    void restartZapret();
    void refreshStatus();
    void saveSettings();
    void testDomain();

private:
    struct CommandResult {
        int exitCode = -1;
        QString output;
        bool ok = false;
    };

    CommandResult runCommand(const QString &program,
                             const QStringList &arguments,
                             int timeoutMs = 10000);
    void appendLog(const QString &message);
    void loadSettings();
    bool validateSettings();
    bool ensureKernelModules();
    bool ruleNumberExists(const QString &number);
    bool removeManagedRule(const QString &number, bool outbound);
    bool processIsRunning(qint64 *pid = nullptr);
    QStringList hostlistEntries() const;
    QString pidFile() const;
    QString hostlistFile() const;

    QTabWidget *tabs = nullptr;
    QLabel *statusLabel = nullptr;
    QLabel *pidLabel = nullptr;
    QLineEdit *interfaceEdit = nullptr;
    QLineEdit *portEdit = nullptr;
    QLineEdit *outRuleEdit = nullptr;
    QLineEdit *inRuleEdit = nullptr;
    QLineEdit *zapretDirEdit = nullptr;
    QLineEdit *dvtwsEdit = nullptr;
    QLineEdit *luaDirEdit = nullptr;
    QLineEdit *payloadEdit = nullptr;
    QLineEdit *desync1Edit = nullptr;
    QLineEdit *desync2Edit = nullptr;
    QLineEdit *testDomainEdit = nullptr;
    QPlainTextEdit *hostlistEdit = nullptr;
    QPlainTextEdit *logEdit = nullptr;
};
