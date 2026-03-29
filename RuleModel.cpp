#include "RuleModel.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

RuleModel::RuleModel(QObject *parent)
    : QAbstractListModel(parent)
{}

// ---------------------------------------------------------------------------
// QAbstractListModel interface
// ---------------------------------------------------------------------------

int RuleModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_rules.size();
}

QVariant RuleModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rules.size())
        return {};

    const MbRule &r = m_rules.at(index.row());
    switch (role) {
    case SlaveAddrRole:   return r.slaveAddr;
    case FuncCodeRole:    return r.funcCode;
    case RegAddrRole:     return r.regAddr;
    case RegQtyRole:      return r.regQty;
    case MatchDataRole:   return r.matchDataHex;
    case ReplyHexRole:    return r.replyHex;
    case DescriptionRole: return r.description;
    case ActionRole:      return static_cast<int>(r.action);
    case EnabledRole:     return r.enabled;
    default:              return {};
    }
}

bool RuleModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() >= m_rules.size())
        return false;

    MbRule &r = m_rules[index.row()];
    bool changed = false;

    switch (role) {
    case SlaveAddrRole:
        r.slaveAddr = static_cast<quint8>(value.toUInt());
        changed = true;
        break;
    case FuncCodeRole:
        r.funcCode = static_cast<quint8>(value.toUInt());
        changed = true;
        break;
    case RegAddrRole:
        r.regAddr = static_cast<quint16>(value.toUInt());
        changed = true;
        break;
    case RegQtyRole:
        r.regQty = static_cast<quint16>(value.toUInt());
        changed = true;
        break;
    case MatchDataRole:
        r.matchDataHex = value.toString();
        changed = true;
        break;
    case ReplyHexRole:
        r.replyHex = value.toString();
        changed = true;
        break;
    case DescriptionRole:
        r.description = value.toString();
        changed = true;
        break;
    case ActionRole:
        r.action = static_cast<RuleAction>(value.toInt());
        changed = true;
        break;
    case EnabledRole:
        r.enabled = value.toBool();
        changed = true;
        break;
    default:
        break;
    }

    if (changed)
        emit dataChanged(index, index, {role});
    return changed;
}

Qt::ItemFlags RuleModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

QHash<int, QByteArray> RuleModel::roleNames() const
{
    return {
        { SlaveAddrRole,   "slaveAddr"   },
        { FuncCodeRole,    "funcCode"    },
        { RegAddrRole,     "regAddr"     },
        { RegQtyRole,      "regQty"      },
        { MatchDataRole,   "matchData"   },
        { ReplyHexRole,    "replyHex"    },
        { DescriptionRole, "description" },
        { ActionRole,      "action"      },
        { EnabledRole,     "enabled"     },
    };
}

// ---------------------------------------------------------------------------
// Mutations
// ---------------------------------------------------------------------------

void RuleModel::addRule()
{
    beginInsertRows({}, m_rules.size(), m_rules.size());
    m_rules.append(MbRule{});
    endInsertRows();
}

void RuleModel::removeRule(int index)
{
    if (index < 0 || index >= m_rules.size())
        return;
    beginRemoveRows({}, index, index);
    m_rules.removeAt(index);
    endRemoveRows();
}

void RuleModel::moveRuleUp(int index)
{
    if (index <= 0 || index >= m_rules.size())
        return;
    beginMoveRows({}, index, index, {}, index - 1);
    m_rules.move(index, index - 1);
    endMoveRows();
}

void RuleModel::moveRuleDown(int index)
{
    if (index < 0 || index >= m_rules.size() - 1)
        return;
    // QAbstractItemModel::beginMoveRows destination for "move down" is index+2
    beginMoveRows({}, index, index, {}, index + 2);
    m_rules.move(index, index + 1);
    endMoveRows();
}

void RuleModel::setRuleField(int index, const QString &field, const QVariant &value)
{
    static const QHash<QString, int> nameToRole = {
        { "slaveAddr",   SlaveAddrRole   },
        { "funcCode",    FuncCodeRole    },
        { "regAddr",     RegAddrRole     },
        { "regQty",      RegQtyRole      },
        { "matchData",   MatchDataRole   },
        { "replyHex",    ReplyHexRole    },
        { "description", DescriptionRole },
        { "action",      ActionRole      },
        { "enabled",     EnabledRole     },
    };
    const int role = nameToRole.value(field, -1);
    if (role < 0) {
        qWarning() << "RuleModel::setRuleField: unknown field:" << field;
        return;
    }
    setData(createIndex(index, 0), value, role);
}

// ---------------------------------------------------------------------------
// File I/O
// ---------------------------------------------------------------------------

bool RuleModel::saveToFile(const QString &path) const
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "RuleModel: cannot open" << path << f.errorString();
        return false;
    }
    f.write(QJsonDocument(toJson()).toJson());
    return true;
}

bool RuleModel::loadFromFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "RuleModel: cannot open" << path << f.errorString();
        return false;
    }
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "RuleModel: JSON parse error:" << err.errorString();
        return false;
    }
    beginResetModel();
    fromJson(doc.array());
    endResetModel();
    return true;
}

// ---------------------------------------------------------------------------
// Matching and reply building
// ---------------------------------------------------------------------------

int RuleModel::matchRule(quint8 slaveAddr, quint8 funcCode, const QByteArray &request) const
{
    // Extract register and quantity if likely present (FC 3, 4, 6, 16)
    quint16 reqReg = 0xFFFF;
    quint16 reqQty = 0xFFFF;
    
    if (request.size() >= 6) {
        reqReg = (static_cast<quint8>(request[2]) << 8) | static_cast<quint8>(request[3]);
        reqQty = (static_cast<quint8>(request[4]) << 8) | static_cast<quint8>(request[5]);
    }

    // Extract write data for matching
    QByteArray reqData;
    if (funcCode == 0x06 && request.size() >= 6) {
        reqData = request.mid(4, 2);
    } else if (funcCode == 0x10 && request.size() >= 9) {
        int byteCount = static_cast<quint8>(request[6]);
        reqData = request.mid(7, byteCount);
    }

    for (int i = 0; i < m_rules.size(); ++i) {
        const MbRule &r = m_rules.at(i);
        if (!r.enabled)
            continue;
            
        bool addrMatch = (r.slaveAddr == 0xFF)   || (r.slaveAddr == slaveAddr);
        bool fcMatch   = (r.funcCode  == 0xFF)   || (r.funcCode  == funcCode);
        bool regMatch  = (r.regAddr   == 0xFFFF) || (r.regAddr   == reqReg);
        bool qtyMatch  = (r.regQty    == 0xFFFF) || (r.regQty    == reqQty);
        
        bool dataMatch = true;
        if (!r.matchDataHex.trimmed().isEmpty()) {
            QByteArray pattern = QByteArray::fromHex(r.matchDataHex.toUtf8());
            dataMatch = reqData.startsWith(pattern);
        }

        if (addrMatch && fcMatch && regMatch && qtyMatch && dataMatch)
            return i;
    }
    return -1;
}

QByteArray RuleModel::buildReply(int ruleIndex, const QByteArray &request) const
{
    if (ruleIndex < 0 || ruleIndex >= m_rules.size())
        return {};

    const MbRule &r = m_rules.at(ruleIndex);
    // Parse the hex template, handling placeholders
    QByteArray reply;
    const QStringList tokens = r.replyHex.split(u' ', Qt::SkipEmptyParts);
    for (const QString &tok : tokens) {
        if (tok.compare(QLatin1String("$ADDR"), Qt::CaseInsensitive) == 0) {
            if (!request.isEmpty()) {
                reply.append(request[0]);
            } else {
                reply.append(static_cast<char>(r.slaveAddr != 0xFF ? r.slaveAddr : 0x01));
            }
        } else if (tok.compare(QLatin1String("$ECHO"), Qt::CaseInsensitive) == 0) {
            // Echo request data bytes (strip first byte addr and last 2 CRC)
            if (request.size() > 3)
                reply.append(request.mid(1, request.size() - 3));
        } else {
            bool ok = false;
            quint8 b = static_cast<quint8>(tok.toUInt(&ok, 16));
            if (ok)
                reply.append(static_cast<char>(b));
            else
                qWarning() << "RuleModel: invalid hex token:" << tok;
        }
    }
    return reply;
}

// ---------------------------------------------------------------------------
// JSON helpers
// ---------------------------------------------------------------------------

QJsonArray RuleModel::toJson() const
{
    QJsonArray arr;
    for (const MbRule &r : m_rules) {
        arr.append(QJsonObject{
            { "slaveAddr",   r.slaveAddr    },
            { "funcCode",    r.funcCode     },
            { "regAddr",     r.regAddr      },
            { "regQty",      r.regQty       },
            { "matchData",   r.matchDataHex },
            { "replyHex",    r.replyHex     },
            { "description", r.description  },
            { "action",      static_cast<int>(r.action) },
            { "enabled",     r.enabled      },
        });
    }
    return arr;
}

void RuleModel::fromJson(const QJsonArray &arr)
{
    m_rules.clear();
    for (const auto &val : arr) {
        const QJsonObject obj = val.toObject();
        MbRule r;
        r.slaveAddr   = static_cast<quint8>(obj["slaveAddr"].toInt(0xFF));
        r.funcCode    = static_cast<quint8>(obj["funcCode"].toInt(0xFF));
        r.regAddr     = static_cast<quint16>(obj["regAddr"].toInt(0xFFFF));
        r.regQty      = static_cast<quint16>(obj["regQty"].toInt(0xFFFF));
        r.matchDataHex= obj["matchData"].toString();
        r.replyHex    = obj["replyHex"].toString();
        r.description = obj["description"].toString();
        r.action      = static_cast<RuleAction>(obj["action"].toInt(0));
        r.enabled     = obj["enabled"].toBool(true);
        m_rules.append(r);
    }
}
