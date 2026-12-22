#include "mainwindow.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QThread>
#include <QTextCursor>
#include <QTimer>

#include <signal.h>
#include <cerrno>
#include <unistd.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Zapret2 Manager — FreeBSD");
    resize(820, 680);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    tabs = new QTabWidget(central);

    // Control tab
    auto *controlPage = new QWidget;
    auto *controlLayout = new QVBoxLayout(controlPage);

    auto *stateBox = new QGroupBox("Состояние");
    auto *stateLayout = new QFormLayout(stateBox);
    statusLabel = new QLabel("Неизвестно");
    pidLabel = new QLabel("—");
    stateLayout->addRow("Служба:", statusLabel);
    stateLayout->addRow("PID dvtws2:", pidLabel);
    controlLayout->addWidget(stateBox);

    auto *buttons = new QHBoxLayout;
    auto *startButton = new QPushButton("Запустить");
    auto *stopButton = new QPushButton("Остановить");
    auto *restartButton = new QPushButton("Перезапустить");
    auto *refreshButton = new QPushButton("Обновить состояние");
    buttons->addWidget(startButton);
    buttons->addWidget(stopButton);
    buttons->addWidget(restartButton);
    buttons->addWidget(refreshButton);
    controlLayout->addLayout(buttons);

    auto *settingsBox = new QGroupBox("Параметры FreeBSD / zapret2");
    auto *settingsForm = new QFormLayout(settingsBox);
    interfaceEdit = new QLineEdit("re0");
    portEdit = new QLineEdit("989");
    outRuleEdit = new QLineEdit("19000");
    inRuleEdit = new QLineEdit("19001");
    zapretDirEdit = new QLineEdit("/usr/local/etc/zapret2");
    dvtwsEdit = new QLineEdit(QStringLiteral(ZAPRET2_MANAGER_DVTWS2_PATH));
    luaDirEdit = new QLineEdit(QStringLiteral(ZAPRET2_MANAGER_LUA_DIR));
    settingsForm->addRow("Сетевой интерфейс:", interfaceEdit);
    settingsForm->addRow("Divert port:", portEdit);
    settingsForm->addRow("Номер исходящего правила:", outRuleEdit);
    settingsForm->addRow("Номер входящего правила:", inRuleEdit);
    settingsForm->addRow("Каталог zapret2:", zapretDirEdit);
    settingsForm->addRow("Путь к dvtws2:", dvtwsEdit);
    settingsForm->addRow("Каталог Lua:", luaDirEdit);
    controlLayout->addWidget(settingsBox);
    controlLayout->addStretch();

    // Strategy tab
    auto *strategyPage = new QWidget;
    auto *strategyLayout = new QVBoxLayout(strategyPage);
    auto *strategyBox = new QGroupBox("Параметры DPI bypass");
    auto *strategyForm = new QFormLayout(strategyBox);
    payloadEdit = new QLineEdit("tls_client_hello");
    desync1Edit = new QLineEdit("wssize:wsize=1:scale=6");
    desync2Edit = new QLineEdit("multidisorder:pos=midsld");
    strategyForm->addRow("Payload:", payloadEdit);
    strategyForm->addRow("Lua desync 1:", desync1Edit);
    strategyForm->addRow("Lua desync 2:", desync2Edit);
    strategyLayout->addWidget(strategyBox);

    auto *hostBox = new QGroupBox("Hostlist — стратегия применяется только к этим доменам");
    auto *hostLayout = new QVBoxLayout(hostBox);
    hostlistEdit = new QPlainTextEdit;
    hostlistEdit->setPlaceholderText("youtube.com\\ngooglevideo.com\\nytimg.com");
    hostlistEdit->setPlainText(
        "youtube.com\n"
        "googlevideo.com\n"
        "ytimg.com\n"
        "youtubei.googleapis.com\n"
        "youtube.googleapis.com\n");
    hostLayout->addWidget(hostlistEdit);
    strategyLayout->addWidget(hostBox, 1);
    auto *saveButton = new QPushButton("Сохранить настройки");
    strategyLayout->addWidget(saveButton);

    // Log tab
    auto *logPage = new QWidget;
    auto *logLayout = new QVBoxLayout(logPage);
    auto *testRow = new QHBoxLayout;
    testDomainEdit = new QLineEdit("chatgpt.com");
    auto *testButton = new QPushButton("Проверить HTTPS");
    testRow->addWidget(new QLabel("Домен:"));
    testRow->addWidget(testDomainEdit, 1);
    testRow->addWidget(testButton);
    logLayout->addLayout(testRow);
    logEdit = new QPlainTextEdit;
    logEdit->setReadOnly(true);
    logLayout->addWidget(logEdit, 1);

    // Debug tab: collect diagnostic information without changing system settings.
    auto *debugPage = new QWidget;
    auto *debugLayout = new QVBoxLayout(debugPage);
    auto *debugButtons = new QHBoxLayout;
    auto *collectDebugButton = new QPushButton("Собрать информацию");
    auto *clearDebugButton = new QPushButton("Очистить");
    debugButtons->addWidget(collectDebugButton);
    debugButtons->addWidget(clearDebugButton);
    debugButtons->addStretch();
    debugLayout->addLayout(debugButtons);
    auto *debugTabs = new QTabWidget(debugPage);

    auto *diagnosticsEdit = new QPlainTextEdit;
    diagnosticsEdit->setReadOnly(true);
    diagnosticsEdit->setPlaceholderText("Здесь будет диагностическая информация FreeBSD и Zapret2.");
    debugTabs->addTab(diagnosticsEdit, "Система");

    auto *trafficPage = new QWidget;
    auto *trafficLayout = new QVBoxLayout(trafficPage);
    trafficLayout->addWidget(new QLabel(
        "Журнал dvtws2: сообщения диагностического режима. Файл: "
        "/var/log/zapret2-manager-dvtws2.log"));
    auto *trafficEdit = new QPlainTextEdit;
    trafficEdit->setReadOnly(true);
    trafficEdit->setMaximumBlockCount(10000);
    trafficEdit->setPlaceholderText(
        "Здесь появятся сообщения dvtws2 после запуска. "
        "Это диагностический журнал, а не гарантированный список каждого пакета.");
    trafficLayout->addWidget(trafficEdit, 1);
    debugTabs->addTab(trafficPage, "Работа dvtws2");
    debugLayout->addWidget(debugTabs, 1);

    tabs->addTab(controlPage, "Управление");
    tabs->addTab(strategyPage, "Стратегия и hostlist");
    tabs->addTab(logPage, "Проверка и журнал");
    tabs->addTab(debugPage, "Debug");
    root->addWidget(tabs);
    setCentralWidget(central);

    connect(startButton, &QPushButton::clicked, this, &MainWindow::startZapret);
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stopZapret);
    connect(restartButton, &QPushButton::clicked, this, &MainWindow::restartZapret);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshStatus);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::saveSettings);
    connect(testButton, &QPushButton::clicked, this, &MainWindow::testDomain);

    const auto collectDebugInfo = [this, diagnosticsEdit]() {
        diagnosticsEdit->clear();
        const auto section = [diagnosticsEdit](const QString &name, const QString &output) {
            diagnosticsEdit->appendPlainText("\n========== " + name + " ==========");
            diagnosticsEdit->appendPlainText(output.isEmpty() ? "(нет вывода)" : output);
        };
        const auto commandSection = [this, section](const QString &name,
                                                     const QString &program,
                                                     const QStringList &args) {
            const CommandResult result = runCommand(program, args, 10000);
            section(name, QString("Команда: %1 %2\nКод завершения: %3\nСтатус: %4\n%5")
                .arg(program, args.join(' '))
                .arg(result.exitCode)
                .arg(result.ok ? "OK" : "ОШИБКА")
                .arg(result.output));
        };

        section("ВРЕМЯ", QDateTime::currentDateTime().toString(Qt::ISODate));
        commandSection("ВЕРСИЯ FREEBSD", "/usr/bin/uname", {"-a"});
        commandSection("FREEBSD VERSION", "/usr/bin/freebsd-version", {});
        commandSection("СЕТЕВЫЕ ИНТЕРФЕЙСЫ", "/sbin/ifconfig", {"-a"});
        commandSection("ПРАВИЛА IPFW", "/sbin/ipfw", {"list"});
        commandSection("СОСТОЯНИЕ IPFW", "/sbin/sysctl", {"net.inet.ip.fw.enable"});
        commandSection("ЗАГРУЖЕННЫЕ МОДУЛИ", "/sbin/kldstat", {});
        commandSection("ВЕРСИЯ DVTWS2", dvtwsEdit->text().trimmed(), {"--version"});

        const QString dvtwsPath = dvtwsEdit->text().trimmed();
        const QString luaDir = luaDirEdit->text().trimmed();
        QString paths;
        const auto addPath = [&paths](const QString &label, const QString &path) {
            const QFileInfo info(path);
            paths += QString("%1: %2\n  существует: %3\n  обычный файл: %4\n  исполняемый: %5\n")
                .arg(label, path)
                .arg(info.exists() ? "да" : "нет")
                .arg(info.isFile() ? "да" : "нет")
                .arg(info.isExecutable() ? "да" : "нет");
        };
        addPath("dvtws2", dvtwsPath);
        addPath("zapret-lib.lua", luaDir + "/zapret-lib.lua");
        addPath("zapret-antidpi.lua", luaDir + "/zapret-antidpi.lua");
        addPath("Каталог zapret2", zapretDirEdit->text().trimmed());
        section("ПУТИ И ФАЙЛЫ", paths);

        qint64 pid = 0;
        QString processInfo = processIsRunning(&pid)
            ? QString("Процесс запущен, PID: %1").arg(pid)
            : "Процесс не обнаружен по PID-файлу.";
        QFile pidFileHandle(pidFile());
        if (pidFileHandle.open(QIODevice::ReadOnly | QIODevice::Text))
            processInfo += "\nСодержимое PID-файла: " + QString::fromLocal8Bit(pidFileHandle.readAll()).trimmed();
        else
            processInfo += "\nPID-файл отсутствует или недоступен: " + pidFile();
        section("СОСТОЯНИЕ DVTWS2", processInfo);

        QFile hostFile(hostlistFile());
        if (hostFile.open(QIODevice::ReadOnly | QIODevice::Text))
            section("HOSTLIST", QString::fromUtf8(hostFile.readAll()));
        else
            section("HOSTLIST", "Не удалось прочитать " + hostlistFile() + ": " + hostFile.errorString());

        const QString settingsInfo =
            "Интерфейс: " + interfaceEdit->text() + "\n" +
            "Divert port: " + portEdit->text() + "\n" +
            "Правило исходящее: " + outRuleEdit->text() + "\n" +
            "Правило входящее: " + inRuleEdit->text() + "\n" +
            "Payload: " + payloadEdit->text() + "\n" +
            "Lua desync 1: " + desync1Edit->text() + "\n" +
            "Lua desync 2: " + desync2Edit->text();
        section("НАСТРОЙКИ ПРИЛОЖЕНИЯ", settingsInfo);
        diagnosticsEdit->moveCursor(QTextCursor::Start);
    };

    connect(collectDebugButton, &QPushButton::clicked, this, collectDebugInfo);
    connect(clearDebugButton, &QPushButton::clicked, trafficEdit, &QPlainTextEdit::clear);

    // Follow the dvtws2 debug log and display new records while the daemon runs.
    const QString dvtwsLogPath = "/var/log/zapret2-manager-dvtws2.log";
    auto *logTimer = new QTimer(this);
    logTimer->setInterval(500);
    auto *logOffset = new qint64(0);
    connect(logTimer, &QTimer::timeout, this, [trafficEdit, dvtwsLogPath, logOffset]() {
        QFile file(dvtwsLogPath);
        if (!file.open(QIODevice::ReadOnly))
            return;
        const qint64 size = file.size();
        if (size < *logOffset)
            *logOffset = 0; // log was rotated or truncated
        if (size == *logOffset)
            return;
        if (!file.seek(*logOffset))
            return;
        const QByteArray data = file.readAll();
        *logOffset = file.pos();
        if (!data.isEmpty()) {
            trafficEdit->moveCursor(QTextCursor::End);
            trafficEdit->insertPlainText(QString::fromLocal8Bit(data));
            trafficEdit->moveCursor(QTextCursor::End);
        }
    });
    // Show the most recent part of an existing log when the application opens.
    {
        QFile existingLog(dvtwsLogPath);
        if (existingLog.open(QIODevice::ReadOnly)) {
            const qint64 start = qMax<qint64>(0, existingLog.size() - 65536);
            existingLog.seek(start);
            const QByteArray tail = existingLog.readAll();
            trafficEdit->setPlainText(QString::fromLocal8Bit(tail));
            *logOffset = existingLog.size();
        }
    }
    logTimer->start();

    loadSettings();
    if (!QDir(zapretDirEdit->text().trimmed()).exists()) {
        QMessageBox::warning(this, "Каталог zapret2 не найден",
            "Каталог " + zapretDirEdit->text().trimmed() + " не существует.\\n\\n"
            "Проверьте, установлен ли zapret2, и укажите правильный каталог "
            "в настройках приложения.");
    }
    refreshStatus();
    appendLog("Zapret2 Manager запущен. Для управления нужны права root.");
    collectDebugInfo();
}

QString MainWindow::pidFile() const
{
    return "/var/run/zapret2-dvtws2.pid";
}

QString MainWindow::hostlistFile() const
{
    return "/var/db/zapret2-manager/hostlist.txt";
}

void MainWindow::appendLog(const QString &message)
{
    const QString line = QString("[%1] %2")
        .arg(QDateTime::currentDateTime().toString("HH:mm:ss"), message);
    logEdit->appendPlainText(line);
}

MainWindow::CommandResult MainWindow::runCommand(
    const QString &program, const QStringList &arguments, int timeoutMs)
{
    QProcess process;
    process.setProgram(program);
    process.setArguments(arguments);
    process.start();
    if (!process.waitForStarted(3000)) {
        return {-1, "Не удалось запустить " + program + ": " + process.errorString(), false};
    }
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(1000);
        return {-1, "Тайм-аут выполнения: " + program, false};
    }
    const QString output = QString::fromLocal8Bit(process.readAllStandardOutput())
                         + QString::fromLocal8Bit(process.readAllStandardError());
    return {process.exitCode(), output.trimmed(), process.exitStatus() == QProcess::NormalExit
                                                   && process.exitCode() == 0};
}

bool MainWindow::validateSettings()
{
    const QString iface = interfaceEdit->text().trimmed();
    const QString port = portEdit->text().trimmed();
    bool portOk = false;
    const int portNum = port.toInt(&portOk);
    if (iface.isEmpty() || !portOk || portNum < 1 || portNum > 65535) {
        QMessageBox::warning(this, "Проверка настроек",
                             "Укажите сетевой интерфейс и корректный порт 1–65535.");
        return false;
    }
    bool outOk = false, inOk = false;
    const int outNum = outRuleEdit->text().toInt(&outOk);
    const int inNum = inRuleEdit->text().toInt(&inOk);
    if (!outOk || !inOk || outNum < 1 || inNum < 1 || outNum > 65534 ||
        inNum > 65534 || outNum == inNum) {
        QMessageBox::warning(this, "Проверка настроек",
                             "Номера ipfw должны быть разными числами от 1 до 65534.");
        return false;
    }
    const QString zapretDir = QDir::cleanPath(zapretDirEdit->text().trimmed());
    if (!QDir(zapretDir).exists()) {
        QMessageBox::warning(this, "Каталог zapret2 не найден",
            "Каталог " + zapretDir + " не существует.\\n\\n"
            "Установите zapret2 или укажите правильный каталог в настройках.");
        return false;
    }

    const QString dvtwsPath = QDir::cleanPath(dvtwsEdit->text().trimmed());
    const QString luaDir = QDir::cleanPath(luaDirEdit->text().trimmed());
    const QFileInfo dvtwsInfo(dvtwsPath);
    const QStringList requiredLuaFiles = {
        "zapret-lib.lua",
        "zapret-auto.lua",
        "zapret-antidpi.lua",
        "zapret-obfs.lua",
        "zapret-pcap.lua"
    };

    QStringList missingPaths;
    if (!dvtwsInfo.isFile() || !dvtwsInfo.isExecutable())
        missingPaths << dvtwsPath + " (нет файла или права на выполнение)";

    for (const QString &file : requiredLuaFiles) {
        const QString path = luaDir + "/" + file;
        if (!QFileInfo(path).isFile())
            missingPaths << path;
    }

    if (!missingPaths.isEmpty()) {
        QMessageBox::warning(this, "Проверка путей",
            "Не найдены необходимые файлы:\n\n" + missingPaths.join("\n") +
            "\n\nУкажите правильные пути в настройках.");
        return false;
    }
    if (hostlistEntries().isEmpty()) {
        QMessageBox::warning(this, "Пустой hostlist",
                             "Добавьте хотя бы один домен. Пустой список не будет запущен.");
        return false;
    }
    return true;
}

bool MainWindow::ensureKernelModules()
{
    for (const QString &module : {QString("ipfw"), QString("ipdivert")}) {
        auto check = runCommand("/sbin/kldstat", {"-q", "-m", module});
        if (!check.ok) {
            auto load = runCommand("/sbin/kldload", {module});
            if (!load.ok) {
                appendLog("Ошибка загрузки модуля " + module + ": " + load.output);
                return false;
            }
            appendLog("Загружен модуль ядра: " + module);
        }
    }
    auto fw = runCommand("/sbin/sysctl", {"-n", "net.inet.ip.fw.enable"});
    if (!fw.ok || fw.output.trimmed() != "1") {
        appendLog("ipfw выключен. Приложение не включает firewall автоматически.");
        QMessageBox::warning(this, "ipfw выключен",
            "Сейчас net.inet.ip.fw.enable не равен 1.\n"
            "Приложение не будет включать firewall автоматически, чтобы не нарушить "
            "существующие правила и сеть.\n\n"
            "Проверьте правила ipfw и включите firewall вручную, если это безопасно.");
        return false;
    }
    return true;
}

bool MainWindow::ruleNumberExists(const QString &number)
{
    auto result = runCommand("/sbin/ipfw", {"list"});
    if (!result.ok) {
        appendLog("Не удалось прочитать правила ipfw: " + result.output);
        return true;
    }
    const QString prefix = number + " ";
    for (const QString &line : result.output.split('\n')) {
        if (line.trimmed().startsWith(prefix))
            return true;
    }
    return false;
}

QStringList MainWindow::hostlistEntries() const
{
    QStringList entries;
    for (QString line : hostlistEdit->toPlainText().split('\n')) {
        line = line.trimmed();
        if (!line.isEmpty() && !line.startsWith('#'))
            entries << line;
    }
    return entries;
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue("interface", interfaceEdit->text().trimmed());
    settings.setValue("port", portEdit->text().trimmed());
    settings.setValue("outRule", outRuleEdit->text().trimmed());
    settings.setValue("inRule", inRuleEdit->text().trimmed());
    settings.setValue("zapretDir", zapretDirEdit->text().trimmed());
    settings.setValue("dvtws", dvtwsEdit->text().trimmed());
    settings.setValue("luaDir", luaDirEdit->text().trimmed());
    settings.setValue("payload", payloadEdit->text().trimmed());
    settings.setValue("desync1", desync1Edit->text().trimmed());
    settings.setValue("desync2", desync2Edit->text().trimmed());
    settings.setValue("hostlist", hostlistEdit->toPlainText());
    appendLog("Настройки сохранены.");
}

void MainWindow::loadSettings()
{
    QSettings settings;
    interfaceEdit->setText(settings.value("interface", "re0").toString());
    portEdit->setText(settings.value("port", "989").toString());
    outRuleEdit->setText(settings.value("outRule", "19000").toString());
    inRuleEdit->setText(settings.value("inRule", "19001").toString());
    const QString defaultZapretDir = "/usr/local/etc/zapret2";
    const QString defaultDvtws = QStringLiteral(ZAPRET2_MANAGER_DVTWS2_PATH);
    const QString defaultLuaDir = QStringLiteral(ZAPRET2_MANAGER_LUA_DIR);

    QString savedZapretDir = settings.value("zapretDir", defaultZapretDir).toString();
    // Correct the old erroneous default (/usr/local/etc/zapret2/zapret2).
    if (!QDir(savedZapretDir).exists() && QDir(defaultZapretDir).exists())
        savedZapretDir = defaultZapretDir;
    zapretDirEdit->setText(savedZapretDir);

    QString savedDvtws = settings.value("dvtws", defaultDvtws).toString();
    // Migrate the previous system-wide default to the application-bundled binary.
    if (savedDvtws.isEmpty() || QDir::cleanPath(savedDvtws) == "/usr/local/bin/dvtws2")
        savedDvtws = defaultDvtws;
    dvtwsEdit->setText(savedDvtws);

    QString savedLuaDir = settings.value("luaDir", defaultLuaDir).toString();

    // Migrate the old system-wide Lua directory to the bundled modules.
    // A custom directory selected by the user is preserved.
    if (savedLuaDir.isEmpty() ||
        QDir::cleanPath(savedLuaDir) == "/usr/local/etc/zapret2") {
        savedLuaDir = defaultLuaDir;
    }

    luaDirEdit->setText(savedLuaDir);
    payloadEdit->setText(settings.value("payload", "tls_client_hello").toString());
    desync1Edit->setText(settings.value("desync1", "wssize:wsize=1:scale=6").toString());
    desync2Edit->setText(settings.value("desync2", "multidisorder:pos=midsld").toString());
    hostlistEdit->setPlainText(settings.value("hostlist",
        "youtube.com\ngooglevideo.com\nytimg.com\nyoutubei.googleapis.com\nyoutube.googleapis.com\n").toString());
}

bool MainWindow::processIsRunning(qint64 *pid) 
{
    QFile file(pidFile());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    bool ok = false;
    const qint64 value = file.readAll().trimmed().toLongLong(&ok);
    if (!ok || value <= 1)
        return false;
    if (::kill(static_cast<pid_t>(value), 0) == 0 || errno == EPERM) {
        if (pid) *pid = value;
        return true;
    }
    return false;
}

void MainWindow::refreshStatus()
{
    qint64 pid = 0;
    if (processIsRunning(&pid)) {
        statusLabel->setText("Запущена");
        statusLabel->setStyleSheet("color: #16803c; font-weight: bold;");
        pidLabel->setText(QString::number(pid));
    } else {
        statusLabel->setText("Остановлена");
        statusLabel->setStyleSheet("color: #b42318; font-weight: bold;");
        pidLabel->setText("—");
    }
}

void MainWindow::startZapret()
{
    if (!validateSettings())
        return;
    saveSettings();

    if (processIsRunning()) {
        QMessageBox::information(this, "Уже запущено", "dvtws2 уже работает.");
        refreshStatus();
        return;
    }

    const QString iface = interfaceEdit->text().trimmed();
    auto ifcheck = runCommand("/sbin/ifconfig", {iface});
    if (!ifcheck.ok) {
        QMessageBox::warning(this, "Интерфейс не найден",
                             "Не удалось найти интерфейс " + iface + ".");
        return;
    }
    if (!ensureKernelModules())
        return;

    const QString outRule = outRuleEdit->text().trimmed();
    const QString inRule = inRuleEdit->text().trimmed();
    if (ruleNumberExists(outRule) || ruleNumberExists(inRule)) {
        QMessageBox::warning(this, "Конфликт ipfw",
            "Одно из выбранных номеров правил уже используется.\n"
            "Измените номера или освободите их вручную. Существующие правила не изменены.");
        return;
    }

    QDir().mkpath("/var/db/zapret2-manager");
    QFile hostFile(hostlistFile());
    if (!hostFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось записать hostlist: " + hostFile.errorString());
        return;
    }
    hostFile.write(hostlistEntries().join('\n').toUtf8());
    hostFile.write("\n");
    hostFile.close();

    const QString port = portEdit->text().trimmed();
    auto addOut = runCommand("/sbin/ipfw", {"add", outRule, "divert", port, "tcp",
        "from", "any", "to", "any", "80,443", "out", "not", "diverted", "xmit", iface});
    if (!addOut.ok) {
        QMessageBox::critical(this, "ipfw", "Не удалось добавить исходящее правило:\n" + addOut.output);
        return;
    }
    auto addIn = runCommand("/sbin/ipfw", {"add", inRule, "divert", port, "tcp",
        "from", "any", "80,443", "to", "any", "tcpflags", "syn,ack",
        "in", "not", "diverted", "recv", iface});
    if (!addIn.ok) {
        runCommand("/sbin/ipfw", {"delete", outRule});
        QMessageBox::critical(this, "ipfw", "Не удалось добавить входящее правило:\n" + addIn.output);
        return;
    }

    QStringList args = {
        "--daemon",
        "--debug=@/var/log/zapret2-manager-dvtws2.log",
        "--port=" + port,
        "--pidfile=" + pidFile(),
        "--lua-init=@" + luaDirEdit->text().trimmed() + "/zapret-lib.lua",
        "--lua-init=@" + luaDirEdit->text().trimmed() + "/zapret-auto.lua",
        "--lua-init=@" + luaDirEdit->text().trimmed() + "/zapret-antidpi.lua",
        "--lua-init=@" + luaDirEdit->text().trimmed() + "/zapret-obfs.lua",
        "--lua-init=@" + luaDirEdit->text().trimmed() + "/zapret-pcap.lua",
        "--hostlist=" + hostlistFile(),
        "--payload=" + payloadEdit->text().trimmed(),
        "--lua-desync=" + desync1Edit->text().trimmed(),
        "--lua-desync=" + desync2Edit->text().trimmed()
    };

    qint64 childPid = 0;
    const bool launched = QProcess::startDetached(dvtwsEdit->text().trimmed(), args,
                                                   zapretDirEdit->text().trimmed(), &childPid);
    if (!launched) {
        runCommand("/sbin/ipfw", {"delete", inRule});
        runCommand("/sbin/ipfw", {"delete", outRule});
        QMessageBox::critical(this, "Ошибка запуска", "Не удалось запустить dvtws2.");
        return;
    }

    QThread::msleep(900);
    if (!processIsRunning()) {
        runCommand("/sbin/ipfw", {"delete", inRule});
        runCommand("/sbin/ipfw", {"delete", outRule});
        QMessageBox::critical(this, "Ошибка запуска",
            "dvtws2 не создал PID-файл или завершился.\n"
            "Проверьте путь к бинарному файлу и Lua-файлам.");
        appendLog("dvtws2 не запустился; добавленные правила удалены.");
        refreshStatus();
        return;
    }

    appendLog("zapret2 запущен. PID " + QString::number(childPid));
    appendLog("Hostlist: " + hostlistFile());
    appendLog("Стратегия: " + desync1Edit->text() + " + " + payloadEdit->text()
              + " + " + desync2Edit->text());
    refreshStatus();
}

bool MainWindow::removeManagedRule(const QString &number, bool outbound)
{
    auto list = runCommand("/sbin/ipfw", {"list"});
    if (!list.ok)
        return false;

    bool found = false;
    const QString iface = interfaceEdit->text().trimmed();
    const QString port = portEdit->text().trimmed();
    for (const QString &line : list.output.split('\n')) {
        if (!line.trimmed().startsWith(number + " "))
            continue;
        const bool matches = line.contains("divert " + port)
            && (outbound ? line.contains("xmit " + iface) : line.contains("recv " + iface));
        if (!matches) {
            appendLog("Правило " + number + " не похоже на правило Zapret2 Manager; не удаляю его.");
            return false;
        }
        found = true;
        break;
    }
    if (!found)
        return true;

    auto del = runCommand("/sbin/ipfw", {"delete", number});
    if (!del.ok) {
        appendLog("Не удалось удалить правило " + number + ": " + del.output);
        return false;
    }
    appendLog("Удалено правило ipfw " + number);
    return true;
}

void MainWindow::stopZapret()
{
    qint64 pid = 0;
    if (processIsRunning(&pid)) {
        auto term = runCommand("/bin/kill", {"-TERM", QString::number(pid)});
        if (!term.ok)
            appendLog("kill: " + term.output);
        for (int i = 0; i < 20; ++i) {
            QThread::msleep(100);
            if (!processIsRunning())
                break;
        }
        if (processIsRunning()) {
            QMessageBox::warning(this, "Не остановлен",
                                 "dvtws2 не завершился после SIGTERM. Правила ipfw оставлены.");
            refreshStatus();
            return;
        }
        QFile::remove(pidFile());
        appendLog("dvtws2 остановлен.");
    } else {
        QFile::remove(pidFile());
        appendLog("Работающий процесс dvtws2 не найден.");
    }

    const bool inRemoved = removeManagedRule(inRuleEdit->text().trimmed(), false);
    const bool outRemoved = removeManagedRule(outRuleEdit->text().trimmed(), true);
    if (!inRemoved || !outRemoved)
        appendLog("Проверьте оставшиеся правила ipfw вручную.");
    refreshStatus();
}

void MainWindow::restartZapret()
{
    stopZapret();
    if (!processIsRunning())
        startZapret();
}

void MainWindow::testDomain()
{
    const QString domain = testDomainEdit->text().trimmed();
    if (domain.isEmpty() || domain.contains('/') || domain.contains(' ')) {
        QMessageBox::warning(this, "Домен", "Введите доменное имя, например chatgpt.com.");
        return;
    }
    appendLog("Проверка HTTPS: " + domain);
    auto result = runCommand("/usr/local/bin/curl",
        {"-4", "-sS", "--noproxy", "*", "-D", "-", "-o", "/dev/null",
         "--connect-timeout", "8", "--max-time", "20", "https://" + domain + "/"}, 23000);
    appendLog(result.output.isEmpty() ? "curl завершился без вывода." : result.output);
    if (!result.ok)
        appendLog("curl завершился с кодом " + QString::number(result.exitCode));
}
