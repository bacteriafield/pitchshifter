import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control
    property bool primary: false
    leftPadding: 16; rightPadding: 16
    implicitHeight: 34
    contentItem: Text {
        text: control.text; color: "#f2f0f8"; font.pixelSize: 14
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: 5
        color: control.primary ? (control.down ? "#4b31a8" : control.hovered ? "#6f55d6" : "#5f45c4")
                               : (control.down ? "#24232b" : control.hovered ? "#3d3b48" : "#312f3a")
        border { color: control.activeFocus ? "#b9a8ff" : "#55526a"; width: 1 }
    }
}
