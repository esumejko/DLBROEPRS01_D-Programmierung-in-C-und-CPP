#include "serialmanager.h"
#include "protocol.h"
#include <QtConcurrent/QtConcurrent>

SerialManager::SerialManager(QObject *parent)
    : QObject{parent}
{
    m_timeoutTimer.setSingleShot(true);
    m_pingTimer.setInterval(PingIntervalMs);

    connect(&m_port, &QSerialPort::readyRead, this, &SerialManager::onReadyRead);
    connect(&m_port, &QSerialPort::errorOccurred, this, &SerialManager::onSerialError);
    connect(&m_timeoutTimer, &QTimer::timeout, this, &SerialManager::onTimeout);
    //connect(&m_pingTimer, &QTimer::timeout, this, [this]{ sendLine("PING"); });
    connect(&m_pingTimer, &QTimer::timeout, this, [this]{sendLine(Protocol::Ping);});
    connect(&m_portWatcher, &QFutureWatcher<QList<PortEntry>>::finished, this, [this]()
    {
        const QList<PortEntry> ports = m_portWatcher.result();
        emit logMessage(QString("COM-Ports aktualisiert: %1 gefunden").arg(ports.size()));
        emit portsUpdated(ports);
    });

    //ConnectionState m_state = ConnectionState::Disconnected;
}

void SerialManager::setState(ConnectionState state)
{
    if (m_state == state)
        return;

    m_state = state;
    emit stateChanged(m_state);
}

void SerialManager::refreshPorts()
{
    if (m_portWatcher.isRunning())
        return;

    m_portWatcher.setFuture(QtConcurrent::run([]()
    {
        QList<PortEntry> entries;
        const auto infos = QSerialPortInfo::availablePorts();
        for (const QSerialPortInfo &info : infos)
        {
            PortEntry entry;
            entry.portName = info.portName();
            entry.description = info.description();
            entry.manufacturer = info.manufacturer();
            if (info.hasVendorIdentifier())
                entry.vendorId = info.vendorIdentifier();
            if (info.hasProductIdentifier())
                entry.productId = info.productIdentifier();
            entries.append(entry);
        }
        return entries;
    }));
}

void SerialManager::connectToPort(const QString &portName)
{
    if (m_state != ConnectionState::Disconnected)
        return;

    m_port.setPortName(portName);
    m_port.setBaudRate(BaudRate);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port.open(QIODevice::ReadWrite))
    {
        emit errorOccurred(QString("Port %1 konnte nicht geöffnet werden: %2").arg(portName, m_port.errorString()));

        return;
    }

    //DTR/RTS setzen, UNO R4 Serial bereit machen, ältere Boards reset
    m_port.setDataTerminalReady(true);
    m_port.setRequestToSend(true);

    m_buffer.clear();
    setState(ConnectionState::Connecting);
    emit logMessage("Port " + portName + " geöffnet, Handshake gestartet");

    sendLine(Protocol::Ping);
    m_pingTimer.start();
    m_timeoutTimer.start(HandshakeTimeoutMs);
}

void SerialManager::disconnectPort()
{
    m_pingTimer.stop();
    m_timeoutTimer.stop();

    const bool wasOpen = m_port.isOpen();
    if (wasOpen)
        m_port.close();

    m_buffer.clear();
    setState(ConnectionState::Disconnected);

    if (wasOpen)
    {
        emit disconnected();
    }
}

void SerialManager::sendLine(const QString &line)
{
    if (m_port.isOpen())
        m_port.write(line.toUtf8() + '\n');
}

void SerialManager::onReadyRead()
{
    m_buffer.append(m_port.readAll());

    int newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0)
    {
        const QString line = QString::fromUtf8(m_buffer.left(newline)).trimmed();
        m_buffer.remove(0, newline + 1);

        if (!line.isEmpty())
            handleLine(line);
    }

    if (m_buffer.size() > MaxBufferSize)
        m_buffer.clear();
}

void SerialManager::handleLine(const QString &line)
{
    const Protocol::Response response = Protocol::parseLine(line);

    if (response.type == Protocol::Response::Type::Pong)
    {
        if (m_state == ConnectionState::Connecting)
        {
            m_pingTimer.stop();
            m_timeoutTimer.stop();
            setState(ConnectionState::Ready);

            emit arduinoConnected();
        }
        else if (m_state == ConnectionState::Resyncing)
        {
            m_pingTimer.stop();
            m_timeoutTimer.stop();
            setState(ConnectionState::Ready);

            emit logMessage("Neu synchronisiert, bereit");
        }
        return;
    }

    if (m_state == ConnectionState::Connecting)
        return;

    emit logMessage("RX: " + line);

    if (response.type == Protocol::Response::Type::Unknown)
    {
        emit logMessage("Unbekannte Nachricht ignoriert");
        return;
    }

    if (m_state == ConnectionState::Resyncing)
    {
        emit logMessage("Veraltete Antwort verworfen");
        return;
    }

    if (m_state != ConnectionState::Busy)
    {
        emit logMessage("Unerwartete Antwort ignoriert");
        return;
    }

    m_timeoutTimer.stop();

    setState(ConnectionState::Ready);

    if (response.type == Protocol::Response::Type::Ok)
        emit resultReceived(response.payload);
    else
        emit calculationError(response.payload);
}

void SerialManager::startResync(const QString &reason)
{
    emit logMessage(reason + ", synchronisiere neu");
    setState(ConnectionState::Resyncing);
    sendLine(Protocol::Ping);
    m_pingTimer.start();
    m_timeoutTimer.start(ResyncTimeoutMs);
}

void SerialManager::onTimeout()
{
    if (m_state == ConnectionState::Connecting)
    {
        emit errorOccurred("Kein Arduino gefunden (keine Antwort auf PING)");
        disconnectPort();
        return;
    }

    if (m_state == ConnectionState::Resyncing)
    {
        emit errorOccurred("Arduino antwortet nicht mehr");
        disconnectPort();
        return;
    }

    //Timeout bei Rechnung
    if (m_state == ConnectionState::Busy)
    {
        emit calculationError(QString(Protocol::ErrorTimeout));

        startResync("Timeout: keine Antwort auf die Rechnung");
    }
}

void SerialManager::onSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::ResourceError)
    {
        emit errorOccurred("Verbindung zum Arduino verloren");
        disconnectPort();
    }
}

void SerialManager::sendCalculation(const QString &calc)
{
    //const QString line = calc.trimmed();
    const QString line = calc.simplified();

    if (m_state != ConnectionState::Ready || line.isEmpty())
        return;

    if (Protocol::isReservedWord(line))
    {
        emit calculationError(QString(Protocol::ErrorreservedWord));
        return;
    }

    setState(ConnectionState::Busy);
    sendLine(line);
    m_timeoutTimer.start(ResponseTimeoutMs);
    emit logMessage("TX: " + line);
}

void SerialManager::cancelCalculation()
{
    if (m_state != ConnectionState::Busy)
        return;

    m_timeoutTimer.stop();

    startResync("Rechnung abgebrochen");
}