import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1140
    height: 800
    minimumWidth: 650
    minimumHeight: 440
    visible: true
    title: qsTr("Ferris Step")
    onClosing: backend.runner.stop()
    color: theme.background
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.locale(translator.language).textDirection === Qt.RightToLeft
    readonly property bool hasCourse: backend.titles.length > 0
    readonly property bool readerShortcuts: !help.visible && !example.editing && !example.selectingFile
    readonly property bool isQuiz: hasCourse && backend.page >= backend.readingPages
    readonly property int small: Math.max(13, theme.textSize - 3)
    readonly property int sideMargin: width < 800 ? 18 : 36
    readonly property int location: backend.lesson * 1000 + backend.page
    onLocationChanged: if (scroll) scroll.contentY = 0

    function scrollByScreen(direction) {
        scroll.contentY = Math.max(0, Math.min(scroll.contentHeight - scroll.height,
                                    scroll.contentY + direction * scroll.height * 0.82))
    }
    function nextLabel() {
        if (!isQuiz)
            return backend.page + 1 === backend.readingPages ? qsTr("Start quiz") : qsTr("Next page")
        if (!backend.checked) return qsTr("Check answer")
        if (!backend.correct) return qsTr("Try again")
        if (backend.page + 1 < backend.readingPages + backend.questionCount) return qsTr("Next question")
        if (!backend.completed.includes(backend.titles[backend.lesson])) return qsTr("Continue quiz")
        return backend.lesson + 1 === backend.titles.length ? qsTr("Review lesson") : qsTr("Next lesson")
    }

    Shortcut { sequence: "?"; enabled: !example.editing; onActivated: help.visible ? help.close() : help.open() }
    Shortcut { sequence: "Q"; enabled: !example.editing; onActivated: win.close() }
    Shortcut { sequence: "J"; enabled: win.readerShortcuts; onActivated: backend.openLesson(backend.lesson + 1) }
    Shortcut { sequence: "Down"; enabled: win.readerShortcuts; onActivated: backend.openLesson(backend.lesson + 1) }
    Shortcut { sequence: "K"; enabled: win.readerShortcuts; onActivated: backend.openLesson(backend.lesson - 1) }
    Shortcut { sequence: "Up"; enabled: win.readerShortcuts; onActivated: backend.openLesson(backend.lesson - 1) }
    Shortcut { sequence: "N"; enabled: win.readerShortcuts; onActivated: backend.openPage(backend.page + 1) }
    Shortcut { sequence: "P"; enabled: win.readerShortcuts; onActivated: backend.openPage(backend.page - 1) }
    Shortcut { sequence: "PgDown"; enabled: win.readerShortcuts; onActivated: win.scrollByScreen(1) }
    Shortcut { sequence: "PgUp"; enabled: win.readerShortcuts; onActivated: win.scrollByScreen(-1) }
    Shortcut { sequence: "Space"; enabled: win.readerShortcuts; onActivated: backend.advance() }
    Shortcut { sequence: "Ctrl+R"; enabled: !help.visible; onActivated: backend.runExample() }
    Shortcut { sequence: "1"; enabled: win.readerShortcuts && win.isQuiz; onActivated: backend.choose(0) }
    Shortcut { sequence: "2"; enabled: win.readerShortcuts && win.isQuiz; onActivated: backend.choose(1) }
    Shortcut { sequence: "3"; enabled: win.readerShortcuts && win.isQuiz; onActivated: backend.choose(2) }
    Shortcut { sequence: "4"; enabled: win.readerShortcuts && win.isQuiz; onActivated: backend.choose(3) }

    component ReadingBlocks: Repeater {
        delegate: Item {
            required property var modelData
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            implicitHeight: block.implicitHeight
            Rectangle {
                anchors.fill: parent
                visible: parent.modelData.trap
                color: Qt.alpha(theme.accent, 0.1)
                border.color: Qt.alpha(theme.accent, 0.55)
                radius: theme.radius
            }
            SelectableText {
                id: block
                objectName: "readingBlock"
                anchors.fill: parent
                text: parent.modelData.text
                textFormat: TextEdit.MarkdownText
                font.pixelSize: Math.max(17, theme.textSize + 1)
                padding: parent.modelData.trap ? 16 : 0
            }
        }
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true
        RowLayout {
            anchors.fill: parent
            spacing: 0
            CourseRail { Layout.preferredWidth: win.width < 800 ? 174 : 238; Layout.fillHeight: true }
            Rectangle { implicitWidth: 1; Layout.fillHeight: true; color: Qt.alpha(theme.foreground, 0.16) }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 74
                    Layout.leftMargin: win.sideMargin
                    Layout.rightMargin: win.sideMargin
                    spacing: 12
                    Label {
                        text: qsTr("Lesson %1").arg(String(backend.lesson).padStart(2, "0"))
                        color: theme.accent
                        font.bold: true
                        font.pixelSize: win.small
                    }
                    Rectangle { implicitWidth: 1; implicitHeight: 18; color: Qt.alpha(theme.foreground, 0.25) }
                    Label {
                        Layout.fillWidth: true
                        text: backend.titles[backend.lesson] || ""
                        elide: Text.ElideRight
                        font.pixelSize: win.small
                    }
                    ReaderButton {
                        objectName: "stopExample"
                        compact: true
                        visible: backend.runner.busy
                        text: qsTr("Stop")
                        onClicked: backend.runner.stop()
                    }
                    ReaderButton {
                        compact: true
                        text: "?"
                        Accessible.name: qsTr("Keyboard shortcuts")
                        onClicked: help.open()
                    }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Qt.alpha(theme.foreground, 0.12) }
                Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: backend.courseError ? qsTr("Could not load lesson data: %1").arg(backend.courseError)
                        : backend.progressError ? qsTr("Could not read or save progress: %1").arg(backend.progressError)
                        : backend.reading.cargo
                          ? (!backend.runner.cargoAvailable ? qsTr("Cargo is missing. Install Rust with Cargo to run this project.") : "")
                          : (!backend.runner.available ? qsTr("rustc is missing. Install Rust to run the examples.") : "")
                    wrapMode: Text.Wrap
                    padding: 10
                    font.bold: true
                    background: Rectangle { color: Qt.alpha(theme.colors.red, 0.16) }
                }
                Flickable {
                    id: scroll
                    objectName: "readingScroll"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: width
                    contentHeight: article.implicitHeight + 56
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    ColumnLayout {
                        id: article
                        width: Math.min(840, scroll.width - 2 * win.sideMargin)
                        x: (scroll.width - width) / 2
                        y: 24
                        spacing: 16
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            Label {
                                text: win.isQuiz ? qsTr("Question %1 of %2").arg(backend.page - backend.readingPages + 1).arg(backend.questionCount)
                                     : qsTr("Reading %1 of %2").arg(backend.page + 1).arg(backend.readingPages)
                                font.pixelSize: win.small
                                color: theme.accent
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }
                            ReaderButton {
                                compact: true
                                visible: win.hasCourse && !win.isQuiz
                                text: qsTr("Quiz")
                                onClicked: backend.openPage(backend.readingPages)
                            }
                        }
                        SelectableText {
                            objectName: "pageTitle"
                            Layout.fillWidth: true
                            text: win.isQuiz ? backend.question.prompt || "" : backend.reading.title || ""
                            font.pixelSize: win.isQuiz ? Math.max(22, theme.textSize + 7) : Math.max(28, theme.textSize + 12)
                            font.bold: true
                        }
                        ReadingBlocks { model: backend.reading.before || [] }
                        ExamplePanel { id: example; Layout.fillWidth: true; visible: !!backend.reading.code || cargo || exercise }
                        ReadingBlocks { model: backend.reading.after || [] }
                        QuizPane { Layout.fillWidth: true; visible: win.isQuiz }
                    }
                }
                Connections {
                    target: backend.runner
                    function onChanged() {
                        if (!example.hasOutput || !example.visible) return
                        Qt.callLater(function() {
                            if (example.hasOutput && example.visible)
                                scroll.contentY = Math.max(0, Math.min(scroll.contentHeight - scroll.height,
                                    article.y + example.y + example.outputTop - 18))
                        })
                    }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Qt.alpha(theme.foreground, 0.15) }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: win.sideMargin
                    Layout.rightMargin: win.sideMargin
                    Layout.topMargin: 12
                    Layout.bottomMargin: 12
                    ReaderButton { text: qsTr("Previous"); enabled: backend.page > 0; onClicked: backend.openPage(backend.page - 1) }
                    Item { Layout.fillWidth: true }
                    ReaderButton {
                        objectName: "primaryButton"
                        primary: true
                        text: win.nextLabel()
                        enabled: win.hasCourse && (!win.isQuiz || backend.selected >= 0)
                        onClicked: backend.advance()
                    }
                }
            }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        width: Math.min(490, win.width - 40)
        Overlay.modal: Rectangle { color: Qt.alpha(theme.colors.darker_background || theme.background, 0.8) }
        modal: true
        focus: true
        padding: 22
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle { color: theme.background; border.color: theme.accent; radius: theme.radius }
        contentItem: ColumnLayout {
            spacing: 9
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true
            RowLayout {
                Layout.fillWidth: true
                Label { Layout.fillWidth: true; text: qsTr("Keyboard shortcuts"); font.bold: true; font.pixelSize: 23 }
                ReaderButton { compact: true; text: qsTr("Close"); onClicked: help.close() }
            }
            Repeater {
                model: [
                    ["J / ↓", qsTr("Next lesson")], ["K / ↑", qsTr("Previous lesson")],
                    ["N / P", qsTr("Next / previous page")], ["PgDn / PgUp", qsTr("Scroll the page")],
                    ["1 – 4", qsTr("Select an answer")], ["Space", qsTr("Check answer or continue")],
                    ["Ctrl+R", qsTr("Run the example or check the exercise")], ["Ctrl+C", qsTr("Copy selected text")],
                    ["? / Esc", qsTr("Toggle or close shortcuts / leave the editor")], ["Q", qsTr("Quit")]
                ]
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Label { Layout.preferredWidth: 124; text: modelData[0]; font.family: "monospace"; color: theme.accent }
                    Label { Layout.fillWidth: true; text: modelData[1]; wrapMode: Text.Wrap }
                }
            }
        }
    }
}
