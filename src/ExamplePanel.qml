import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: panel
    spacing: 0
    readonly property real outputTop: outputPanel.y
    readonly property var runner: backend.runner
    readonly property bool hasOutput: runner.lesson === backend.lesson && runner.page === backend.page
    readonly property int small: Math.max(13, theme.textSize - 3)
    function statusLabel() {
        switch (runner.status) {
        case "compile": return qsTr("Compiling…")
        case "run": return qsTr("Running…")
        case "done": return qsTr("Program output")
        case "rejected": return qsTr("Expected compiler diagnostic")
        case "unexpected": return qsTr("Unexpected compilation success")
        case "timeout": return qsTr("Example timed out")
        default: return qsTr("Execution failed")
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: bar.implicitHeight + 14
        color: Qt.alpha(theme.foreground, 0.1)
        radius: theme.radius
        RowLayout {
            id: bar
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 9
            Label { text: "main.rs"; font.family: "monospace"; font.pixelSize: panel.small; font.bold: true }
            Label {
                Layout.fillWidth: true
                text: backend.reading.shouldFail ? qsTr("Compile error expected") : ""
                wrapMode: Text.Wrap
                color: theme.foreground
                font.pixelSize: panel.small
            }
            ReaderButton {
                compact: true
                text: qsTr("Run · Ctrl+R")
                enabled: panel.runner.available && !panel.runner.busy
                onClicked: backend.runExample()
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        color: theme.colors.dark_background || Qt.alpha(theme.foreground, 0.045)
        border.color: Qt.alpha(theme.foreground, 0.13)
        radius: theme.radius
        implicitHeight: program.implicitHeight + 28
        TextEdit {
            id: program
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 16
            y: 14
            text: backend.reading.code || ""
            readOnly: true
            selectByMouse: true
            color: theme.foreground
            selectionColor: theme.accent
            selectedTextColor: theme.accentForeground
            font.family: "monospace"
            font.pixelSize: panel.small
            wrapMode: TextEdit.WrapAnywhere
        }
    }
    Rectangle {
        Layout.fillWidth: true
        id: outputPanel
        visible: panel.hasOutput
        color: Qt.alpha(theme.accent, 0.08)
        radius: theme.radius
        implicitHeight: result.implicitHeight + 28
        ColumnLayout {
            id: result
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 16
            y: 14
            spacing: 6
            Label { text: panel.statusLabel(); color: theme.accent; font.bold: true; font.pixelSize: panel.small }
            TextEdit {
                Layout.fillWidth: true
                visible: text.length > 0
                text: panel.runner.output.replace(/\s+$/, "")
                font.family: "monospace"
                font.pixelSize: panel.small
                color: theme.foreground
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.WrapAnywhere
            }
        }
    }
}
