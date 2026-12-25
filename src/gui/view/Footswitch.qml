import QtQuick

// A big rubberised switch: a flat upper face with the logo in a groove, then a lip.
Item {
    id: footswitch
    signal pressed
    width: 332; height: 230

    Canvas {
        anchors.fill: parent
        onPaint: {
            const g = getContext("2d")
            g.reset()
            const shape = (o) => {
                g.beginPath()
                g.moveTo(8 - o, 206); g.quadraticCurveTo(20 - o, 92, 38 - o, 44)
                g.quadraticCurveTo(54 - o, 8 - o, 98, 8 - o); g.lineTo(236, 8 - o)
                g.quadraticCurveTo(280 + o, 8 - o, 294 + o, 44); g.quadraticCurveTo(314 + o, 98, 324 + o, 206)
                g.quadraticCurveTo(325 + o, 220 + o, 310, 220 + o); g.lineTo(22, 220 + o)
                g.quadraticCurveTo(6 - o, 220 + o, 8 - o, 206); g.closePath()
            }
            shape(6); g.fillStyle = "#0b061d"; g.fill()                    // the cut-out in the body
            shape(6); g.lineWidth = 2; g.strokeStyle = "#8a74dc"; g.stroke()
        }
    }
    Canvas {
        id: cap
        width: parent.width; height: parent.height
        y: area.pressed ? 4 : 0
        scale: area.pressed ? 0.985 : 1
        Behavior on scale { NumberAnimation { duration: 60 } }
        onPaint: {
            const g = getContext("2d")
            g.reset()
            g.beginPath()
            g.moveTo(8, 206); g.quadraticCurveTo(20, 92, 38, 44); g.quadraticCurveTo(54, 8, 98, 8); g.lineTo(236, 8)
            g.quadraticCurveTo(280, 8, 294, 44); g.quadraticCurveTo(314, 98, 324, 206)
            g.quadraticCurveTo(325, 220, 310, 220); g.lineTo(22, 220); g.quadraticCurveTo(6, 220, 8, 206); g.closePath()
            const l = g.createLinearGradient(0, 8, 0, 220)
            for (const s of [[0, "#4d5055"], [0.06, "#3a3c41"], [0.32, "#2b2d31"], [0.6, "#303237"], [0.68, "#4c4f55"], [0.8, "#43464b"], [0.93, "#26282c"], [1, "#101114"]])
                l.addColorStop(s[0], s[1])
            g.fillStyle = l; g.fill(); g.save(); g.clip()
            for (let i = 0; i < 2600; ++i) {
                g.fillStyle = Math.random() < 0.5 ? "#14ffffff" : "#30000000"
                g.fillRect(Math.random() * 332, Math.random() * 224, 1.5, 1.5)
            }
            // the groove
            g.beginPath(); g.moveTo(0, 77); g.lineTo(232, 77); g.quadraticCurveTo(264, 80, 266, 107)
            g.quadraticCurveTo(264, 134, 232, 137); g.lineTo(0, 137); g.closePath()
            const d = g.createLinearGradient(0, 77, 0, 137)
            d.addColorStop(0, "#08090a"); d.addColorStop(0.5, "#191a1d"); d.addColorStop(1, "#26282c")
            g.fillStyle = d; g.fill(); g.lineWidth = 1.5; g.strokeStyle = "#5c5f66"; g.stroke()
            g.restore()
        }
        Wordmark { x: 34; y: 90; size: 31 }
    }
    MouseArea { id: area; objectName: footswitch.objectName + "Area"; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onPressed: footswitch.pressed() }
}
