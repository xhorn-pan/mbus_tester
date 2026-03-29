#pragma once
#include <QObject>
#include <QString>
#include <QByteArray>

class ModbusSerial;
class RuleModel;

// ModbusStateMachine handles the logic of matching rules and sending replies.
// It is used as a simple state tracker to update the UI "State" label.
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

    // Synchronously process an incoming frame and emit matching signals.
    void onFrameReceived(const QByteArray &frame);

signals:
    void stateNameChanged(const QString &name);
    void ruleMatched(int ruleIndex, const QString &description, const QByteArray &frame, int action);
    void noRuleMatched(const QByteArray &frame);
    void replySent(const QByteArray &reply);

private:
    void processFrame(const QByteArray &frame);
    void setStateName(const QString &name);

    ModbusSerial   *m_serial;
    RuleModel      *m_rules;
    bool            m_active     = false;
    QString         m_stateName  = QStringLiteral("Stopped");
};
