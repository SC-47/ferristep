import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: panel
    spacing: 0
    readonly property real outputTop: outputPanel.y
    readonly property var runner: backend.runner
    readonly property bool exercise: !!backend.reading.exercise
    readonly property bool editing: editor.activeFocus
    readonly property string location: backend.lesson + "/" + backend.page
    readonly property bool hasOutput: runner.lesson === backend.lesson && runner.page === backend.page
    readonly property int small: Math.max(13, theme.textSize - 3)
    property bool showSolution: false
    onLocationChanged: {
        showSolution = false
        editor.focus = false
    }
    function statusLabel() {
        switch (runner.status) {
        case "compile": return qsTr("Compiling…")
        case "run": return qsTr("Running…")
        case "done": return exercise ? qsTr("Exercise passed") : qsTr("Program output")
        case "rejected": return qsTr("Expected compiler diagnostic")
        case "unexpected": return qsTr("Unexpected compilation success")
        case "timeout": return exercise ? qsTr("Exercise timed out") : qsTr("Example timed out")
        default: return exercise ? qsTr("Exercise failed") : qsTr("Execution failed")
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
            Label {
                text: panel.exercise ? qsTr("Try it yourself") : "main.rs"
                font.family: panel.exercise ? ApplicationWindow.window.font.family : "monospace"
                font.pixelSize: panel.small
                font.bold: true
            }
            Label {
                visible: panel.exercise && backend.exercisePassed
                text: "✓"
                color: theme.accent
                Accessible.name: qsTr("Exercise passed")
            }
            Label {
                Layout.fillWidth: true
                text: backend.reading.shouldFail ? qsTr("Compile error expected") : ""
                wrapMode: Text.Wrap
                color: theme.foreground
                font.pixelSize: panel.small
            }
            ReaderButton {
                compact: true
                visible: panel.exercise
                text: qsTr("Reset")
                onClicked: backend.resetExercise()
            }
            ReaderButton {
                objectName: "revealSolution"
                compact: true
                visible: panel.exercise
                text: panel.showSolution ? qsTr("Hide solution") : qsTr("Show solution")
                enabled: backend.exerciseSolution.length > 0
                onClicked: panel.showSolution = !panel.showSolution
            }
            ReaderButton {
                compact: true
                primary: panel.exercise
                text: panel.exercise ? qsTr("Run and check") : qsTr("Run · Ctrl+R")
                enabled: panel.runner.available && !panel.runner.busy
                onClicked: backend.runExample()
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        color: theme.colors.dark_background || Qt.alpha(theme.foreground, 0.045)
        border.color: panel.editing ? theme.accent : Qt.alpha(theme.foreground, 0.13)
        radius: theme.radius
        implicitHeight: (panel.exercise ? Math.max(editor.implicitHeight, editor.font.pixelSize * 4)
                                        : program.implicitHeight) + 28
        SelectableText {
            id: program
            objectName: "exampleCode"
            visible: !panel.exercise
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 16
            y: 14
            text: backend.reading.code || ""
            font.family: "monospace"
            font.pixelSize: panel.small
            wrapMode: TextEdit.WrapAnywhere
        }
        SelectableText {
            id: editor
            objectName: "exerciseEditor"
            visible: panel.exercise
            readOnly: false
            activeFocusOnTab: true
            Accessible.name: qsTr("Exercise code")
            anchors.fill: parent
            anchors.margins: 14
            font.family: "monospace"
            font.pixelSize: panel.small
            wrapMode: TextEdit.WrapAnywhere
            text: backend.exerciseCode
            onTextChanged: {
                if (text !== backend.exerciseCode)
                    backend.setExerciseCode(text)
            }
            Keys.onTabPressed: {
                const start = selectionStart
                remove(start, selectionEnd)
                insert(start, "    ")
                cursorPosition = start + 4
            }
            Keys.onEscapePressed: focus = false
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
            SelectableText {
                objectName: "exampleOutput"
                Layout.fillWidth: true
                visible: text.length > 0
                text: panel.runner.output.replace(/\s+$/, "")
                font.family: "monospace"
                font.pixelSize: panel.small
                wrapMode: TextEdit.WrapAnywhere
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        visible: panel.exercise && panel.showSolution && backend.exerciseSolution.length > 0
        color: Qt.alpha(theme.foreground, 0.1)
        radius: theme.radius
        implicitHeight: solution.implicitHeight + 28
        SelectableText {
            id: solution
            objectName: "exerciseSolution"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 16
            y: 14
            text: parent.visible ? backend.exerciseSolution : ""
            font.family: "monospace"
            font.pixelSize: panel.small
            wrapMode: TextEdit.WrapAnywhere
        }
    }
}
