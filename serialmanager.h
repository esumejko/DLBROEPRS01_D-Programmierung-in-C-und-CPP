#ifndef SERIALMANAGER_H
#define SERIALMANAGER_H

#include <QObject>
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QStringList>
#include <QTimer>
#include <QFutureWatcher>
#include <QList>

struct PortEntry
{
    QString portName;
    QString description;
    QString manufacturer;
    quint16 vendorId = 0;
    quint16 productId = 0;

    bool isArduino() const {return vendorId == 0x2341 || vendorId == 0x2A03;}

    QString displayName() const
    {
        QString text = portName;

        if (!description.isEmpty())
            text += " - " + description;
        if (isArduino() && !description.contains("Arduino", Qt::CaseInsensitive))
            text += " [Arduino]";
        return text;
    }
};

class SerialManager : public QObject
{
    Q_OBJECT

public:
    enum class ConnectionState { Disconnected, Connecting, Ready, Busy, Resyncing};

    Q_ENUM(ConnectionState)

    explicit SerialManager(QObject *parent = nullptr);

    bool isOpen();

    ConnectionState state() const {return m_state;}

public slots:
    void refreshPorts();
    void connectToPort(const QString &portName);
    void disconnectPort();
    void sendCalculation(const QString &calc);
    void cancelCalculation();

signals:
    void stateChanged(SerialManager::ConnectionState state);
    void portsUpdated(const QList<PortEntry> &ports);
    void arduinoConnected();
    void disconnected();
    void resultReceived(const QString &result);
    void calculationError(const QString &errorCode);
    void errorOccurred(const QString &message);
    void logMessage(const QString &message);

private slots:
    void onReadyRead();
    void onSerialError(QSerialPort::SerialPortError error);
    void onTimeout();

private:
    static constexpr int ResponseTimeoutMs = 3000;

    void setState(ConnectionState state);
    void sendLine(const QString &line);
    void handleLine(const QString &line);
    void startResync(const QString &reason);

    static constexpr qint32 BaudRate = 9600;
    static constexpr int PingIntervalMs = 500;
    static constexpr int HandshakeTimeoutMs = 10000;
    static constexpr int ResyncTimeoutMs = 2000;
    static constexpr int MaxBufferSize = 1024;

    QSerialPort m_port;
    QByteArray m_buffer;
    QTimer m_timeoutTimer;
    QTimer m_pingTimer;
    QFutureWatcher<QList<PortEntry>> m_portWatcher;

    ConnectionState m_state = ConnectionState::Disconnected;
};

#endif // SERIALMANAGER_H
