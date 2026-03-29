#include "ModbusController.h"
#include "ModbusSerial.h"
#include "ModbusStateMachine.h"
#include "RuleModel.h"
#include <QDateTime>
#include <QDebug>
#include <QGuiApplication>
#include <QClipboard>

ModbusController::ModbusController(QObject *parent)
    : QObject(parent)
    , m_serial(new ModbusSerial(this))
    , m_ruleModel(new RuleModel(this))
    , m_sm(new ModbusStateMachine(m_serial, m_ruleModel, this))
{
    // ── Serial events → log ────────────────────────────────────────────────
    connect(m_serial, &ModbusSerial::frameReceived, this, [this](const QByteArray &f) {
        ++m_rxCount;
        emit rxCountChanged();
        // Machine now processes synchronously; logging is handled in signals below
        m_sm->onFrameReceived(f);
    });

    connect(m_serial, &ModbusSerial::frameSent, this, [this](const QByteArray &f) {
        ++m_txCount;
        emit txCountChanged();
        appendLog(QStringLiteral("TX [%1 bytes]: %2")
                  .arg(f.size())
                  .arg(QString::fromLatin1(f.toHex(u' ').toUpper())));
        QString decode = decodeFrame(f, true);
        if (!decode.isEmpty()) appendLog(QStringLiteral("  ↳ RESP: %1").arg(decode));
        // Manual sends reset repetition filter
        m_lastRxFrame.clear();
        m_repeatCount = 0;
    });

    connect(m_serial, &ModbusSerial::frameError, this, [this](const QString &msg) {
        appendLog(QStringLiteral("ERR: ") + msg);
        m_lastRxFrame.clear();
        m_repeatCount = 0;
    });

    connect(m_serial, &ModbusSerial::portError, this, [this](const QString &msg) {
        appendLog(QStringLiteral("PORT ERR: ") + msg);
        if (m_connected) {
            m_sm->stop();
            m_serial->close();
            m_connected = false;
            emit connectedChanged();
        }
    });

    // ── State machine events → log ─────────────────────────────────────────
    connect(m_sm, &ModbusStateMachine::stateNameChanged, this, [this](const QString &name) {
        m_stateName = name;
        emit stateNameChanged();
    });

    connect(m_sm, &ModbusStateMachine::ruleMatched,
            this, [this](int idx, const QString &desc, const QByteArray &f, int action) {
        if (action == 1 /* Ignore */) {
            if (f == m_lastRxFrame && !m_logLines.isEmpty() && m_logLines.last().contains(u"IGNORED")) {
                m_repeatCount++;
                const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
                m_logLines.last() = QStringLiteral("[%1]   ↳ [IGNORED] %2 (x%3)")
                                    .arg(ts, decodeFrame(f, false)).arg(m_repeatCount);
                emit logLinesChanged();
                return;
            }
            m_lastRxFrame = f;
            m_repeatCount = 1;
            appendLog(QStringLiteral("  ↳ [IGNORED] %1").arg(decodeFrame(f, false)));
            return;
        }

        // Action == Reply (or default)
        m_lastRxFrame = f;
        m_repeatCount = 0;

        appendLog(QStringLiteral("RX [%1 bytes]: %2")
                  .arg(f.size())
                  .arg(QString::fromLatin1(f.toHex(u' ').toUpper())));
        QString reqDec = decodeFrame(f, false);
        if (!reqDec.isEmpty()) appendLog(QStringLiteral("  ↳ REQ: %1").arg(reqDec));

        QString msg = QStringLiteral("  ↳ Rule #%1 matched: %2").arg(idx + 1).arg(desc);
        appendLog(msg);
    });

    connect(m_sm, &ModbusStateMachine::noRuleMatched,
            this, [this](const QByteArray &f) {
        m_lastRxFrame = f;
        m_repeatCount = 0;

        appendLog(QStringLiteral("RX [%1 bytes]: %2")
                  .arg(f.size())
                  .arg(QString::fromLatin1(f.toHex(u' ').toUpper())));
        QString reqDec = decodeFrame(f, false);
        if (!reqDec.isEmpty()) appendLog(QStringLiteral("  ↳ REQ: %1").arg(reqDec));

        QString msg = QStringLiteral("  ↳ No match for: addr=0x%1 fc=0x%2")
                      .arg(static_cast<quint8>(f[0]), 2, 16, QLatin1Char('0'))
                      .arg(static_cast<quint8>(f[1]), 2, 16, QLatin1Char('0'));
        QString decode = decodeFrame(f, false);
        if (!decode.isEmpty()) msg += QStringLiteral(" (%1)").arg(decode);
        appendLog(msg);
    });

    // Initialise port list
    refreshPorts();
}

ModbusController::~ModbusController()
{
    disconnectPort();
}

// ---------------------------------------------------------------------------
// Invokables
// ---------------------------------------------------------------------------

void ModbusController::refreshPorts()
{
    m_portNames = ModbusSerial::availablePorts();
    emit portNamesChanged();
}

void ModbusController::connectPort(const QString &portName, int baudRate)
{
    if (m_connected)
        disconnectPort();

    if (portName.isEmpty()) {
        appendLog(QStringLiteral("ERR: No port selected"));
        return;
    }

    // QSerialPortInfo returns short names like "ttyUSB0"; prepend /dev/ if needed
    QString fullName = portName.startsWith(QLatin1String("/dev/")) ?
                           portName : (QLatin1String("/dev/") + portName);

    if (!m_serial->open(fullName, baudRate)) {
        // error already logged via portError signal
        return;
    }

    m_sm->start();
    m_connected = true;
    m_rxCount   = 0;
    m_txCount   = 0;
    emit connectedChanged();
    emit rxCountChanged();
    emit txCountChanged();
    appendLog(QStringLiteral("Connected to %1 @ %2 baud").arg(fullName).arg(baudRate));
}

void ModbusController::disconnectPort()
{
    if (!m_connected)
        return;
    m_sm->stop();
    m_serial->close();
    m_connected = false;
    emit connectedChanged();
    appendLog(QStringLiteral("Disconnected"));
}

void ModbusController::sendRuleManual(int ruleIdx)
{
    if (!m_connected) return;
    QByteArray frame = m_ruleModel->buildReply(ruleIdx, {});
    if (!frame.isEmpty()) {
        m_serial->sendFrame(frame);
    }
}

void ModbusController::clearLog()
{
    m_logLines.clear();
    emit logLinesChanged();
}

void ModbusController::copyLogToClipboard()
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (clipboard) {
        clipboard->setText(m_logLines.join(u'\n'));
        appendLog(QStringLiteral("INFO: Log copied to clipboard"));
    }
}

void ModbusController::saveRules(const QString &path)
{
    if (m_ruleModel->saveToFile(path))
        appendLog(QStringLiteral("Rules saved to %1").arg(path));
    else
        appendLog(QStringLiteral("ERR: Could not save rules to %1").arg(path));
}

void ModbusController::loadRules(const QString &path)
{
    if (m_ruleModel->loadFromFile(path))
        appendLog(QStringLiteral("Rules loaded from %1").arg(path));
    else
        appendLog(QStringLiteral("ERR: Could not load rules from %1").arg(path));
}

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

void ModbusController::appendLog(const QString &line)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
    m_logLines.append(QStringLiteral("[%1] %2").arg(ts, line));
    if (m_logLines.size() > kMaxLogLines)
        m_logLines.removeFirst();
    emit logLinesChanged();
}

QString ModbusController::decodeFrame(const QByteArray &f, bool isResponse)
{
    if (f.size() < 4) return {};
    const quint8 fc = static_cast<quint8>(f[1]);

    if (!isResponse) { // Decoding a Request
        switch (fc) {
        case 1: case 2: case 3: case 4:
            if (f.size() >= 6) {
                const quint16 reg = (static_cast<quint8>(f[2]) << 8) | static_cast<quint8>(f[3]);
                const quint16 qty = (static_cast<quint8>(f[4]) << 8) | static_cast<quint8>(f[5]);
                return QStringLiteral("Read at 0x%1, count %2").arg(reg, 4, 16, QLatin1Char('0')).arg(qty);
            }
            break;
        case 5: case 6:
            if (f.size() >= 6) {
                const quint16 reg = (static_cast<quint8>(f[2]) << 8) | static_cast<quint8>(f[3]);
                const QByteArray data = f.mid(4, 2);
                return QStringLiteral("Write [%1] to 0x%2").arg(QString::fromLatin1(data.toHex(' '))).arg(reg, 4, 16, QLatin1Char('0'));
            }
            break;
        case 15: case 16:
            if (f.size() >= 7) {
                const quint16 reg = (static_cast<quint8>(f[2]) << 8) | static_cast<quint8>(f[3]);
                const quint16 qty = (static_cast<quint8>(f[4]) << 8) | static_cast<quint8>(f[5]);
                const quint8 bytes = static_cast<quint8>(f[6]);
                const QByteArray data = f.mid(7, bytes);
                return QStringLiteral("Write %1 at 0x%2: [%3]").arg(qty).arg(reg, 4, 16, QLatin1Char('0')).arg(QString::fromLatin1(data.toHex(' ')));
            }
            break;
        }
    } else { // Decoding a Response
        switch (fc) {
        case 1: case 2: case 3: case 4:
            if (f.size() >= 3) return QStringLiteral("Data return, %1 bytes").arg(static_cast<quint8>(f[2]));
            break;
        case 5: case 6: case 15: case 16:
            return QStringLiteral("Action Ack OK");
        }
    }
    return QStringLiteral("FC 0x%1").arg(fc, 2, 16, QLatin1Char('0'));
}
