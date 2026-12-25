import QtQuick

// The treadle. Drag it: up is the toe, down the heel. It rocks as it moves.
Item {
    id: pedal
    width: 390; height: 915

    Rectangle {   // what the raised end leaves in shadow
        x: 4; y: 8; width: 386; height: 912; radius: 16; color: "#90060214"
    }

    Item {
        id: treadle
        anchors.fill: parent
        transform: Rotation {
            origin { x: 195; y: 470 }
            axis { x: 1; y: 0; z: 0 }
            angle: (panel.pedal - 0.5) * 15
            Behavior on angle { NumberAnimation { duration: 60 } }
        }

        Canvas {
            anchors.fill: parent
            onPaint: {
                const g = getContext("2d")
                g.reset()
                const l = (x1, y1, x2, y2, stops) => {
                    const v = g.createLinearGradient(x1, y1, x2, y2)
                    for (const s of stops) v.addColorStop(s[0], s[1])
                    return v
                }
                // the metal
                g.beginPath()
                g.moveTo(14, 1); g.lineTo(376, 1); g.quadraticCurveTo(388, 1, 388, 14); g.lineTo(389, 900)
                g.quadraticCurveTo(389, 914, 376, 914); g.lineTo(12, 914); g.quadraticCurveTo(1, 914, 1, 900)
                g.lineTo(1, 14); g.quadraticCurveTo(1, 1, 14, 1); g.closePath()
                g.fillStyle = l(0, 0, 0, 915, [[0, "#704ac0"], [0.02, "#4d2693"], [0.38, "#512a9c"], [0.44, "#613baf"], [0.5, "#48218d"], [0.94, "#532d9f"], [0.965, "#8b68d1"], [0.985, "#411c84"], [1, "#260749"]])
                g.fill()
                g.save(); g.clip()
                for (let i = 0; i < 2500; ++i) {
                    g.fillStyle = Qt.rgba(0.8, 0.72, 1, 0.05 + 0.2 * Math.random())
                    g.fillRect(Math.random() * 390, Math.random() * 915, 1.4, 1.4)
                }
                g.restore()

                // the two rubber pads, cut around the logo's tongue
                const pads = [() => {
                    g.beginPath(); g.moveTo(22, 12); g.lineTo(364, 12); g.quadraticCurveTo(374, 12, 374, 24); g.lineTo(374, 366)
                    g.quadraticCurveTo(374, 382, 358, 380); g.quadraticCurveTo(344, 378, 334, 364)
                    g.quadraticCurveTo(318, 344, 280, 344); g.lineTo(22, 342); g.quadraticCurveTo(12, 342, 12, 330)
                    g.lineTo(12, 24); g.quadraticCurveTo(12, 12, 22, 12); g.closePath()
                }, () => {
                    g.beginPath(); g.moveTo(26, 464); g.lineTo(280, 464); g.quadraticCurveTo(320, 462, 336, 442)
                    g.quadraticCurveTo(348, 426, 364, 427); g.quadraticCurveTo(377, 428, 377, 444); g.lineTo(378, 850)
                    g.quadraticCurveTo(378, 862, 366, 862); g.lineTo(26, 862); g.quadraticCurveTo(14, 862, 14, 850)
                    g.lineTo(14, 476); g.quadraticCurveTo(14, 464, 26, 464); g.closePath()
                }]
                for (const pad of pads) {
                    pad(); g.fillStyle = "#3a3b3f"; g.fill()
                    g.save(); g.clip()
                    // leather grain: short dark creases with a light edge
                    g.lineCap = "round"
                    for (let i = 0; i < 9000; ++i) {
                        const x = Math.random() * 390, y = Math.random() * 870
                        const a = Math.random() * Math.PI, n = 2 + Math.random() * 5
                        const dx = Math.cos(a) * n, dy = Math.sin(a) * n
                        g.lineWidth = 1.6; g.strokeStyle = "#8c17181a"
                        g.beginPath(); g.moveTo(x, y); g.lineTo(x + dx, y + dy); g.stroke()
                        g.lineWidth = 1; g.strokeStyle = "#2ed0d2d8"
                        g.beginPath(); g.moveTo(x - 1, y - 1.5); g.lineTo(x + dx - 1, y + dy - 1.5); g.stroke()
                    }
                    g.restore()
                    pad(); g.lineWidth = 3; g.strokeStyle = "#ab93d4"; g.stroke()
                    pad(); g.lineWidth = 1.2; g.strokeStyle = "#120a30"; g.stroke()
                }

                // the logo's plate
                g.beginPath(); g.moveTo(20, 381); g.lineTo(252, 381); g.quadraticCurveTo(258, 381, 258, 388); g.lineTo(258, 420)
                g.quadraticCurveTo(258, 427, 252, 427); g.lineTo(20, 427); g.closePath()
                g.fillStyle = "#121216"; g.fill(); g.lineWidth = 1.5; g.strokeStyle = "#8060bc"; g.stroke()
            }
            Wordmark { x: 27; y: 388; size: 32 }
        }
    }

    MouseArea {
        objectName: "pedalArea"
        anchors.fill: parent
        cursorShape: Qt.SizeVerCursor
        function move(y) { panel.setPedal(1 - (y - 60) / (height - 120)) }
        onPressed: (m) => move(m.y)
        onPositionChanged: (m) => { if (pressed) move(m.y) }
        onWheel: (w) => panel.setPedal(panel.pedal + (w.angleDelta.y > 0 ? 0.05 : -0.05))
    }
}
