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
    property Menu copyMenu: null

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (point) => {
            if (!readerText.copyMenu)
                readerText.copyMenu = menuComponent.createObject(readerText)
            readerText.copyMenu.popup(point.position)
        }
    }

    // Every block of text has its own menu, so each is made on its first right click.
    Component {
        id: menuComponent
        Menu {
            objectName: "copyMenu"
            MenuItem {
                objectName: "copyAction"
                text: qsTr("Copy")
                enabled: readerText.selectedText.length > 0
                onTriggered: readerText.copySelection()
            }
        }
    }
}
