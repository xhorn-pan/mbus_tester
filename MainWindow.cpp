#include "MainWindow.h"
#include "ModbusController.h"
#include "RuleModel.h"
#include "Lang.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QStyledItemDelegate>
#include <QFrame>

class ActionDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const override {
        auto &L = Lang::instance();
        auto *cb = new QComboBox(parent);
        cb->addItems({L.actionReply(), L.actionIgnore()});
        return cb;
    }
    void setEditorData(QWidget *editor, const QModelIndex &index) const override {
        static_cast<QComboBox*>(editor)->setCurrentIndex(index.data(Qt::EditRole).toInt());
    }
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override {
        model->setData(index, static_cast<QComboBox*>(editor)->currentIndex(), Qt::EditRole);
    }
};

MainWindow::MainWindow(ModbusController *controller, QWidget *parent)
    : QMainWindow(parent), m_controller(controller)
{
    setupUi();
    applyStyle();
    
    // Connect controller signals
    connect(m_controller, &ModbusController::newLine, this, &MainWindow::onLogUpdated);
    connect(m_controller, &ModbusController::stateNameChanged, this, [this]{ onStateChanged(m_controller->stateName()); });
    connect(m_controller, &ModbusController::connectedChanged, this, &MainWindow::onConnectedChanged);
    connect(m_controller, &ModbusController::portNamesChanged, this, [this]{
        m_portCombo->clear();
        m_portCombo->addItems(m_controller->portNames());
    });
    connect(m_controller, &ModbusController::rxCountChanged, this, &MainWindow::updateStats);
    connect(m_controller, &ModbusController::txCountChanged, this, &MainWindow::updateStats);
    connect(m_controller, &ModbusController::lastLineUpdated, this, &MainWindow::onLastLineUpdated);

    // Language toggle
    connect(&Lang::instance(), &Lang::languageChanged, this, &MainWindow::retranslateUi);

    // Populate initial data
    m_portCombo->addItems(m_controller->portNames());
    m_baudCombo->addItems({"9600", "19200", "38400", "57600", "115200"});
    
    onConnectedChanged();
    onStateChanged(m_controller->stateName());
}

void MainWindow::setupUi()
{
    auto &L = Lang::instance();
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    // 1. Connection Bar
    auto *connBar = new QFrame();
    connBar->setObjectName("connBar");
    auto *connLayout = new QHBoxLayout(connBar);
    connLayout->setContentsMargins(8, 8, 8, 8);

    m_portLabel = new QLabel(L.port());
    connLayout->addWidget(m_portLabel);
    m_portCombo = new QComboBox();
    m_portCombo->setMinimumWidth(120);
    connLayout->addWidget(m_portCombo);

    m_refreshBtn = new QPushButton(QStringLiteral("⟳"));
    m_refreshBtn->setFixedWidth(32);
    connect(m_refreshBtn, &QPushButton::clicked, m_controller, &ModbusController::refreshPorts);
    connLayout->addWidget(m_refreshBtn);

    connLayout->addSpacing(10);
    m_baudLabel = new QLabel(L.baud());
    connLayout->addWidget(m_baudLabel);
    m_baudCombo = new QComboBox();
    m_baudCombo->setFixedWidth(100);
    connLayout->addWidget(m_baudCombo);

    m_connectBtn = new QPushButton(L.connect_());
    m_connectBtn->setFixedWidth(120);
    connect(m_connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connLayout->addWidget(m_connectBtn);

    connLayout->addStretch();
    m_statusLabel = new QLabel(L.disconnected());
    connLayout->addWidget(m_statusLabel);
    
    m_statsLabel = new QLabel(L.statsInit());
    m_statsLabel->setObjectName("statsLabel");
    connLayout->addWidget(m_statsLabel);

    // Language toggle button
    m_langBtn = new QPushButton(L.langBtnText());
    m_langBtn->setFixedWidth(36);
    m_langBtn->setToolTip("Toggle language / 切换语言");
    connect(m_langBtn, &QPushButton::clicked, []{ Lang::instance().toggle(); });
    connLayout->addWidget(m_langBtn);

    mainLayout->addWidget(connBar);

    // 2. Log View
    auto *logFrame = new QFrame();
    logFrame->setObjectName("logFrame");
    auto *logLayout = new QVBoxLayout(logFrame);
    
    auto *logHeader = new QHBoxLayout();
    m_logTitle = new QLabel(L.frameLog());
    logHeader->addWidget(m_logTitle);
    logHeader->addStretch();
    
    m_fileLogCheck = new QCheckBox(L.logToFile());
    connect(m_fileLogCheck, &QCheckBox::toggled, m_controller, &ModbusController::setFileLoggingEnabled);
    logHeader->addWidget(m_fileLogCheck);
    logHeader->addSpacing(10);

    m_copyBtn = new QPushButton(L.copy());
    connect(m_copyBtn, &QPushButton::clicked, m_controller, &ModbusController::copyLogToClipboard);
    logHeader->addWidget(m_copyBtn);
    m_clearBtn = new QPushButton(L.clear());
    connect(m_clearBtn, &QPushButton::clicked, [this]{ m_logView->clear(); m_controller->clearLog(); });
    logHeader->addWidget(m_clearBtn);
    logLayout->addLayout(logHeader);

    m_logView = new QPlainTextEdit();
    m_logView->setReadOnly(true);
    m_logView->setFont(QFont("Monospace", 10));
    logLayout->addWidget(m_logView);

    mainLayout->addWidget(logFrame, 1);

    // 3. Rule Table
    auto *ruleFrame = new QFrame();
    ruleFrame->setObjectName("ruleFrame");
    auto *ruleLayout = new QVBoxLayout(ruleFrame);
    
    auto *ruleHeader = new QHBoxLayout();
    m_ruleTitle = new QLabel(L.responseRules());
    ruleHeader->addWidget(m_ruleTitle);
    ruleHeader->addStretch();
    
    m_addRuleBtn = new QPushButton(L.add());
    connect(m_addRuleBtn, &QPushButton::clicked, m_controller->ruleModel(), &RuleModel::addRule);
    ruleHeader->addWidget(m_addRuleBtn);

    m_removeRuleBtn = new QPushButton(L.del());
    connect(m_removeRuleBtn, &QPushButton::clicked, [this]{
        m_controller->ruleModel()->removeRule(m_ruleTable->currentIndex().row());
    });
    ruleHeader->addWidget(m_removeRuleBtn);

    m_moveUpBtn = new QPushButton(QStringLiteral("↑"));
    connect(m_moveUpBtn, &QPushButton::clicked, [this]{
        m_controller->ruleModel()->moveRuleUp(m_ruleTable->currentIndex().row());
    });
    ruleHeader->addWidget(m_moveUpBtn);

    m_moveDownBtn = new QPushButton(QStringLiteral("↓"));
    connect(m_moveDownBtn, &QPushButton::clicked, [this]{
        m_controller->ruleModel()->moveRuleDown(m_ruleTable->currentIndex().row());
    });
    ruleHeader->addWidget(m_moveDownBtn);

    m_saveBtn = new QPushButton(L.save());
    connect(m_saveBtn, &QPushButton::clicked, [this]{ m_controller->saveRules("rules.json"); });
    ruleHeader->addWidget(m_saveBtn);

    m_loadBtn = new QPushButton(L.load());
    connect(m_loadBtn, &QPushButton::clicked, [this]{ m_controller->loadRules("rules.json"); });
    ruleHeader->addWidget(m_loadBtn);

    ruleLayout->addLayout(ruleHeader);

    m_ruleTable = new QTableView();
    m_ruleTable->setModel(m_controller->ruleModel());
    m_ruleTable->setItemDelegateForColumn(RuleModel::ColAction, new ActionDelegate(this));
    m_ruleTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_ruleTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_ruleTable->setEditTriggers(QAbstractItemView::AllEditTriggers);
    
    // Header resizing: allow manual adjustment of data and description fields
    auto *header = m_ruleTable->horizontalHeader();
    for (int i = 0; i < RuleModel::ColumnCount; ++i) {
        if (i == RuleModel::ColMatchData || i == RuleModel::ColReplyHex || i == RuleModel::ColDescription) {
            header->setSectionResizeMode(i, QHeaderView::Interactive);
        } else {
            header->setSectionResizeMode(i, QHeaderView::ResizeToContents);
        }
    }
    header->setStretchLastSection(true);
    
    // Initial widths for the adjustable columns
    m_ruleTable->setColumnWidth(RuleModel::ColMatchData, 150);
    m_ruleTable->setColumnWidth(RuleModel::ColReplyHex, 250);
    m_ruleTable->setColumnWidth(RuleModel::ColDescription, 200);
    
    ruleLayout->addWidget(m_ruleTable);

    mainLayout->addWidget(ruleFrame, 1);

    setWindowTitle(L.windowTitle());
    resize(1000, 700);
}

void MainWindow::applyStyle()
{
    // Catppuccin-esque Dark Theme
    setStyleSheet(R"(
        QWidget {
            background-color: #1e1e2e;
            color: #cdd6f4;
            font-family: 'Segoe UI', 'Roboto', sans-serif;
        }
        QFrame#connBar, QFrame#logFrame, QFrame#ruleFrame {
            background-color: #2a2a3e;
            border: 1px solid #3d3d5c;
            border-radius: 6px;
        }
        QLabel { color: #bac2de; font-weight: bold; }
        QLabel#statsLabel { color: #6c7086; font-size: 11px; }
        
        QPushButton {
            background-color: #3d3d5c;
            border: none;
            padding: 5px 12px;
            border-radius: 4px;
            color: #cdd6f4;
        }
        QPushButton:hover { background-color: #45475a; }
        QPushButton:pressed { background-color: #585b70; }
        
        QPushButton#connectBtn[connected="true"] { background-color: #f38ba8; color: #1e1e2e; }
        QPushButton#connectBtn[connected="false"] { background-color: #a6e3a1; color: #1e1e2e; }

        QComboBox, QPlainTextEdit, QTableView, QHeaderView::section {
            background-color: #181825;
            border: 1px solid #3d3d5c;
            border-radius: 4px;
            padding: 2px;
        }
        QHeaderView::section {
            background-color: #313244;
            padding: 4px;
            font-weight: bold;
        }
        QTableView { gridline-color: #313244; }
        QTableView::item:selected { background-color: #45475a; }
    )");
}

void MainWindow::retranslateUi()
{
    auto &L = Lang::instance();

    // Connection bar
    m_portLabel->setText(L.port());
    m_baudLabel->setText(L.baud());
    m_langBtn->setText(L.langBtnText());
    m_statusLabel->setText(m_controller->connected() ? L.connected() : L.disconnected());
    m_connectBtn->setText(m_controller->connected() ? L.disconnect_() : L.connect_());
    updateStats();

    // Log panel
    m_logTitle->setText(L.frameLog());
    m_fileLogCheck->setText(L.logToFile());
    m_copyBtn->setText(L.copy());
    m_clearBtn->setText(L.clear());

    // Rule panel
    m_ruleTitle->setText(L.responseRules());
    m_addRuleBtn->setText(L.add());
    m_removeRuleBtn->setText(L.del());
    m_saveBtn->setText(L.save());
    m_loadBtn->setText(L.load());

    // Table headers refresh
    m_controller->ruleModel()->retranslate();

    // Window title
    setWindowTitle(L.windowTitle());
}

void MainWindow::onConnectClicked()
{
    if (m_controller->connected()) {
        m_controller->disconnectPort();
    } else {
        m_controller->connectPort(m_portCombo->currentText(), m_baudCombo->currentText().toInt());
    }
}

void MainWindow::onRefreshPorts()
{
    m_controller->refreshPorts();
}

void MainWindow::onConnectedChanged()
{
    auto &L = Lang::instance();
    bool conn = m_controller->connected();
    m_connectBtn->setText(conn ? L.disconnect_() : L.connect_());
    m_connectBtn->setProperty("connected", conn);
    m_connectBtn->style()->unpolish(m_connectBtn);
    m_connectBtn->style()->polish(m_connectBtn);
    
    m_statusLabel->setText(conn ? L.connected() : L.disconnected());
    m_statusLabel->setStyleSheet(conn ? "color: #a6e3a1;" : "color: #f38ba8;");
}

void MainWindow::onLogUpdated()
{
    auto lines = m_controller->logLines();
    if (lines.isEmpty()) return;
    
    QString line = lines.last();
    appendColorizedLine(line);
    m_logView->moveCursor(QTextCursor::End);
}

void MainWindow::onLastLineUpdated(const QString &line)
{
    // Replace the last block in the QPlainTextEdit with updated text
    QTextCursor cursor = m_logView->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.movePosition(QTextCursor::StartOfBlock, QTextCursor::MoveAnchor);
    cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    cursor.removeSelectedText();
    cursor.deletePreviousChar(); // remove the trailing newline from previous block
    m_logView->setTextCursor(cursor);
    appendColorizedLine(line);
    m_logView->moveCursor(QTextCursor::End);
}

void MainWindow::appendColorizedLine(const QString &line)
{
    // Colorize based on content markers (works regardless of language)
    if (line.contains("TX ") || line.contains(QStringLiteral("发送 ")))
        m_logView->appendHtml(QString("<span style='color:#a6e3a1'>%1</span>").arg(line.toHtmlEscaped()));
    else if (line.contains("RX ") || line.contains(QStringLiteral("接收 ")))
        m_logView->appendHtml(QString("<span style='color:#f9e2af'>%1</span>").arg(line.toHtmlEscaped()));
    else if (line.contains("ERR") || line.contains(QStringLiteral("错误")))
        m_logView->appendHtml(QString("<span style='color:#f38ba8'>%1</span>").arg(line.toHtmlEscaped()));
    else if (line.contains("IGNORED") || line.contains(QStringLiteral("已忽略")))
        m_logView->appendHtml(QString("<span style='color:#6c7086'>%1</span>").arg(line.toHtmlEscaped()));
    else
        m_logView->appendPlainText(line);
}

void MainWindow::onStateChanged(const QString &name)
{
    auto &L = Lang::instance();
    if (m_controller->connected()) {
        m_statusLabel->setText(L.stateFmt().arg(name));
    }
}

void MainWindow::updateStats()
{
    auto &L = Lang::instance();
    m_statsLabel->setText(L.statsFmt().arg(m_controller->rxCount()).arg(m_controller->txCount()));
}
