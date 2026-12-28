import QtQuick

// The raised logo on the switches and the pedal: a block of dots and the name.
Item {
    id: mark
    property real size: 30
    implicitWidth: dots.width + 8 + name.width
    implicitHeight: size

    Grid {
        id: dots
        anchors.verticalCenter: parent.verticalCenter
        columns: 4
        spacing: mark.size * 0.09
        Repeater {
            model: 12
            Rectangle {
                width: mark.size * (0.1 + 0.045 * (index % 4))
                height: mark.size * 0.2
                color: "#e4e4e6"
            }
        }
    }
    Text {
        id: name
        anchors { left: dots.right; leftMargin: 8; verticalCenter: parent.verticalCenter }
        text: "PitchShifter"
        color: "#f1f1f3"
        style: Text.Raised
        styleColor: "#000000"
        font { family: "Liberation Sans"; pixelSize: mark.size; bold: true; letterSpacing: -mark.size * 0.03 }
    }
}
