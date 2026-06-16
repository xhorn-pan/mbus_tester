#pragma once
#include <QMainWindow>
#include <QComboBox>
#include <QPushButton>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QTableView>
#include <QLabel>
#include <QLayout>
#include <QStatusBar>

class ModbusController;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(ModbusController *controller, QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onConnectClicked();
    void onRefreshPorts();
    void onConnectedChanged();
    void onLogUpdated();
    void onStateChanged(const QString &name);
    void updateStats();
    void retranslateUi();
    void onLastLineUpdated(const QString &line);

private:
    void setupUi();
    void applyStyle();
    void appendColorizedLine(const QString &line);

    ModbusController *m_controller;

    // UI Elements
    QComboBox *m_portCombo;
    QComboBox *m_baudCombo;
    QPushButton *m_connectBtn;
    QPushButton *m_refreshBtn;
    QPushButton *m_langBtn;
    
    QPlainTextEdit *m_logView;
    QTableView *m_ruleTable;
    
    QLabel *m_statusLabel;
    QLabel *m_statsLabel;

    // Labels that need retranslation
    QLabel *m_portLabel;
    QLabel *m_baudLabel;
    QLabel *m_logTitle;
    QLabel *m_ruleTitle;

    // Buttons for rules
    QPushButton *m_addRuleBtn;
    QPushButton *m_removeRuleBtn;
    QPushButton *m_moveUpBtn;
    QPushButton *m_moveDownBtn;
    QPushButton *m_saveBtn;
    QPushButton *m_loadBtn;
    QPushButton *m_copyBtn;
    QPushButton *m_clearBtn;
    QCheckBox   *m_fileLogCheck;
};
