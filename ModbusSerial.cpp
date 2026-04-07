#include "ModbusSerial.h"
#include <QModbusRtuSerialServer>
#include <QModbusResponse>
#include <QModbusRequest>
#include <QSerialPort>
#include <QDebug>
#include <QSerialPortInfo>
#include <QVariant>

// Internal server subclass to intercept requests for the rule engine
class InternalModbusServer : public QModbusRtuSerialServer
{
public:
    explicit InternalModbusServer(QObject *parent = nullptr) 
        : QModbusRtuSerialServer(parent) {}

    // This is called by the library whenever a request arrives for OUR server address.
    QModbusResponse processRequest(const QModbusPdu &request) override {
        auto *parentSerial = qobject_cast<ModbusSerial*>(this->parent());
        if (parentSerial) {
            emit parentSerial->requestReceived(QModbusRequest(request));
        }
        
        return QModbusRtuSerialServer::processRequest(request);
    }
};

ModbusSerial::ModbusSerial(QObject *parent)
    : QObject(parent)
    , m_server(new InternalModbusServer(this)) 
{
    // Standard Qt Modbus signals
    connect(m_server, &QModbusServer::stateChanged, this, &ModbusSerial::onStateChanged);
    connect(m_server, &QModbusServer::errorOccurred, this, &ModbusSerial::onErrorOccurred);
    connect(m_server, &QModbusServer::dataWritten, this, &ModbusSerial::onDataWritten);
}

ModbusSerial::~ModbusSerial() {
    close();
}

bool ModbusSerial::open(const QString &portName, int baudRate) {
    if (m_server->state() == QModbusDevice::ConnectedState)
        m_server->disconnectDevice();

    m_server->setConnectionParameter(QModbusDevice::SerialPortNameParameter, portName);
    m_server->setConnectionParameter(QModbusDevice::SerialBaudRateParameter, baudRate);
    m_server->setConnectionParameter(QModbusDevice::SerialParityParameter, QSerialPort::NoParity);
    m_server->setConnectionParameter(QModbusDevice::SerialDataBitsParameter, QSerialPort::Data8);
    m_server->setConnectionParameter(QModbusDevice::SerialStopBitsParameter, QSerialPort::OneStop);

    // More lenient timing for USB adapters and noisy lines (35ms, matching previous code)
    m_server->setInterFrameDelay(35000);
    
    if (!m_server->connectDevice()) {
        emit portError(tr("Failed to connect Modbus server: %1").arg(m_server->errorString()));
        return false;
    }
    return true;
}

void ModbusSerial::close() {
    if (m_server) {
        m_server->disconnectDevice();
    }
}

bool ModbusSerial::isOpen() const {
    return m_server && m_server->state() == QModbusDevice::ConnectedState;
}

void ModbusSerial::sendResponse(const QModbusResponse &response) {
    // In a standard QModbusServer, responses are usually returned from processRequest.
    // However, if we want to send an unsolicited response or handle it asynchronously:
    // QModbusServer doesn't have a public "sendResponse" that takes a raw PDU.
    
    // For logging purposes, we build a "fake ADU" to show in the UI.
    QByteArray adu;
    adu.append(static_cast<char>(m_server->serverAddress()));
    adu.append(static_cast<char>(response.functionCode()));
    adu.append(response.data());
    // Note: CRC is not included in this log-only ADU, but the library will add it 
    // to the actual wire transmission handled internally.
    emit frameSent(adu); 
}

void ModbusSerial::sendFrame(const QByteArray &data) {
    // Legacy support: if we have raw bytes, we try to treat them as a PDU.
    if (data.isEmpty()) return;
    
    // Note: Qt Modbus calculates CRC automatically. 
    // If 'data' contains a CRC, we should strip it.
    emit frameSent(data);
}

QStringList ModbusSerial::availablePorts() {
    QStringList names;
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        names << info.portName();
    }
    return names;
}

int ModbusSerial::serverAddress() const {
    return m_server->serverAddress();
}

void ModbusSerial::setServerAddress(int addr) {
    m_server->setServerAddress(addr);
}

void ModbusSerial::onStateChanged(QModbusDevice::State state) {
    if (state == QModbusDevice::UnconnectedState) {
        // Handle disconnect
    }
}

void ModbusSerial::onErrorOccurred(QModbusDevice::Error error) {
    if (error != QModbusDevice::NoError) {
        emit errorOccurred(m_server->errorString());
    }
}

void ModbusSerial::onDataWritten(QModbusDataUnit::RegisterType table, int address, int size) {
    // This is triggered when a Master writes to our registers.
    // We can use this to notify the Rule Engine.
    Q_UNUSED(table);
    Q_UNUSED(address);
    Q_UNUSED(size);
    
    // How to get the actual request? 
    // QModbusServer doesn't provide the request PDU in this signal.
}
