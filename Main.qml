import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 900
    height: 680
    minimumWidth: 700
    minimumHeight: 500
    visible: true
    title: qsTr("Modbus RTU Tester")

    // ── Theme colours ──────────────────────────────────────────────────────
    readonly property color bg:        "#1e1e2e"
    readonly property color surface:   "#2a2a3e"
    readonly property color border:    "#3d3d5c"
    readonly property color textPrim:  "#cdd6f4"
    readonly property color textMut:   "#6c7086"
    readonly property color accent:    "#89b4fa"
    readonly property color ok:        "#a6e3a1"
    readonly property color warn:      "#f9e2af"
    readonly property color err:       "#f38ba8"

    background: Rectangle { color: root.bg }

    // ── Font ───────────────────────────────────────────────────────────────
    font.family: "Monospace"
    font.pixelSize: 13

    // ── Root layout ────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // ── 1. Port bar ────────────────────────────────────────────────────
        Rectangle {
            id: portBar
            Layout.fillWidth: true
            height: 46
            radius: 6
            color: root.surface
            border.color: root.border
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 6

                Label {
                    text: "Port"
                    color: root.textMut
                }
                ComboBox {
                    id: portCombo
                    model: controller.portNames
                    implicitWidth: 140
                    contentItem: Text {
                        leftPadding: 8
                        text: portCombo.displayText
                        color: root.textPrim
                        font: portCombo.font
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: root.bg
                        border.color: root.border
                        radius: 4
                    }
                    popup.background: Rectangle {
                        color: root.surface
                        border.color: root.border
                        radius: 4
                    }
                }

                Label {
                    text: "Baud"
                    color: root.textMut
                }
                ComboBox {
                    id: baudCombo
                    model: ["9600","19200","38400","57600","115200"]
                    currentIndex: 0
                    implicitWidth: 110
                    contentItem: Text {
                        leftPadding: 8
                        text: baudCombo.displayText
                        color: root.textPrim
                        font: baudCombo.font
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: root.bg
                        border.color: root.border
                        radius: 4
                    }
                    popup.background: Rectangle {
                        color: root.surface
                        border.color: root.border
                        radius: 4
                    }
                }

                // Connect / Disconnect
                Button {
                    id: connectBtn
                    text: controller.connected ? qsTr("Disconnect") : qsTr("Connect")
                    implicitWidth: 110
                    highlighted: !controller.connected
                    background: Rectangle {
                        color: controller.connected ? root.err : root.ok
                        radius: 4
                        opacity: connectBtn.pressed ? 0.7 : 1.0
                        Behavior on color { ColorAnimation { duration: 150 } }
                    }
                    contentItem: Text {
                        text: connectBtn.text
                        color: "#1e1e2e"
                        font.bold: true
                        font.pixelSize: 13
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if (controller.connected)
                            controller.disconnectPort()
                        else
                            controller.connectPort(
                                portCombo.currentText,
                                parseInt(baudCombo.currentText))
                    }
                }

                // Refresh port list
                Button {
                    text: "⟳"
                    implicitWidth: 36
                    background: Rectangle { color: root.border; radius: 4 }
                    contentItem: Text {
                        text: "⟳"
                        color: root.textPrim
                        font.pixelSize: 16
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: controller.refreshPorts()
                }

                Item { Layout.fillWidth: true }

                // Status indicator
                Row {
                    spacing: 6
                    Rectangle {
                        width: 10; height: 10; radius: 5
                        anchors.verticalCenter: parent.verticalCenter
                        color: controller.connected ? root.ok : root.textMut
                        Behavior on color { ColorAnimation { duration: 200 } }
                    }
                    Label {
                        text: controller.connected
                              ? qsTr("State: %1").arg(controller.stateName)
                              : qsTr("Disconnected")
                        color: controller.connected ? root.ok : root.textMut
                    }
                    Label {
                        text: qsTr("  RX:%1  TX:%2").arg(controller.rxCount).arg(controller.txCount)
                        color: root.textMut
                    }
                }
            }
        }

        // ── 2. Log view ────────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true   // takes remaining space above rules
            radius: 6
            color: root.surface
            border.color: root.border
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 1
                spacing: 0

                // Header row
                Rectangle {
                    Layout.fillWidth: true
                    height: 28
                    color: root.bg
                    radius: 5
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 4
                        Label {
                            text: qsTr("Frame Log")
                            color: root.accent
                            font.bold: true
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: qsTr("Copy")
                            implicitHeight: 22
                            implicitWidth: 54
                            background: Rectangle { color: root.border; radius: 3 }
                            contentItem: Text {
                                text: "Copy"
                                color: root.textPrim
                                font.pixelSize: 12
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: controller.copyLogToClipboard()
                        }
                        Button {
                            text: qsTr("Clear")
                            implicitHeight: 22
                            implicitWidth: 54
                            background: Rectangle { color: root.border; radius: 3 }
                            contentItem: Text {
                                text: "Clear"
                                color: root.textPrim
                                font.pixelSize: 12
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: controller.clearLog()
                        }
                    }
                }

                ListView {
                    id: logView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: controller.logLines
                    clip: true
                    spacing: 1

                    // Auto-scroll to bottom on new entries
                    onCountChanged: Qt.callLater(() => logView.positionViewAtEnd())

                    delegate: Text {
                        width: logView.width
                        leftPadding: 8
                        rightPadding: 8
                        text: modelData
                        wrapMode: Text.WrapAnywhere
                        font.family: "Monospace"
                        font.pixelSize: 12
                        color: {
                            if (modelData.includes(" TX "))  return root.ok
                            if (modelData.includes(" RX "))  return root.warn
                            if (modelData.includes("ERR"))   return root.err
                            if (modelData.includes("Rule"))  return root.accent
                            return root.textPrim
                        }
                    }

                    ScrollBar.vertical: ScrollBar {}
                }
            }
        }

        // ── 3. Rule table ──────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            height: 240
            radius: 6
            color: root.surface
            border.color: root.border
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 1
                spacing: 0

                // Header + toolbar
                Rectangle {
                    Layout.fillWidth: true
                    height: 30
                    color: root.bg
                    radius: 5

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 4
                        spacing: 4

                        Label { text: qsTr("Response Rules"); color: root.accent; font.bold: true }

                        // Column headers hint
                        Label {
                            text: qsTr("(addr=FF → any  fc=FF → any  |  $ADDR $ECHO in reply)")
                            color: root.textMut
                            font.pixelSize: 11
                        }

                        Item { Layout.fillWidth: true }

                        // Toolbar buttons
                        Repeater {
                            model: [
                                { lbl: "+ Add",   act: function() { controller.ruleModel.addRule() } },
                                { lbl: "↑",       act: function() { if (ruleList.currentIndex >= 0) controller.ruleModel.moveRuleUp(ruleList.currentIndex) } },
                                { lbl: "↓",       act: function() { if (ruleList.currentIndex >= 0) controller.ruleModel.moveRuleDown(ruleList.currentIndex) } },
                                { lbl: "− Del",   act: function() { if (ruleList.currentIndex >= 0) controller.ruleModel.removeRule(ruleList.currentIndex) } },
                            ]
                            delegate: Button {
                                required property var modelData
                                text: modelData.lbl
                                implicitHeight: 22
                                implicitWidth: text.length <= 1 ? 28 : 64
                                background: Rectangle { color: root.border; radius: 3 }
                                contentItem: Text {
                                    text: parent.text
                                    color: root.textPrim
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: modelData.act()
                            }
                        }

                        // Save / Load
                        Button {
                            text: qsTr("Save")
                            implicitHeight: 22; implicitWidth: 50
                            background: Rectangle { color: "#313150"; radius: 3 }
                            contentItem: Text {
                                text: "Save"; color: root.accent
                                font.pixelSize: 12
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: controller.saveRules("rules.json")
                        }
                        Button {
                            text: qsTr("Load")
                            implicitHeight: 22; implicitWidth: 50
                            background: Rectangle { color: "#313150"; radius: 3 }
                            contentItem: Text {
                                text: "Load"; color: root.accent
                                font.pixelSize: 12
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: controller.loadRules("rules.json")
                        }
                    }
                }

                // Column header labels
                Rectangle {
                    Layout.fillWidth: true
                    height: 20
                    color: "#25253a"
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        spacing: 0
                        Repeater {
                            model: [
                                { hdr: "En",      w: 30   },
                                { hdr: "Addr",    w: 50   },
                                { hdr: "FC",      w: 50   },
                                { hdr: "Reg",     w: 60   },
                                { hdr: "Qty",     w: 60   },
                                { hdr: "Send",    w: 30   },
                                { hdr: "Match Data", w: -1 },
                                { hdr: "Act",     w: 70   },
                                { hdr: "Reply (hex / $ADDR $ECHO)", w: -1 },
                                { hdr: "Description", w: 70 },
                            ]
                            delegate: Text {
                                required property var modelData
                                width:  modelData.w > 0 ? modelData.w : (parent.width - 30 - 50 - 50 - 60 - 60 - 30 - 70 - 70 - 8) / 2
                                height: 20
                                text:   modelData.hdr
                                color:  root.textMut
                                font.pixelSize: 11
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                }

                // Rule rows
                ListView {
                    id: ruleList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: controller.ruleModel
                    clip: true
                    currentIndex: -1
                    ScrollBar.vertical: ScrollBar {}

                    delegate: Rectangle {
                        id: ruleRow
                        required property int   index
                        required property bool  enabled
                        required property int   slaveAddr
                        required property int   funcCode
                        required property int   regAddr
                        required property int   regQty
                        required property string matchData
                        required property int   action
                        required property string replyHex
                        required property string description

                        width: ruleList.width
                        height: 32
                        color: ruleList.currentIndex === index
                               ? "#313150"
                               : (index % 2 === 0 ? root.surface : "#252540")

                        MouseArea {
                            anchors.fill: parent
                            onClicked: ruleList.currentIndex = ruleRow.index
                        }

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            spacing: 0

                            // Enable checkbox
                            CheckBox {
                                width: 30; height: parent.height
                                checked: ruleRow.enabled
                                onToggled: controller.ruleModel.setRuleField(
                                    ruleRow.index, "enabled", checked)
                                indicator: Rectangle {
                                    width: 16; height: 16
                                    anchors.centerIn: parent
                                    radius: 3
                                    color: parent.checked ? root.ok : root.bg
                                    border.color: root.border
                                    Text {
                                        anchors.centerIn: parent
                                        text: "✓"
                                        color: "#1e1e2e"
                                        font.pixelSize: 12
                                        visible: parent.parent.checked
                                    }
                                }
                            }

                            // Addr field
                            TextField {
                                width: 50; height: parent.height
                                text: ruleRow.slaveAddr === 0xFF ? "FF" : ruleRow.slaveAddr.toString(16).toUpperCase().padStart(2,'0')
                                color: root.textPrim
                                font.family: "Monospace"; font.pixelSize: 13
                                background: Rectangle { color: "transparent" }
                                placeholderText: "FF"
                                onEditingFinished: {
                                    var v = parseInt(text, 16)
                                    if (!isNaN(v)) controller.ruleModel.setRuleField(ruleRow.index, "slaveAddr", v & 0xFF)
                                }
                            }

                            // FC field
                            TextField {
                                width: 50; height: parent.height
                                text: ruleRow.funcCode === 0xFF ? "FF" : ruleRow.funcCode.toString(16).toUpperCase().padStart(2,'0')
                                color: root.textPrim
                                font.family: "Monospace"; font.pixelSize: 13
                                background: Rectangle { color: "transparent" }
                                placeholderText: "FF"
                                onEditingFinished: {
                                    var v = parseInt(text, 16)
                                    if (!isNaN(v)) controller.ruleModel.setRuleField(ruleRow.index, "funcCode", v & 0xFF)
                                }
                            }

                            // Reg field
                            TextField {
                                width: 60; height: parent.height
                                text: ruleRow.regAddr === 0xFFFF ? "FFFF" : ruleRow.regAddr.toString(16).toUpperCase().padStart(4,'0')
                                color: root.textPrim
                                font.family: "Monospace"; font.pixelSize: 13
                                background: Rectangle { color: "transparent" }
                                placeholderText: "FFFF"
                                onEditingFinished: {
                                    var v = parseInt(text, 16)
                                    if (!isNaN(v)) controller.ruleModel.setRuleField(ruleRow.index, "regAddr", v & 0xFFFF)
                                }
                            }

                            // Qty field
                            TextField {
                                width: 60; height: parent.height
                                text: ruleRow.regQty.toString(16).toUpperCase().padStart(4,'0')
                                color: root.textPrim
                                font.family: "Monospace"; font.pixelSize: 13
                                background: Rectangle { color: "transparent" }
                                placeholderText: "FFFF"
                                onEditingFinished: {
                                    var v = parseInt(text, 16)
                                    if (!isNaN(v)) controller.ruleModel.setRuleField(ruleRow.index, "regQty", v & 0xFFFF)
                                }
                            }

                            // Manual Send button
                            Button {
                                width: 30; height: parent.height - 4
                                anchors.verticalCenter: parent.verticalCenter
                                text: "▶"
                                font.pixelSize: 10
                                flat: true
                                enabled: controller.connected
                                onClicked: controller.sendRuleManual(ruleRow.index)
                                background: Rectangle { color: "transparent" }
                                palette.buttonText: parent.enabled ? root.ok : root.textMut
                            }

                            // Match Data field
                            TextField {
                                width: (parent.width - 420 - 8) / 2
                                height: parent.height
                                text: ruleRow.matchData
                                color: "#f1fa8c"
                                font.family: "Monospace"; font.pixelSize: 13
                                background: Rectangle { color: "transparent" }
                                placeholderText: "(hex)"
                                onEditingFinished: controller.ruleModel.setRuleField(ruleRow.index, "matchData", text)
                            }

                            // Rule Action
                            ComboBox {
                                width: 70; height: parent.height - 4
                                anchors.verticalCenter: parent.verticalCenter
                                model: ["Reply", "Ignore"]
                                currentIndex: ruleRow.action
                                onActivated: (idx) => controller.ruleModel.setRuleField(ruleRow.index, "action", idx)
                                flat: true
                                contentItem: Text {
                                    text: parent.displayText
                                    font.pixelSize: 11
                                    color: parent.currentIndex === 1 ? root.border : root.ok
                                    verticalAlignment: Text.AlignVCenter
                                    horizontalAlignment: Text.AlignHCenter
                                }
                                background: Rectangle { color: "transparent" }
                            }

                            // Reply hex
                            TextField {
                                width: (parent.width - 420 - 8) / 2
                                height: parent.height
                                text: ruleRow.replyHex
                                color: ruleRow.action === 1 ? root.textMut : root.ok
                                opacity: ruleRow.action === 1 ? 0.3 : 1.0
                                enabled: ruleRow.action === 0
                                font.family: "Monospace"; font.pixelSize: 13
                                background: Rectangle { color: "transparent" }
                                placeholderText: ruleRow.action === 1 ? "—" : "$ADDR $ECHO"
                                onEditingFinished: controller.ruleModel.setRuleField(ruleRow.index, "replyHex", text)
                            }

                            // Description
                            TextField {
                                width: 70; height: parent.height
                                text: ruleRow.description
                                color: root.textMut
                                font.pixelSize: 12
                                background: Rectangle { color: "transparent" }
                                placeholderText: "label…"
                                onEditingFinished: controller.ruleModel.setRuleField(ruleRow.index, "description", text)
                            }
                        }
                    }
                }
            }
        }
    }
}
