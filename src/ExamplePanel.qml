import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: panel
    spacing: 0
    readonly property real outputTop: outputPanel.y
    readonly property var runner: backend.runner
    readonly property bool cargo: !!backend.reading.cargo
    readonly property bool editable: exercise && (!cargo || backend.projectFileEditable)
    readonly property bool exercise: !!backend.reading.exercise
    readonly property bool selectingFile: fileSelector.visible && fileSelector.activeFocus
    readonly property bool editing: editor.visible && editor.activeFocus
    readonly property string location: backend.lesson + "/" + backend.page
    readonly property bool hasOutput: runner.lesson === backend.lesson && runner.page === backend.page
    readonly property int small: Math.max(13, theme.textSize - 3)
    property bool showSolution: false
    onLocationChanged: {
        showSolution = false
        editor.focus = false
        fileSelector.focus = false
    }
    function statusLabel() {
        switch (runner.status) {
        case "compile": return qsTr("Compiling…")
        case "run": return qsTr("Running…")
        case "stopped": return qsTr("Execution stopped")
        case "done": return exercise ? qsTr("Exercise passed") : qsTr("Program output")
        case "cargoDownload": return qsTr("Cargo could not download dependencies. Check your internet connection and try again.")
        case "projectBusy": return qsTr("This Cargo project is already running in another window.")
        case "rejected": return qsTr("Expected compiler diagnostic")
        case "unexpected": return qsTr("Unexpected compilation success")
        case "timeout": return exercise ? qsTr("Exercise timed out") : qsTr("Example timed out")
        default: return exercise ? qsTr("Exercise failed") : qsTr("Execution failed")
        }
    }

    function explain(item) {
        let sentence
        let detail
        switch (item.kind) {
        case "unusedVariable": detail = qsTr("You gave a value the name %1 but never used it."); break
        case "unusedImport": detail = qsTr("A use line brings in a name that the program never uses."); break
        case "deadCode": detail = qsTr("The program defines something it never uses."); break
        case "unusedMut": detail = qsTr("This variable never changes, so you can remove mut."); break
        case "warning": detail = qsTr("The compiler says: %1"); break
        }
        if (detail)
            sentence = qsTr("Warning: the program can still run. You can come back to this later.")

        if (!sentence) {
            switch (item.kind) {
            case "moved": detail = qsTr("The value was moved. The code tries to use it again from its old place."); break
            case "mutableBorrow": detail = qsTr("Two parts of the code try to borrow the same value to change it at the same time."); break
            case "mixedBorrow": detail = qsTr("The code tries to borrow a value to change it while it is still borrowed for reading, or the other way around."); break
            case "borrowedTooLong": detail = qsTr("The value is dropped before the last use of the reference. Follow the borrow, the drop, and the later use below."); break
            case "types": detail = qsTr("The value is a different kind of data from what this line expects. Look for expected and found below."); break
            case "missingName": detail = qsTr("Rust cannot find this name here. Check its spelling and where it was defined."); break
            case "immutableAssignment": detail = qsTr("This variable was already given a value and was declared without mut, so it cannot be assigned again."); break
            case "unknownError": detail = qsTr("You can look up rustc --explain %1."); break
            }
            if (detail || item.kind === "error")
                sentence = qsTr("Error: compilation failed. Fix this before the program can run.")
        }

        if (!sentence) {
            switch (item.kind) {
            case "location": sentence = qsTr("Look at line %1, character %2."); break
            case "hiddenLocation": sentence = qsTr("This happened in the exercise’s hidden check."); break
            case "fileLocation": sentence = qsTr("Look in %1 at line %2, character %3."); break
            case "todo": sentence = qsTr("The program stopped at todo!(). Replace todo!() with your own code."); break
            case "assertion": sentence = qsTr("A check failed. Your code gave %1, and the exercise expected %2."); break
            case "panic": sentence = qsTr("The program stopped partway through (panic): %1"); break
            case "cargoTestCounts": sentence = qsTr("Cargo test results: %1 passed, %2 failed."); break
            case "cargoTestFailed": sentence = qsTr("The test named %1 failed. Look for its details under failures in the output."); break
            case "passed": sentence = qsTr("All exercise checks passed."); break
            case "finished": sentence = qsTr("The program ran to the end."); break
            }
        }

        return (detail ? sentence + " " + detail : sentence)
            .replace(/%([1-3])/g, (_, index) => item.values[Number(index) - 1])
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
                text: panel.exercise ? qsTr("Try it yourself") : panel.cargo ? qsTr("Cargo project") : "main.rs"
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
                visible: panel.exercise && (!panel.cargo || panel.editable)
                text: panel.showSolution ? qsTr("Hide solution") : qsTr("Show solution")
                enabled: backend.exerciseSolution.length > 0
                onClicked: panel.showSolution = !panel.showSolution
            }
            ReaderButton {
                compact: true
                primary: panel.exercise
                text: panel.cargo ? (panel.exercise ? qsTr("Run tests") : qsTr("Run · Ctrl+R"))
                                  : (panel.exercise ? qsTr("Run and check") : qsTr("Run · Ctrl+R"))
                enabled: (panel.cargo ? panel.runner.cargoAvailable : panel.runner.available) && !panel.runner.busy
                onClicked: backend.runExample()
            }
        }
    }
    RowLayout {
        visible: panel.cargo
        Layout.fillWidth: true
        Layout.topMargin: 6
        Layout.bottomMargin: 6
        Label { text: qsTr("Project file"); font.pixelSize: panel.small }
        ComboBox {
            id: fileSelector
            objectName: "projectFileSelector"
            Layout.fillWidth: true
            Accessible.name: qsTr("Project file")
            model: backend.projectFiles
            currentIndex: backend.projectFile
            font.family: "monospace"
            font.pixelSize: panel.small
            popup.y: height
            popup.background: Rectangle {
                color: theme.background
                border.color: Qt.alpha(theme.foreground, 0.2)
                radius: theme.radius
            }
            onActivated: index => backend.selectProjectFile(index)
            Keys.onEscapePressed: event => {
                if (popup.visible)
                    event.accepted = false
                else
                    focus = false
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        color: theme.colors.dark_background || Qt.alpha(theme.foreground, 0.045)
        border.color: panel.editing ? theme.accent : Qt.alpha(theme.foreground, 0.13)
        radius: theme.radius
        implicitHeight: (panel.editable ? Math.max(editor.implicitHeight, editor.font.pixelSize * 4)
                                        : program.implicitHeight) + 28
        SelectableText {
            id: program
            objectName: "exampleCode"
            visible: !panel.editable
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 16
            y: 14
            text: panel.cargo ? backend.projectFileText : backend.reading.code || ""
            font.family: "monospace"
            font.pixelSize: panel.small
            wrapMode: TextEdit.WrapAnywhere
        }
        SelectableText {
            id: editor
            objectName: "exerciseEditor"
            visible: panel.editable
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
        Layout.topMargin: panel.cargo ? 8 : 0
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
            Label {
                Layout.fillWidth: true
                text: panel.statusLabel()
                wrapMode: Text.Wrap
                color: panel.cargo && ["error", "cargoDownload", "timeout", "unexpected"].includes(panel.runner.status)
                    ? (theme.colors.red || theme.foreground) : theme.accent
                font.bold: true
                font.pixelSize: panel.small
            }
            ColumnLayout {
                objectName: "outputGuide"
                Layout.fillWidth: true
                visible: panel.runner.guide.length > 0
                spacing: 3
                Label {
                    text: qsTr("How to read this output")
                    font.bold: true
                    font.pixelSize: panel.small
                }
                Repeater {
                    model: panel.runner.guide
                    Label {
                        required property var modelData
                        objectName: "outputExplanation"
                        Layout.fillWidth: true
                        text: panel.explain(modelData)
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        color: theme.foreground
                        font.pixelSize: panel.small
                    }
                }
            }
            Flickable {
                id: outputScroll
                objectName: "exampleOutputScroll"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.topMargin: 6
                visible: output.text.length > 0
                implicitHeight: output.contentHeight + (contentWidth > width ? 12 : 0)
                contentWidth: Math.max(width, output.contentWidth)
                contentHeight: height
                clip: true
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                acceptedButtons: Qt.NoButton
                ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AlwaysOn; visible: outputScroll.contentWidth > outputScroll.width }

                SelectableText {
                    id: output
                    objectName: "exampleOutput"
                    width: outputScroll.contentWidth
                    text: panel.runner.output
                    font.family: "monospace"
                    font.features: { "calt": 0, "liga": 0 }
                    font.pixelSize: panel.small
                    wrapMode: TextEdit.NoWrap
                    horizontalAlignment: TextEdit.AlignLeft
                    copySelection: () => panel.runner.copyOutput(selectionStart, selectionEnd)
                    Keys.onPressed: event => {
                        if (event.matches(StandardKey.Copy)) {
                            copySelection()
                            event.accepted = true
                        }
                    }
                }
                function styleOutput() {
                    panel.runner.styleOutput(output.textDocument, theme.colors.yellow, theme.colors.red)
                }
                Connections {
                    target: panel.runner
                    function onChanged() {
                        outputScroll.contentX = 0
                        Qt.callLater(outputScroll.styleOutput)
                    }
                }
                Connections {
                    target: theme
                    function onChanged() { Qt.callLater(outputScroll.styleOutput) }
                }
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
