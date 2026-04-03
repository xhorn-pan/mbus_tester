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
  m_timeoutRetries = 0;
  m_ifTimeoutMs = interFrameMs(baudRate);
  m_ifTimer->setInterval(m_ifTimeoutMs);
  return true;
}

void ModbusSerial::close() {
  m_ifTimer->stop();
  if (m_port->isOpen())
    m_port->close();
  m_rxBuf.clear();
  m_timeoutRetries = 0;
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
// Expected frame length from header bytes (returns 0 = unknown/need more data)
// ---------------------------------------------------------------------------

int ModbusSerial::expectedFrameLen(const QByteArray &buf) {
  // Need at least addr + FC to predict
  if (buf.size() < 2) return 0;

  quint8 fc = static_cast<quint8>(buf[1]);

  // Request frames (master → slave): fixed structure
  switch (fc) {
  case 1: case 2: case 3: case 4: // Read Coils/Discrete/Holding/Input
  case 5: case 6:                 // Write Single Coil/Register
    return 8; // addr(1) + fc(1) + reg(2) + qty|val(2) + crc(2)

  case 15: case 16: // Write Multiple Coils/Registers
    if (buf.size() >= 7) {
      quint8 byteCount = static_cast<quint8>(buf[6]);
      return 7 + byteCount + 2; // header(7) + data + crc(2)
    }
    return 0; // need more data

  default:
    break;
  }

  // Response frames with byte-count at position [2]
  if (fc <= 4 || (fc >= 0x80)) {
    if (buf.size() >= 3) {
      quint8 byteCount = static_cast<quint8>(buf[2]);
      return 3 + byteCount + 2; // addr(1) + fc(1) + count(1) + data + crc(2)
    }
    return 0;
  }

  return 0; // can't predict
}

// ---------------------------------------------------------------------------
// Private slots
// ---------------------------------------------------------------------------

void ModbusSerial::onReadyRead() {
  m_rxBuf.append(m_port->readAll());
  m_timeoutRetries = 0; // fresh data arrived, reset retry counter
  
  // Try to extract any complete frames immediately (lowers latency)
  processBuffer();
  
  // Restart the inter-frame timer
  m_ifTimer->start(m_ifTimeoutMs);
}

void ModbusSerial::onInterFrameTimeout() {
  // Try one last extraction in case a frame was completed
  processBuffer();

  if (m_rxBuf.isEmpty())
    return;

  // If we have a partial buffer that looks like it could become a valid frame,
  // give it more time before discarding. USB-serial adapters can inject
  // significant gaps (10-50ms) within a single Modbus frame.
  int expected = expectedFrameLen(m_rxBuf);
  bool looksIncomplete = (expected > 0 && m_rxBuf.size() < expected)
                       || (expected == 0 && m_rxBuf.size() < 4);

  if (looksIncomplete && m_timeoutRetries < kMaxTimeoutRetries) {
    ++m_timeoutRetries;
    m_ifTimer->start(m_ifTimeoutMs); // wait one more interval
    return;
  }

  // Truly stale data — report and discard
  emit frameError(
      tr("CRC error (unrecognized data): %1").arg(QString::fromLatin1(m_rxBuf.toHex(' '))));
  m_rxBuf.clear();
  m_timeoutRetries = 0;
}

void ModbusSerial::processBuffer() {
  // Scan for valid Modbus RTU frames in the buffer
  while (m_rxBuf.size() >= 4) {
    bool found = false;

    // Try expected-length match first (fast path)
    int expected = expectedFrameLen(m_rxBuf);
    if (expected > 0 && m_rxBuf.size() >= expected) {
      if (checkCrc(m_rxBuf.left(expected))) {
        QByteArray frame = m_rxBuf.left(expected);
        m_rxBuf.remove(0, expected);
        emit frameReceived(frame);
        continue; // check for more
      }
    }

    // Fallback: brute-force scan for any offset + length with valid CRC
    for (int i = 0; i <= m_rxBuf.size() - 4; ++i) {
      quint8 fc = static_cast<quint8>(m_rxBuf[i + 1]);
      
      // Filter obviously invalid FC (Modbus FC 1-127, plus exception 0x80+)
      if (fc == 0) continue;

      int maxLen = qMin(m_rxBuf.size() - i, 260);
      for (int len = 4; len <= maxLen; ++len) {
        if (checkCrc(m_rxBuf.mid(i, len))) {
          QByteArray frame = m_rxBuf.mid(i, len);
          m_rxBuf.remove(0, i + len); // consume everything up to end of frame
          emit frameReceived(frame);
          found = true;
          break;
        }
      }
      if (found) break; 
    }

    if (!found) break; // no (more) complete frames in current buffer
  }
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

  // Minimum 2 ms base, plus 35 ms padding for robustness with USB adapters.
  return qMax(ms, 2) + 35;
}
