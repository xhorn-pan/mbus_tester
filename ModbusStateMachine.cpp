#include "ModbusStateMachine.h"
#include "ModbusSerial.h"
#include "RuleModel.h"
#include "Lang.h"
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
    setStateName(Lang::instance().stIdle());
}

void ModbusStateMachine::stop()
{
    m_active = false;
    setStateName(Lang::instance().stStopped());
}

void ModbusStateMachine::onFrameReceived(const QByteArray &frame)
{
    if (!m_active || frame.size() < 2) return;
    // Map raw frame to PDU for backward compatibility
    QModbusRequest req(static_cast<QModbusPdu::FunctionCode>(frame[1]), frame.mid(2));
    processRequest(static_cast<quint8>(frame[0]), req);
}

void ModbusStateMachine::onRequestReceived(const QModbusRequest &request)
{
    if (!m_active) return;
    // When using QModbusRtuSerialServer, we process requests for our own server address
    processRequest(m_serial->serverAddress(), request);
}

void ModbusStateMachine::processRequest(int slaveAddr, const QModbusRequest &request)
{
    auto &L = Lang::instance();
    setStateName(L.stMatching());

    const quint8 fc = static_cast<quint8>(request.functionCode());
    
    // We need the raw PDU format for the existing RuleModel::matchRule
    // ADU = [SlaveAddr] [PDU]
    QByteArray adu;
    adu.append(static_cast<char>(slaveAddr));
    adu.append(static_cast<char>(request.functionCode()));
    adu.append(request.data());

    const int ruleIdx = m_rules->matchRule(slaveAddr, fc, adu);

    if (ruleIdx < 0) {
        emit noRuleMatched(adu);
        setStateName(L.stIdle());
        return;
    }

    const MbRule &rule = m_rules->rules().at(ruleIdx);
    emit ruleMatched(ruleIdx, rule.description, adu, static_cast<int>(rule.action));

    if (rule.action == RuleAction::Ignore) {
        setStateName(L.stIdle());
        return;
    }

    // Build and send reply
    setStateName(L.stSending());
    const QByteArray replyAdu = m_rules->buildReply(ruleIdx, adu);
    if (!replyAdu.isEmpty()) {
        // Strip Slave ID and CRC for the library
        if (replyAdu.size() >= 3) {
            // PDU is ADU[1...N-2]
            QModbusResponse resp(static_cast<QModbusPdu::FunctionCode>(replyAdu[1]), 
                                 replyAdu.mid(2, replyAdu.size() - 4));
            m_serial->sendResponse(resp);
        } else {
            m_serial->sendFrame(replyAdu); // Fallback
        }
        emit replySent(replyAdu);
    }

    setStateName(L.stIdle());
}

void ModbusStateMachine::setStateName(const QString &name)
{
    if (m_stateName == name) return;
    m_stateName = name;
    emit stateNameChanged(name);
}
