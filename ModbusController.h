#pragma once
#include <QObject>
#include <QStringList>
#include <QStringListModel>

#include "ModbusSerial.h"
#include "RuleModel.h"
#include "ModbusStateMachine.h"
#include <QFile>
#include <QTextStream>

// ModbusController: top-level QObject exposed to QML as context property "controller".
// Owns ModbusSerial, RuleModel, and ModbusStateMachine; wires them together.
class ModbusController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QStringList portNames  READ portNames  NOTIFY portNamesChanged)
    Q_PROPERTY(bool        connected  READ connected  NOTIFY connectedChanged)
    Q_PROPERTY(QString     stateName  READ stateName  NOTIFY stateNameChanged)
    Q_PROPERTY(QStringList logLines   READ logLines   NOTIFY logLinesChanged)
    Q_PROPERTY(RuleModel*  ruleModel  READ ruleModel  CONSTANT)
    Q_PROPERTY(int         rxCount    READ rxCount    NOTIFY rxCountChanged)
    Q_PROPERTY(int         txCount    READ txCount    NOTIFY txCountChanged)
    Q_PROPERTY(bool        fileLoggingEnabled READ fileLoggingEnabled WRITE setFileLoggingEnabled NOTIFY fileLoggingEnabledChanged)

public:
    explicit ModbusController(QObject *parent = nullptr);
    ~ModbusController() override;

    // Property getters
    QStringList  portNames() const { return m_portNames; }
    bool         connected()  const { return m_connected; }
    QString      stateName()  const { return m_stateName; }
    QStringList  logLines()   const { return m_logLines;  }
    RuleModel   *ruleModel()  const { return m_ruleModel; }
    int          rxCount()    const { return m_rxCount; }
    int          txCount()    const { return m_txCount; }

    // Invokables called from QML
    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE void connectPort(const QString &portName, int baudRate);
    Q_INVOKABLE void disconnectPort();
    Q_INVOKABLE void clearLog();
    Q_INVOKABLE void sendRuleManual(int ruleIdx);
    Q_INVOKABLE void copyLogToClipboard();
    Q_INVOKABLE void saveRules(const QString &path);
    Q_INVOKABLE void loadRules(const QString &path);

    bool         fileLoggingEnabled() const { return m_fileLoggingEnabled; }
    void         setFileLoggingEnabled(bool enabled);

signals:
    void portNamesChanged();
    void connectedChanged();
    void stateNameChanged();
    void logLinesChanged();
    void rxCountChanged();
    void txCountChanged();
    void fileLoggingEnabledChanged();
    void newLine(const QString &line);
    void lastLineUpdated(const QString &line);

private:
    void appendLog(const QString &line);
    void writeToLogFile(const QString &line);
    void openLogFile();
    static QString decodeFrame(const QByteArray &f, bool isResponse);

    ModbusSerial        *m_serial     = nullptr;
    RuleModel           *m_ruleModel  = nullptr;
    ModbusStateMachine  *m_sm         = nullptr;

    QStringList  m_portNames;
    bool         m_connected = false;
    QString      m_stateName = QStringLiteral("Idle");
    QStringList  m_logLines;
    int          m_rxCount   = 0;
    int          m_txCount   = 0;

    QByteArray  m_lastRxFrame;
    int         m_repeatCount = 0;
    static const int kMaxLogLines = 200;

    bool        m_fileLoggingEnabled = false;
    QFile       m_logFile;
    QTextStream m_logStream;
};
