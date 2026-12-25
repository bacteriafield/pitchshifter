import QtQuick

// SELECT and STORE: the small slanted buttons at the ends of the knob tray.
Item {
    id: button
    property bool mirrored: false
    signal clicked
    width: 86; height: 48

    Canvas {
        anchors.fill: parent
        property bool down: area.pressed
        onDownChanged: requestPaint()
        onPaint: {
            const g = getContext("2d")
            g.reset()
            if (button.mirrored) { g.translate(width, 0); g.scale(-1, 1) }
            const shape = (dy) => {
                g.beginPath(); g.moveTo(5, 3 + dy); g.lineTo(78, 17 + dy); g.quadraticCurveTo(83, 18 + dy, 82, 23 + dy)
                g.lineTo(79, 39 + dy); g.quadraticCurveTo(78, 44 + dy, 73, 43 + dy); g.lineTo(5, 28 + dy); g.closePath()
            }
            shape(2); g.fillStyle = "#0a0616"; g.fill()
            shape(down ? 1.5 : 0)
            const l = g.createLinearGradient(0, 0, 0, 44)
            l.addColorStop(0, down ? "#2c2c31" : "#5a5a62"); l.addColorStop(0.4, "#34343a"); l.addColorStop(1, "#1a1a1e")
            g.fillStyle = l; g.fill()
            g.lineWidth = 1.5; g.strokeStyle = "#0a0a0c"; g.stroke()
        }
    }
    MouseArea { id: area; objectName: button.objectName + "Area"; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: button.clicked() }
}
