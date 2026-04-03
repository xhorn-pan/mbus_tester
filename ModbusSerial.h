#pragma once
#include <QObject>
#include <QSerialPort>
#include <QTimer>
#include <QByteArray>
#include <QStringList>

// ModbusSerial: thin QSerialPort wrapper that handles RTU framing.
// Uses an intelligent scanning buffer to extract valid Modbus frames from bursts.
// Replaces the strict dependence on inter-frame silence for concatenated packets.
// Validates CRC-16/ARC before emitting frameReceived().
// Appends CRC-16/ARC before writing on sendFrame().
class ModbusSerial : public QObject
{
    Q_OBJECT
public:
    explicit ModbusSerial(QObject *parent = nullptr);
    ~ModbusSerial() override;

    bool open(const QString &portName, int baudRate);
    void close();
    bool isOpen() const;

    // Sends a PDU (without CRC); CRC is appended internally.
    void sendFrame(const QByteArray &frame);

    // Returns list of available serial ports on the system.
    static QStringList availablePorts();

    // CRC helpers (public for unit-testing convenience)
    static quint16 crc16(const QByteArray &data);
    static bool    checkCrc(const QByteArray &frame); // last 2 bytes are CRC

signals:
    void frameReceived(const QByteArray &frame); // full ADU incl. CRC, CRC already validated
    void frameSent(const QByteArray &frame);     // full ADU incl. CRC
    void frameError(const QString &error);
    void portError(const QString &error);

private slots:
    void onReadyRead();
    void onInterFrameTimeout();
    void onSerialError(QSerialPort::SerialPortError error);

private:
    void processBuffer();
    static int expectedFrameLen(const QByteArray &buf);

    QSerialPort *m_port      = nullptr;
    QTimer      *m_ifTimer   = nullptr; // inter-frame gap timer
    QByteArray   m_rxBuf;               // accumulation buffer
    int          m_ifTimeoutMs = 37;    // cached inter-frame interval
    int          m_timeoutRetries = 0;  // how many extra waits we've given

    static constexpr int kMaxTimeoutRetries = 5; // max extra waits before discarding

    // Recalculate the inter-frame gap (3.5 chars) in ms given the baud rate.
    int interFrameMs(int baud) const;
};
