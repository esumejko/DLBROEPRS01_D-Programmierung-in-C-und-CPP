#include "datalogger.h"
#include <QStandardPaths>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QCoreApplication>
#include <QDir>
#include <QDebug>

DataLogger::DataLogger(QObject *parent)
    : QObject{parent}
{
    //Standard: neben der .exe
    QString directory = QCoreApplication::applicationDirPath();

    //Fallback: Benutzerordner
    //if (!QFileInfo(directory).isWritable())
    QFile testFile(QDir(directory).filePath("ArduinoTaschenrechner.log"));
    if (!testFile.open(QIODevice::WriteOnly | QIODevice::Append))
    {
        directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(directory);
    }

    logFilePath = QDir(directory).filePath("ArduinoTaschenrechner.log");

    appendLog("##########Anwendung gestartet##########");

    qInfo() << "Logdatei gespeichert unter: " << logFilePath;

}

QString DataLogger::getLogFilePath() const
{
    return logFilePath;
}

void DataLogger::appendLog(const QString &message)
{
    QFile file(logFilePath);

    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        qWarning() << "Logdatei konnte nicht geöffnet werden: " << file.errorString();

        return;
    }

    QTextStream stream(&file);

    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd_hh:mm:ss");

    stream << "[" << timestamp << "] " << message << '\n';

    stream.flush();

    file.close();
}

DataLogger::~DataLogger()
{
    appendLog("##########Anwendung geschlossen##########");
}