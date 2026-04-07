#pragma once
#include <QObject>
#include <QString>
#include <QByteArray>
#include <QModbusRequest>

class ModbusSerial;
class RuleModel;

// ModbusStateMachine handles the logic of matching rules and sending replies.
// Now updated to work with QModbusRequest from the SerialBus library.
class ModbusStateMachine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString stateName READ stateName NOTIFY stateNameChanged)

public:
    explicit ModbusStateMachine(ModbusSerial *serial,
                                RuleModel    *rules,
                                QObject      *parent = nullptr);

    void start();
    void stop();

    QString stateName() const { return m_stateName; }

    // Process an incoming Modbus request from the library
    void onRequestReceived(const QModbusRequest &request);

    // Legacy support (optional, can be removed if all callers are updated)
    void onFrameReceived(const QByteArray &frame);

signals:
    void stateNameChanged(const QString &name);
    void ruleMatched(int ruleIndex, const QString &description, const QByteArray &frame, int action);
    void noRuleMatched(const QByteArray &frame);
    void replySent(const QByteArray &reply);

private:
    void processRequest(int slaveAddr, const QModbusRequest &request);
    void setStateName(const QString &name);

    ModbusSerial   *m_serial;
    RuleModel      *m_rules;
    bool            m_active     = false;
    QString         m_stateName  = QStringLiteral("Stopped");
};
