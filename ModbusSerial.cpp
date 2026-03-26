#include "ModbusSerial.h"
#include <QDebug>
#include <QSerialPortInfo>

ModbusSerial::ModbusSerial(QObject *parent)
    : QObject(parent), m_port(new QSerialPort(this)),
      m_ifTimer(new QTimer(this)) {
  m_ifTimer->setSingleShot(true);

  connect(m_port, &QSerialPort::readyRead, this, &ModbusSerial::onReadyRead);
  connect(m_port, &QSerialPort::errorOccurred, this,
          &ModbusSerial::onSerialError);
  connect(m_ifTimer, &QTimer::timeout, this,
          &ModbusSerial::onInterFrameTimeout);
}

ModbusSerial::~ModbusSerial() { close(); }

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

bool ModbusSerial::open(const QString &portName, int baudRate) {
  if (m_port->isOpen())
    m_port->close();

  m_port->setPortName(portName);
  m_port->setBaudRate(baudRate);
  m_port->setDataBits(QSerialPort::Data8);
  m_port->setParity(QSerialPort::NoParity);
  m_port->setStopBits(QSerialPort::OneStop);
  m_port->setFlowControl(QSerialPort::NoFlowControl);

  if (!m_port->open(QIODevice::ReadWrite)) {
    emit portError(
        tr("Cannot open %1: %2").arg(portName, m_port->errorString()));
    return false;
  }

  m_rxBuf.clear();
  m_ifTimer->setInterval(interFrameMs(baudRate));
  return true;
}

void ModbusSerial::close() {
  m_ifTimer->stop();
  if (m_port->isOpen())
    m_port->close();
  m_rxBuf.clear();
}

bool ModbusSerial::isOpen() const { return m_port->isOpen(); }

void ModbusSerial::sendFrame(const QByteArray &frame) {
  if (!m_port->isOpen())
    return;

  QByteArray adu = frame;
  quint16 crc = crc16(frame);
  adu.append(static_cast<char>(crc & 0xFF));
  adu.append(static_cast<char>((crc >> 8) & 0xFF));

  m_port->write(adu);
  emit frameSent(adu);
}

QStringList ModbusSerial::availablePorts() {
  QStringList names;
  for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
    names << info.portName(); // e.g. "ttyUSB0"
  }
  return names;
}

// ---------------------------------------------------------------------------
// CRC-16/ARC (polynomial 0xA001, init 0xFFFF)  — standard Modbus RTU CRC
// ---------------------------------------------------------------------------

quint16 ModbusSerial::crc16(const QByteArray &data) {
  quint16 crc = 0xFFFF;
  for (int i = 0; i < data.size(); ++i) {
    crc ^= static_cast<quint8>(data.at(i));
    for (int j = 0; j < 8; ++j) {
      if (crc & 0x0001)
        crc = (crc >> 1) ^ 0xA001;
      else
        crc >>= 1;
    }
  }
  return crc;
}

bool ModbusSerial::checkCrc(const QByteArray &frame) {
  if (frame.size() < 4) // min Modbus RTU frame: addr + fc + 2 CRC
    return false;

  const QByteArray payload = frame.left(frame.size() - 2);
  quint16 expected = crc16(payload);
  quint16 received = static_cast<quint8>(frame[frame.size() - 2]) |
                     (static_cast<quint8>(frame[frame.size() - 1]) << 8);
  return expected == received;
}

// ---------------------------------------------------------------------------
// Private slots
// ---------------------------------------------------------------------------

void ModbusSerial::onReadyRead() {
  m_rxBuf.append(m_port->readAll());
  // Restart the inter-frame timer on every byte received
  m_ifTimer->start();
}

void ModbusSerial::onInterFrameTimeout() {
  // No more bytes arrived within the inter-frame gap — the frame is complete
  if (m_rxBuf.isEmpty())
    return;

  QByteArray frame = m_rxBuf;
  m_rxBuf.clear();

  if (!checkCrc(frame)) {
    emit frameError(
        tr("CRC error: %1").arg(QString::fromLatin1(frame.toHex(' '))));
    return;
  }

  emit frameReceived(frame);
}

void ModbusSerial::onSerialError(QSerialPort::SerialPortError error) {
  if (error != QSerialPort::NoError) {
    emit portError(
        tr("Serial error %1: %2").arg(error).arg(m_port->errorString()));
  }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

int ModbusSerial::interFrameMs(int baud) const {
  // 3.5 chars × 11 bits/char × 1000 ms/s ÷ baud
  int ms = (3500 * 11) / baud;

  // Minimum 2 ms base, plus 10 ms padding.
  // Why 10ms? It's the "sweet spot" for USB-to-serial adapters on Linux.
  // 35ms was too long and allowed separate frames to merge into one.
  return qMax(ms, 2) + 20;
}
