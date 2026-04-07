#pragma once
#include <QObject>
#include <QModbusRtuSerialServer>
#include <QModbusRequest>
#include <QModbusResponse>
#include <QSerialPort>
#include <QByteArray>
#include <QStringList>

// ModbusSerial: Wrapper around QModbusRtuSerialServer.
// This version uses the official Qt SerialBus library instead of manual framing.
class ModbusSerial : public QObject
{
    Q_OBJECT
public:
    explicit ModbusSerial(QObject *parent = nullptr);
    ~ModbusSerial() override;

    bool open(const QString &portName, int baudRate);
    void close();
    bool isOpen() const;

    // Sends a response. In Qt Modbus, we usually respond to a request.
    // For this tester, we might need to send raw PDUs or Responses.
    void sendResponse(const QModbusResponse &response);

    // Legacy support for the state machine (will be updated)
    void sendFrame(const QByteArray &data);

    // Returns list of available serial ports on the system.
    static QStringList availablePorts();

    // The current server address (Slave ID)
    int serverAddress() const;
    void setServerAddress(int addr);

signals:
    // Emitted when a valid Modbus request is received by the library
    void requestReceived(const QModbusRequest &request);
    
    // Legacy signals for the log (maintained for now)
    void frameReceived(const QByteArray &frame); 
    void frameSent(const QByteArray &frame);
    
    void errorOccurred(const QString &error);
    void portError(const QString &error);

private slots:
    void onStateChanged(QModbusDevice::State state);
    void onErrorOccurred(QModbusDevice::Error error);
    void onDataWritten(QModbusDataUnit::RegisterType table, int address, int size);

private:
    QModbusRtuSerialServer *m_server = nullptr;
};
