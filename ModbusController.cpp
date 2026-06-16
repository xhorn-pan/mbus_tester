#include "ModbusController.h"
#include "ModbusSerial.h"
#include "ModbusStateMachine.h"
#include "RuleModel.h"
#include "Lang.h"
#include <QDateTime>
#include <QDebug>
#include <QGuiApplication>
#include <QClipboard>
#include <QDir>
#include <QFileInfo>

ModbusController::ModbusController(QObject *parent)
    : QObject(parent)
    , m_serial(new ModbusSerial(this))
    , m_ruleModel(new RuleModel(this))
    , m_sm(new ModbusStateMachine(m_serial, m_ruleModel, this))
{
    auto &L = Lang::instance();

    // ── Serial events → log ────────────────────────────────────────────────
    connect(m_serial, &ModbusSerial::requestReceived, this, [this](const QModbusRequest &req) {
        ++m_rxCount;
        emit rxCountChanged();
        m_sm->onRequestReceived(req);
    });

    connect(m_serial, &ModbusSerial::frameReceived, this, [this](const QByteArray &f) {
        // This is now legacy/unused but kept for internal logic if needed
    });

    connect(m_serial, &ModbusSerial::frameSent, this, [this](const QByteArray &f) {
        ++m_txCount;
        emit txCountChanged();
        auto &L = Lang::instance();
        appendLog(L.logTx().arg(f.size()).arg(QString::fromLatin1(f.toHex(u' ').toUpper())));
        QString decode = decodeFrame(f, true);
        if (!decode.isEmpty()) appendLog(L.logResp().arg(decode));
        m_lastRxFrame.clear();
        m_repeatCount = 0;
    });

    connect(m_serial, &ModbusSerial::errorOccurred, this, [this](const QString &msg) {
        appendLog(Lang::instance().logErr() + msg);
        m_lastRxFrame.clear();
        m_repeatCount = 0;
    });

    connect(m_serial, &ModbusSerial::portError, this, [this](const QString &msg) {
        appendLog(Lang::instance().logPortErr() + msg);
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
        auto &L = Lang::instance();
        if (action == 1 /* Ignore */) {
            const QString hexStr = QString::fromLatin1(f.toHex(u' ').toUpper());
            const QString decoded = decodeFrame(f, false);
            const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));

            if (f == m_lastRxFrame && !m_logLines.isEmpty() && m_logLines.last().contains(L.logIgnoredTag())) {
                // Same frame repeated — update the existing line in-place in the UI
                m_repeatCount++;
                const QString updatedLine = L.logIgnoredFmt().arg(ts, hexStr, decoded).arg(m_repeatCount);
                m_logLines.last() = updatedLine;
                
                // Still write the individual event to the file log if enabled
                writeToLogFile(L.logIgnored1().arg(hexStr, decoded, QStringLiteral("1"))); 

                emit logLinesChanged();
                emit lastLineUpdated(updatedLine);
                return;
            }
            // First occurrence of this ignored frame
            m_lastRxFrame = f;
            m_repeatCount = 1;
            appendLog(L.logIgnored1().arg(hexStr, decoded).arg(m_repeatCount));
            return;
        }

        // Action == Reply (or default)
        m_lastRxFrame = f;
        m_repeatCount = 0;

        appendLog(L.logRx().arg(f.size()).arg(QString::fromLatin1(f.toHex(u' ').toUpper())));
        QString reqDec = decodeFrame(f, false);
        if (!reqDec.isEmpty()) appendLog(L.logReq().arg(reqDec));

        appendLog(L.logMatch().arg(idx + 1).arg(desc));
    });

    connect(m_sm, &ModbusStateMachine::noRuleMatched,
            this, [this](const QByteArray &f) {
        auto &L = Lang::instance();
        m_lastRxFrame = f;
        m_repeatCount = 0;

        appendLog(L.logRx().arg(f.size()).arg(QString::fromLatin1(f.toHex(u' ').toUpper())));
        QString reqDec = decodeFrame(f, false);
        if (!reqDec.isEmpty()) appendLog(L.logReq().arg(reqDec));

        QString msg = L.logNoMatch()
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
    auto &L = Lang::instance();
    if (m_connected)
        disconnectPort();

    if (portName.isEmpty()) {
        appendLog(L.logNoPort());
        return;
    }

    QString fullName = portName.startsWith(QLatin1String("/dev/")) ?
                           portName : (QLatin1String("/dev/") + portName);

    m_serial->setServerAddress(1);
    if (!m_serial->open(fullName, baudRate)) {
        return;
    }

    m_sm->start();
    m_connected = true;
    m_rxCount   = 0;
    m_txCount   = 0;
    emit connectedChanged();
    emit rxCountChanged();
    emit txCountChanged();
    appendLog(L.logConnected().arg(fullName).arg(baudRate));
}

void ModbusController::disconnectPort()
{
    if (!m_connected)
        return;
    m_sm->stop();
    m_serial->close();
    m_connected = false;
    emit connectedChanged();
    appendLog(Lang::instance().logDisconnected());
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
        appendLog(Lang::instance().logClipboard());
    }
}

void ModbusController::saveRules(const QString &path)
{
    auto &L = Lang::instance();
    if (m_ruleModel->saveToFile(path))
        appendLog(L.logSaved().arg(path));
    else
        appendLog(L.logSaveErr().arg(path));
}

void ModbusController::loadRules(const QString &path)
{
    auto &L = Lang::instance();
    if (m_ruleModel->loadFromFile(path))
        appendLog(L.logLoaded().arg(path));
    else
        appendLog(L.logLoadErr().arg(path));
}

void ModbusController::setFileLoggingEnabled(bool enabled)
{
    if (m_fileLoggingEnabled == enabled)
        return;

    m_fileLoggingEnabled = enabled;
    if (m_fileLoggingEnabled) {
        openLogFile();
    } else {
        if (m_logFile.isOpen()) {
            m_logFile.close();
        }
    }
    emit fileLoggingEnabledChanged();
}

void ModbusController::openLogFile()
{
    if (m_logFile.isOpen())
        m_logFile.close();

    QDir dir(QDir::currentPath());
    if (!dir.exists(QStringLiteral("logs"))) {
        dir.mkdir(QStringLiteral("logs"));
    }

    QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    QString fileName = QStringLiteral("logs/mbus_log_%1.txt").arg(ts);
    
    m_logFile.setFileName(fileName);
    if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        qWarning() << "ModbusController: failed to open log file" << fileName;
        m_fileLoggingEnabled = false;
        emit fileLoggingEnabledChanged();
        return;
    }
    m_logStream.setDevice(&m_logFile);
}

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

void ModbusController::appendLog(const QString &line)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
    const QString fullLine = QStringLiteral("[%1] %2").arg(ts, line);

    m_logLines.append(fullLine);
    if (m_logLines.size() > kMaxLogLines)
        m_logLines.removeFirst();

    writeToLogFile(line); // Use helper for file logging

    emit logLinesChanged();
    emit newLine(m_logLines.last());
}

void ModbusController::writeToLogFile(const QString &line)
{
    if (m_fileLoggingEnabled && m_logFile.isOpen()) {
        const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
        m_logStream << QStringLiteral("[%1] %2").arg(ts, line) << Qt::endl;
        m_logStream.flush();
    }
}

QString ModbusController::decodeFrame(const QByteArray &f, bool isResponse)
{
    if (f.size() < 4) return {};
    auto &L = Lang::instance();
    const quint8 fc = static_cast<quint8>(f[1]);

    if (!isResponse) { // Decoding a Request
        switch (fc) {
        case 1: case 2: case 3: case 4:
            if (f.size() >= 6) {
                const quint16 reg = (static_cast<quint8>(f[2]) << 8) | static_cast<quint8>(f[3]);
                const quint16 qty = (static_cast<quint8>(f[4]) << 8) | static_cast<quint8>(f[5]);
                return L.decRead().arg(reg, 4, 16, QLatin1Char('0')).arg(qty);
            }
            break;
        case 5: case 6:
            if (f.size() >= 6) {
                const quint16 reg = (static_cast<quint8>(f[2]) << 8) | static_cast<quint8>(f[3]);
                const QByteArray data = f.mid(4, 2);
                return L.decWrite1().arg(QString::fromLatin1(data.toHex(' '))).arg(reg, 4, 16, QLatin1Char('0'));
            }
            break;
        case 15: case 16:
            if (f.size() >= 7) {
                const quint16 reg = (static_cast<quint8>(f[2]) << 8) | static_cast<quint8>(f[3]);
                const quint16 qty = (static_cast<quint8>(f[4]) << 8) | static_cast<quint8>(f[5]);
                const quint8 bytes = static_cast<quint8>(f[6]);
                const QByteArray data = f.mid(7, bytes);
                return L.decWriteN().arg(qty).arg(reg, 4, 16, QLatin1Char('0')).arg(QString::fromLatin1(data.toHex(' ')));
            }
            break;
        }
    } else { // Decoding a Response
        switch (fc) {
        case 1: case 2: case 3: case 4:
            if (f.size() >= 3) return L.decDataReturn().arg(static_cast<quint8>(f[2]));
            break;
        case 5: case 6: case 15: case 16:
            return L.decAckOK();
        }
    }
    return QStringLiteral("FC 0x%1").arg(fc, 2, 16, QLatin1Char('0'));
}
