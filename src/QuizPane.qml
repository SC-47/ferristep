import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: quiz
    spacing: 12
    Repeater {
        model: backend.question.options || []
        delegate: ItemDelegate {
            id: option
            required property string modelData
            required property int index
            readonly property bool selected: index === backend.selected
            Layout.fillWidth: true
            implicitHeight: optionRow.implicitHeight + 24
            leftPadding: 16
            rightPadding: 16
            onClicked: backend.choose(index)
            Accessible.name: modelData
            contentItem: RowLayout {
                id: optionRow
                spacing: 14
                Label {
                    text: String(option.index + 1)
                    font.family: "monospace"
                    font.bold: true
                    font.pixelSize: Math.max(14, theme.textSize - 2)
                    color: option.selected ? theme.accent : Qt.alpha(theme.foreground, 0.7)
                }
                Label {
                    Layout.fillWidth: true
                    text: option.modelData
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    font.pixelSize: Math.max(16, theme.textSize)
                }
            }
            background: Rectangle {
                radius: theme.radius
                color: option.selected ? Qt.alpha(theme.accent, 0.12) : Qt.alpha(theme.foreground, option.hovered ? 0.08 : 0.035)
                border.color: option.selected ? theme.accent : Qt.alpha(theme.foreground, 0.2)
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        visible: backend.checked
        radius: theme.radius
        color: Qt.alpha(theme.foreground, 0.065)
        implicitHeight: feedback.implicitHeight + 32
        ColumnLayout {
            id: feedback
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 16
            y: 16
            spacing: 8
            Label { text: backend.correct ? qsTr("Correct") : qsTr("Try another answer"); color: theme.accent; font.bold: true }
            Label {
                Layout.fillWidth: true
                text: backend.question.explanation || ""
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                font.pixelSize: Math.max(16, theme.textSize)
            }
        }
    }
}
