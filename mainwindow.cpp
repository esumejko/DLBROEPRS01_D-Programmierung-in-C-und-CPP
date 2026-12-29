#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QStatusBar>
#include <QDateTime>
#include <QHash>
#include <QLineEdit>

namespace {QString describeError(const QString &code)
{
    static const QHash<QString, QString> texts =
    {
        {"EMPTY_INPUT", "Keine Eingabe"},
        {"INVALID_CHARACTER", "Ungültiges Zeichen in der Rechnung"},
        {"INVALID_NUMBER", "Ungültige Zahl"},
        {"MISSING_OPERATOR", "Operator fehlt"},
        {"INVALID_OPERATOR", "Ungültiger Operator ( erlaubt: + - * / )"},
        {"MISSING_OPERAND", "Zweite Zahl fehlt"},
        {"MULTIPLE_OPERATORS", "Nur eine Rechenoperation erlaubt"},
        {"DIVISION_BY_ZERO", "Division durch Null ist nicht erlaubt"},
        {"RESULT_OUT_OF_RANGE", "Ergebnis außerhalb des darstellbaren Bereichs"},
        {"MESSAGE_TOO_LONG", "Eingabe zu lang"},
        {"RECEIVE", "Empfangsfehler auf dem Arduino"},
        {"TIMEOUT", "Keine Antwort vom Arduino"},
        {"RESERVED_WORD", "Das ist ein Steuerbefehl, keine Rechnung"},
        {"INVALID_ARGUMENT", "Interner Fehler auf dem Arduino (ungültiges Argument)"},
        {"INVALID_BUFFER", "Interner Fehler auf dem Arduino (Puffer)"},
        {"PARSER", "Unbekannter Fehler beim Zerlegen der Rechnung"},
        {"CALCULATION", "Unbekannter Fehler beim Rechnen"}
    };
    return texts.value(code, "Interner Fehler (" + code + ")");
}}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    dataLogger = new DataLogger(this);

    serialManager = new SerialManager(this);

    //UI MainWindow
    connect(ui->buttonRefresh, &QPushButton::clicked, this, &MainWindow::refreshComPort);
    connect(ui->buttonConnect, &QPushButton::clicked, this, &MainWindow::connectPort);
    connect(ui->buttonSend, &QPushButton::clicked, this, &MainWindow::sendCalculation);
    connect(ui->inputCalculation, &QLineEdit::returnPressed, this, &MainWindow::sendCalculation);
    connect(ui->buttonClear, &QPushButton::clicked, this, &MainWindow::clearInput);

    //UI Serial Manager
    ui->comboBoxPortCOM->setInsertPolicy(QComboBox::NoInsert);
    ui->comboBoxPortCOM->setCompleter(nullptr);
    ui->comboBoxPortCOM->lineEdit()->setPlaceholderText("COM-Port auswählen oder eingeben");

    connect(serialManager, &SerialManager::portsUpdated, this, [this](const QList<PortEntry> &ports)
    {
        const QString previous = ui->comboBoxPortCOM->currentData().toString();
        ui->comboBoxPortCOM->clear();

        int arduinoIndex = -1;
        for (const PortEntry &port : ports)
        {
            ui->comboBoxPortCOM->addItem(port.displayName(), port.portName);

            if (arduinoIndex < 0 && port.isArduino())
                arduinoIndex = ui->comboBoxPortCOM->count() - 1;
        }
        int index = ui->comboBoxPortCOM->findData(previous);

        if (index < 0)
            index = arduinoIndex;

        ui->comboBoxPortCOM->setCurrentIndex(index);

        if (index >= 0 && index == arduinoIndex)
            logAndShow("Arduino erkannt: " + ports.at(index).portName);
        else if (ports.isEmpty())
            logAndShow("Keine COM-Ports gefunden");
    });

    connect(serialManager, &SerialManager::stateChanged, this, &MainWindow::updateUI);

    connect(serialManager, &SerialManager::arduinoConnected, this, [this]()
    {
        logAndShow("Arduino verbunden");
        pendingCalculation.clear();
    });

    connect(serialManager, &SerialManager::disconnected, this, [this]()
    {
        logAndShow("Verbindung getrennt");
        pendingCalculation.clear();
    });

    connect(serialManager, &SerialManager::errorOccurred, this, [this](const QString &msg)
    {
        logAndShow("Fehler: " + msg);
        pendingCalculation.clear();
    });

    connect(serialManager, &SerialManager::resultReceived, this, [this](const QString &result)
    {
        logAndShow("= " + result);
        pendingCalculation.clear();
    });

    connect(serialManager, &SerialManager::calculationError, this, [this](const QString &code)
    {
        logAndShow("Fehler: " + describeError(code));
        pendingCalculation.clear();
    });

    //Serial Manager und Logger
    connect(serialManager, &SerialManager::logMessage, dataLogger, [this](const QString &message)
    {
        dataLogger->appendLog("[Serial] " + message);
    });

    refreshComPort();

    updateUI(serialManager->state());

}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::updateUI(SerialManager::ConnectionState state)
{
    using State = SerialManager::ConnectionState;

    const bool disconnected = state == State::Disconnected;
    const bool ready = state == State::Ready;
    const bool busy = state == State::Busy;

    ui->comboBoxPortCOM->setEnabled(disconnected);
    ui->buttonRefresh->setEnabled(disconnected);
    ui->buttonConnect->setText(disconnected ? "Verbinden" : "Trennen");

    ui->inputCalculation->setEnabled(ready || busy);
    ui->buttonSend->setEnabled(ready);
    ui->buttonClear->setEnabled(ready || busy);

    if (ready)
        ui->inputCalculation->setFocus();
}

void MainWindow::appendToOutput(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    //ui->textBrowser->append("[" + timestamp + "] " + message);
    ui->textBrowser->append("<span>[" + timestamp + "]" + message.toHtmlEscaped() + "</span>");
}

void MainWindow::logAndShow(const QString &message)
{
    appendToOutput(message);
    dataLogger->appendLog(message);
}

void MainWindow::refreshComPort()
{
    logAndShow("Port-Suche gestartet...");
    serialManager->refreshPorts();

}

void MainWindow::connectPort()
{
    if (serialManager->state() != SerialManager::ConnectionState::Disconnected)
    {
        serialManager->disconnectPort();
        return;
    }

    const QString portName = selectedPortName();

    if (portName.isEmpty())
    {
        statusBar()->showMessage("Bitte zuerst einen COM-Port auswählen oder eingeben", 3000);
        return;
    }

    logAndShow("Verbinde mit " + portName + " ...");
    serialManager->connectToPort(portName);
}

QString MainWindow::selectedPortName() const
{
    const QString text = ui->comboBoxPortCOM->currentText().trimmed();
    const int index = ui->comboBoxPortCOM->findText(text);

    if (index >= 0)
        return ui->comboBoxPortCOM->itemData(index).toString();

    return text;
}

void MainWindow::sendCalculation()
{
    //Input über Serial Manager an Arduino senden
    if (serialManager->state() != SerialManager::ConnectionState::Ready)
        return;

    //const QString calculation = ui->inputCalculation->text().trimmed();
    const QString calculation = ui->inputCalculation->text().simplified();

    if (calculation.isEmpty())
        return;

    pendingCalculation = calculation;
    ui->inputCalculation->clear();
    logAndShow("-> " + calculation);
    serialManager->sendCalculation(calculation);
}

void MainWindow::clearInput()
{
    if (serialManager->state() == SerialManager::ConnectionState::Busy)
    {
        logAndShow("Rechnung abgebrochen: " + pendingCalculation);
        pendingCalculation.clear();
        serialManager->cancelCalculation();
        return;
    }

    ui->inputCalculation->clear();
}