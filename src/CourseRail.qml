import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: rail
    clip: true
    color: theme.colors.dark_background || theme.background
    readonly property int small: Math.max(12, theme.textSize - 4)
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 20
            spacing: 11
            Rectangle {
                Layout.preferredWidth: 35
                Layout.preferredHeight: 35
                color: theme.accent
                radius: Math.min(4, theme.radius)
                Repeater {
                    model: [17, 12, 6]
                    Rectangle {
                        required property int index
                        required property int modelData
                        x: 9
                        y: 9 + index * 7
                        width: modelData
                        height: 4
                        color: theme.accentForeground
                    }
                }
            }
            Label { text: qsTr("Ferris Step"); font.pixelSize: 26; font.weight: Font.Bold; font.letterSpacing: -1 }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Qt.alpha(theme.foreground, 0.12) }
        Label {
            Layout.margins: 16
            Layout.bottomMargin: 10
            text: qsTr("Course outline")
            font.pixelSize: rail.small
            font.bold: true
            color: Qt.alpha(theme.foreground, 0.8)
        }
        ListView {
            id: list
            Layout.minimumWidth: 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 8
            Layout.rightMargin: 6
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: backend.titles
            currentIndex: backend.lesson
            highlightMoveDuration: 0
            ScrollBar.vertical: ScrollBar {}
            delegate: ItemDelegate {
                id: row
                required property int index
                required property string modelData
                readonly property bool active: index === backend.lesson
                readonly property bool done: backend.completed.includes(modelData)
                width: list.width - 6
                height: Math.max(37, title.implicitHeight + 12)
                leftPadding: 10
                rightPadding: 5
                onClicked: backend.openLesson(index)
                Accessible.name: modelData
                contentItem: RowLayout {
                    spacing: 8
                    Label {
                        Layout.preferredWidth: 26
                        text: row.done ? "✓" : String(row.index).padStart(2, "0")
                        color: row.active || row.done ? theme.accent : Qt.alpha(theme.foreground, 0.7)
                        font.family: "monospace"
                        font.pixelSize: rail.small
                    }
                    Label {
                        id: title
                        Layout.fillWidth: true
                        text: row.modelData.split("：")[row.index === 0 || row.index === backend.titles.length - 1 ? 1 : 0] || row.modelData
                        color: row.active ? theme.accent : theme.foreground
                        font.pixelSize: Math.max(14, theme.textSize - 2)
                        font.bold: row.active
                        elide: Text.ElideRight
                    }
                }
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: modelData
                background: Rectangle {
                    radius: Math.min(4, theme.radius)
                    color: row.active ? Qt.alpha(theme.accent, 0.14) :
                           row.hovered ? Qt.alpha(theme.foreground, 0.06) : "transparent"
                    Rectangle { visible: row.active; width: 3; height: parent.height; color: theme.accent }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 16
            spacing: 8
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("%1 / %2 lessons complete").arg(backend.completed.length).arg(backend.titles.length)
                font.pixelSize: rail.small
                color: theme.foreground
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 4
                color: Qt.alpha(theme.foreground, 0.15)
                Rectangle {
                    height: parent.height
                    width: parent.width * backend.completed.length / Math.max(1, backend.titles.length)
                    color: theme.accent
                }
            }
        }
    }
}
