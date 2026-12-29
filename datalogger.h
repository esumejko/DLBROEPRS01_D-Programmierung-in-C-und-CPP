#ifndef DATALOGGER_H
#define DATALOGGER_H

#include <QObject>
#include <QString>

class DataLogger : public QObject
{
    Q_OBJECT

public:
    explicit DataLogger(QObject *parent = nullptr);

    ~DataLogger();

    QString getLogFilePath() const;

public slots:
    void appendLog(const QString &message);

private:
    QString logFilePath;
};

#endif // DATALOGGER_H
