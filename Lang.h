#pragma once
#include <QObject>
#include <QString>

// Lightweight bilingual string provider (Chinese / English).
// Call Lang::instance().toggle() to switch; connect to languageChanged()
// to retranslate UI widgets.
class Lang : public QObject {
    Q_OBJECT
public:
    enum Language { Chinese, English };

    static Lang &instance() {
        static Lang s;
        return s;
    }

    Language language() const { return m_lang; }
    bool isCN() const { return m_lang == Chinese; }

    void setLanguage(Language lang) {
        if (m_lang == lang) return;
        m_lang = lang;
        emit languageChanged();
    }
    void toggle() { setLanguage(isCN() ? English : Chinese); }

    // Helper: pick string by language
    QString cn(const QString &c, const QString &e) const { return isCN() ? c : e; }

    // ─── Connection bar ──────────────────────────────────────────────
    QString port()          const { return cn(QStringLiteral("串口:"),   QStringLiteral("Port:")); }
    QString baud()          const { return cn(QStringLiteral("波特率:"), QStringLiteral("Baud:")); }
    QString connect_()      const { return cn(QStringLiteral("连接"),    QStringLiteral("Connect")); }
    QString disconnect_()   const { return cn(QStringLiteral("断开"),    QStringLiteral("Disconnect")); }
    QString disconnected()  const { return cn(QStringLiteral("未连接"),  QStringLiteral("Disconnected")); }
    QString connected()     const { return cn(QStringLiteral("已连接"),  QStringLiteral("Connected")); }
    QString stateFmt()      const { return cn(QStringLiteral("状态: %1"),   QStringLiteral("State: %1")); }
    QString statsFmt()      const { return cn(QStringLiteral("  接收:%1  发送:%2"), QStringLiteral("  RX:%1  TX:%2")); }
    QString statsInit()     const { return cn(QStringLiteral("接收:0 发送:0"), QStringLiteral("RX:0 TX:0")); }

    // ─── Log panel ───────────────────────────────────────────────────
    QString frameLog()      const { return cn(QStringLiteral("报文日志"),  QStringLiteral("Frame Log")); }
    QString copy()          const { return cn(QStringLiteral("复制"),      QStringLiteral("Copy")); }
    QString clear()         const { return cn(QStringLiteral("清空"),      QStringLiteral("Clear")); }
    QString logToFile()     const { return cn(QStringLiteral("保存日志"),  QStringLiteral("Log to File")); }

    // ─── Rule panel ──────────────────────────────────────────────────
    QString responseRules() const { return cn(QStringLiteral("应答规则"),  QStringLiteral("Response Rules")); }
    QString add()           const { return cn(QStringLiteral("+ 添加"),   QStringLiteral("+ Add")); }
    QString del()           const { return cn(QStringLiteral("- 删除"),   QStringLiteral("- Del")); }
    QString save()          const { return cn(QStringLiteral("保存"),      QStringLiteral("Save")); }
    QString load()          const { return cn(QStringLiteral("加载"),      QStringLiteral("Load")); }
    QString windowTitle()   const { return cn(QStringLiteral("Modbus RTU 测试器"), QStringLiteral("Modbus RTU Tester")); }
    QString langBtnText()   const { return cn(QStringLiteral("EN"),       QStringLiteral("中")); }

    // ─── Action delegate ─────────────────────────────────────────────
    QString actionReply()   const { return cn(QStringLiteral("应答"),  QStringLiteral("Reply")); }
    QString actionIgnore()  const { return cn(QStringLiteral("忽略"),  QStringLiteral("Ignore")); }

    // ─── Rule table headers ──────────────────────────────────────────
    QString hdrEnabled()    const { return cn(QStringLiteral("启用"),           QStringLiteral("En")); }
    QString hdrAddr()       const { return cn(QStringLiteral("地址"),           QStringLiteral("Addr")); }
    QString hdrFC()         const { return cn(QStringLiteral("功能码"),         QStringLiteral("FC")); }
    QString hdrReg()        const { return cn(QStringLiteral("寄存器"),         QStringLiteral("Reg")); }
    QString hdrQty()        const { return cn(QStringLiteral("数量"),           QStringLiteral("Qty")); }
    QString hdrMatchData()  const { return cn(QStringLiteral("匹配数据"),       QStringLiteral("Match Data")); }
    QString hdrAction()     const { return cn(QStringLiteral("操作"),           QStringLiteral("Action")); }
    QString hdrReplyHex()   const { return cn(QStringLiteral("应答 (16进制)"),  QStringLiteral("Reply (hex)")); }
    QString hdrDesc()       const { return cn(QStringLiteral("备注"),           QStringLiteral("Description")); }

    // ─── Log messages (ModbusController) ─────────────────────────────
    QString logTx()         const { return cn(QStringLiteral("发送 [%1 字节]: %2"),  QStringLiteral("TX [%1 bytes]: %2")); }
    QString logResp()       const { return cn(QStringLiteral("  ↳ 响应: %1"),        QStringLiteral("  ↳ RESP: %1")); }
    QString logErr()        const { return cn(QStringLiteral("错误: "),               QStringLiteral("ERR: ")); }
    QString logPortErr()    const { return cn(QStringLiteral("端口错误: "),           QStringLiteral("PORT ERR: ")); }
    QString logIgnoredTag() const { return cn(QStringLiteral("已忽略"),               QStringLiteral("IGNORED")); }
    QString logIgnoredFmt() const { return cn(QStringLiteral("[%1] [已忽略] %2 — %3 (x%4)"), QStringLiteral("[%1] [IGNORED] %2 — %3 (x%4)")); }
    QString logIgnored1()   const { return cn(QStringLiteral("[已忽略] %1 — %2 (x%3)"),      QStringLiteral("[IGNORED] %1 — %2 (x%3)")); }
    QString logRx()         const { return cn(QStringLiteral("接收 [%1 字节]: %2"),   QStringLiteral("RX [%1 bytes]: %2")); }
    QString logReq()        const { return cn(QStringLiteral("  ↳ 请求: %1"),         QStringLiteral("  ↳ REQ: %1")); }
    QString logMatch()      const { return cn(QStringLiteral("  ↳ 匹配规则 #%1: %2"), QStringLiteral("  ↳ Rule #%1 matched: %2")); }
    QString logNoMatch()    const { return cn(QStringLiteral("  ↳ 未找到匹配规则: 地址=0x%1 功能码=0x%2"),
                                              QStringLiteral("  ↳ No match for: addr=0x%1 fc=0x%2")); }
    QString logDisconnected() const { return cn(QStringLiteral("已断开连接"),          QStringLiteral("Disconnected")); }
    QString logClipboard()  const { return cn(QStringLiteral("信息: 日志已复制到剪贴板"), QStringLiteral("INFO: Log copied to clipboard")); }
    QString logNoPort()     const { return cn(QStringLiteral("错误: 未选择串口"),      QStringLiteral("ERR: No port selected")); }
    QString logConnected()  const { return cn(QStringLiteral("已连接 %1 @ %2 波特率"), QStringLiteral("Connected to %1 @ %2 baud")); }
    QString logSaved()      const { return cn(QStringLiteral("规则已保存到 %1"),       QStringLiteral("Rules saved to %1")); }
    QString logSaveErr()    const { return cn(QStringLiteral("错误: 无法保存规则到 %1"), QStringLiteral("ERR: Could not save rules to %1")); }
    QString logLoaded()     const { return cn(QStringLiteral("规则已从 %1 加载"),      QStringLiteral("Rules loaded from %1")); }
    QString logLoadErr()    const { return cn(QStringLiteral("错误: 无法加载规则 %1"), QStringLiteral("ERR: Could not load rules from %1")); }

    // ─── PDU decode (ModbusController) ───────────────────────────────
    QString decRead()       const { return cn(QStringLiteral("读取 0x%1, 数量 %2"),       QStringLiteral("Read at 0x%1, count %2")); }
    QString decWrite1()     const { return cn(QStringLiteral("写入 [%1] 到 0x%2"),        QStringLiteral("Write [%1] to 0x%2")); }
    QString decWriteN()     const { return cn(QStringLiteral("写入 %1 到 0x%2: [%3]"),    QStringLiteral("Write %1 at 0x%2: [%3]")); }
    QString decDataReturn() const { return cn(QStringLiteral("返回数据, %1 字节"),         QStringLiteral("Data return, %1 bytes")); }
    QString decAckOK()      const { return cn(QStringLiteral("操作确认 OK"),               QStringLiteral("Action Ack OK")); }

    // ─── State machine names ─────────────────────────────────────────
    QString stIdle()        const { return cn(QStringLiteral("空闲"),    QStringLiteral("Idle")); }
    QString stStopped()     const { return cn(QStringLiteral("已停止"),  QStringLiteral("Stopped")); }
    QString stMatching()    const { return cn(QStringLiteral("匹配中"),  QStringLiteral("Matching")); }
    QString stSending()     const { return cn(QStringLiteral("发送中"),  QStringLiteral("Sending")); }

signals:
    void languageChanged();

private:
    Lang() = default;
    Language m_lang = Chinese;
};
