import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

Button {
    id: control
    property bool primary: false
    property bool compact: false
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    leftPadding: compact ? 10 : 18
    rightPadding: leftPadding
    topInset: 0
    bottomInset: 0
    topPadding: compact ? 5 : 8
    bottomPadding: topPadding
    implicitHeight: Math.max(compact ? 30 : 38, implicitContentHeight + topPadding + bottomPadding)
    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    Material.roundedScale: theme.radius
    opacity: enabled ? 1 : 0.45
    contentItem: Text {
        text: control.text
        font.pixelSize: Math.max(13, theme.textSize - 2)
        font.weight: Font.DemiBold
        color: control.primary ? theme.accentForeground : theme.foreground
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Math.min(4, theme.radius)
        color: control.primary ? theme.accent : Qt.alpha(theme.foreground, control.hovered ? 0.15 : 0.055)
        border.color: control.primary ? theme.accent : Qt.alpha(theme.foreground, 0.2)
    }
}
