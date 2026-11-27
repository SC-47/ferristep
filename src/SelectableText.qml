import QtQuick
import QtQuick.Controls

TextEdit {
    id: readerText
    readOnly: true
    selectByMouse: true
    textFormat: TextEdit.PlainText
    wrapMode: TextEdit.Wrap
    font.family: ApplicationWindow.window.font.family
    color: theme.foreground
    selectionColor: theme.accent
    selectedTextColor: theme.accentForeground
    property var copySelection: () => readerText.copy()

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (point) => copyMenu.popup(point.position)
    }

    Menu {
        id: copyMenu
        objectName: "copyMenu"
        MenuItem {
            objectName: "copyAction"
            text: qsTr("Copy")
            enabled: readerText.selectedText.length > 0
            onTriggered: readerText.copySelection()
        }
    }
}
