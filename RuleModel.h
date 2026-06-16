#pragma once
#include <QAbstractTableModel>
#include <QByteArray>
#include <QString>
#include <QList>
#include <QJsonArray>

// A single response rule.
// slaveAddr == 0xFF    →  match any slave address
// funcCode  == 0xFF    →  match any function code
// regAddr   == 0xFFFF  →  match any start register
// regQty    == 0xFFFF  →  match any quantity
// replyHex: space-separated hex bytes that form the ADU payload (without CRC).
//   Supported placeholders:
//     $ADDR  – replaced with the incoming slave address byte
//     $ECHO  – replaced with all data bytes from the request (bytes 1..N-2)
//     $OK    – dummy placeholder for CRC (automatically handled by library)
enum class RuleAction {
    Reply,
    Ignore
};

struct MbRule {
    quint8  slaveAddr   = 0xFF;   // 0xFF = wildcard
    quint8  funcCode    = 0xFF;   // 0xFF = wildcard
    quint16 regAddr     = 0xFFFF; // 0xFFFF = wildcard
    quint16 regQty      = 0xFFFF; // 0xFFFF = wildcard
    QString matchDataHex;         // hex to match in data payload (empty = any)
    QString replyHex;             // e.g. "01 03 02 00 64"
    QString description;
    RuleAction action   = RuleAction::Reply;
    bool    enabled     = true;
};

class RuleModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Columns {
        ColEnabled = 0,
        ColSlaveAddr,
        ColFuncCode,
        ColRegAddr,
        ColRegQty,
        ColMatchData,
        ColAction,
        ColReplyHex,
        ColDescription,
        ColumnCount
    };

    enum Roles {
        SlaveAddrRole = Qt::UserRole + 1,
        FuncCodeRole,
        RegAddrRole,
        RegQtyRole,
        MatchDataRole,
        ReplyHexRole,
        DescriptionRole,
        ActionRole,
        EnabledRole
    };
    Q_ENUM(Roles)

    explicit RuleModel(QObject *parent = nullptr);

    // QAbstractTableModel interface
    int      rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int      columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool     setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Mutations called from QML via Q_INVOKABLE
    Q_INVOKABLE void addRule();
    Q_INVOKABLE void removeRule(int index);
    Q_INVOKABLE void moveRuleUp(int index);
    Q_INVOKABLE void moveRuleDown(int index);
    // Convenience for QML: set a field by name string ("slaveAddr", "funcCode",
    // "replyHex", "description", "enabled") avoiding raw role integers.
    Q_INVOKABLE void setRuleField(int index, const QString &field, const QVariant &value);

    // Serialisation
    Q_INVOKABLE bool saveToFile(const QString &path) const;
    Q_INVOKABLE bool loadFromFile(const QString &path);

    // Read-only access for the state machine
    const QList<MbRule> &rules() const { return m_rules; }

    // Find a matching rule; returns -1 if none
    int matchRule(quint8 slaveAddr, quint8 funcCode, const QByteArray &request) const;

    // Build the reply frame from a rule index and the original request
    QByteArray buildReply(int ruleIndex, const QByteArray &request) const;

    // Notify views that header text changed (language switch)
    void retranslate();

private:
    QList<MbRule> m_rules;

    QJsonArray toJson() const;
    void       fromJson(const QJsonArray &arr);
};
