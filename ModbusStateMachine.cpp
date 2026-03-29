#include "ModbusStateMachine.h"
#include "ModbusSerial.h"
#include "RuleModel.h"
#include <QDebug>

ModbusStateMachine::ModbusStateMachine(ModbusSerial *serial,
                                       RuleModel    *rules,
                                       QObject      *parent)
    : QObject(parent), m_serial(serial), m_rules(rules)
{
}

void ModbusStateMachine::start()
{
    m_active = true;
    setStateName(QStringLiteral("Idle"));
}

void ModbusStateMachine::stop()
{
    m_active = false;
    setStateName(QStringLiteral("Stopped"));
}

void ModbusStateMachine::onFrameReceived(const QByteArray &frame)
{
    if (!m_active) return;
    processFrame(frame);
}

void ModbusStateMachine::processFrame(const QByteArray &frame)
{
    if (frame.size() < 4) {
        qWarning() << "StateMachine: frame too short";
        return;
    }

    setStateName(QStringLiteral("Matching"));

    const quint8 slaveAddr = static_cast<quint8>(frame[0]);
    const quint8 funcCode  = static_cast<quint8>(frame[1]);

    const int ruleIdx = m_rules->matchRule(slaveAddr, funcCode, frame);

    if (ruleIdx < 0) {
        emit noRuleMatched(frame);
        setStateName(QStringLiteral("Idle"));
        return;
    }

    const MbRule &rule = m_rules->rules().at(ruleIdx);
    emit ruleMatched(ruleIdx, rule.description, frame, static_cast<int>(rule.action));

    if (rule.action == RuleAction::Ignore) {
        setStateName(QStringLiteral("Idle"));
        return;
    }

    // Build and send reply
    setStateName(QStringLiteral("Sending"));
    const QByteArray reply = m_rules->buildReply(ruleIdx, frame);
    if (!reply.isEmpty()) {
        m_serial->sendFrame(reply);
        emit replySent(reply);
    }

    setStateName(QStringLiteral("Idle"));
}

void ModbusStateMachine::setStateName(const QString &name)
{
    if (m_stateName == name) return;
    m_stateName = name;
    emit stateNameChanged(name);
}
