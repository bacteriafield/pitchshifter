import QtQuick

// The black window: displays, the matrix with its LEDs, and the lists of types.
Item {
    id: face
    property bool storing: false
    readonly property color cream: "#dcd8cc"
    readonly property color ink: "#26262a"

    // Rows lean outwards going down, like the print
    function rowY(r) { return 524 + r * 21.4 }
    function lean(r, top, bottom) { return top + (bottom - top) * r / 7 }

    readonly property var rows: [
        { name: "COMPRESSOR",      cells: ["Comp On/Off", "Type", "Gain"] },
        { name: "MIC PRE / VOICE", cells: ["Voice Type/Off", "Parameter 1", "Parameter 2", "Level"] },
        { name: "EQUALIZER",       cells: ["Bass", "Midrange", "Mid Frequency", "Treble"] },
        { name: "GATE",            cells: ["Gate On/Off", "Threshold"] },
        { name: "EFFECTS",         cells: ["Effects Type/Off", "Parameter 1", "Parameter 2", "Mod Level"] },
        { name: "DELAY",           cells: ["Delay Type/Off", "Delay Time", "Feedback", "Delay Level"] },
        { name: "REVERB",          cells: ["Reverb Type/Off", "Decay", "Damping", "Reverb Level"] },
        { name: "EXPRESSION",      cells: ["Expression Pedal", "Parameter Assign", "Minimum Value", "Maximum Value"] }
    ]
    readonly property var lists: [
        { row: 1, y: 521, h: 58, x: 775, active: panel.voiceType, names: ["Tube Pre", "Overdrive", "Grunge", "Dark Side",
            "Monster", "Chipmunk", "Lunar", "Lo-Fi", "Robot", "Wizard", "Alien", "Telephone"] },
        { row: 4, y: 583, h: 57, x: 786, active: panel.fxType, names: ["Chorus", "Flanger", "Phaser", "Tremolo",
            "Vibrato", "Strobe", "Doubler", "Envelope", "Pixelator", "Detune", "Pitch", "Whammy"] },
        { row: 6, y: 645, h: 41, x: 792, active: panel.reverbType, names: ["Hall", "Plate", "Room", "Chamber",
            "Garage", "Church", "Arena", "Space"] }
    ]

    Canvas {
        id: plate
        x: 90; y: 380; width: 990; height: 370
        property int row: panel.row
        onRowChanged: requestPaint()
        onPaint: {
            const g = getContext("2d")
            g.reset()
            g.translate(-x, -y)

            // the window
            g.beginPath()
            g.moveTo(212, 400); g.quadraticCurveTo(590, 362, 982, 402); g.quadraticCurveTo(1030, 408, 1036, 452)
            g.lineTo(1057, 684); g.quadraticCurveTo(1060, 710, 1036, 718); g.lineTo(992, 736)
            g.quadraticCurveTo(980, 741, 966, 741); g.lineTo(226, 741); g.quadraticCurveTo(212, 741, 200, 736)
            g.lineTo(134, 712); g.quadraticCurveTo(106, 704, 110, 680); g.lineTo(158, 444)
            g.quadraticCurveTo(166, 405, 212, 400); g.closePath()
            const black = g.createLinearGradient(110, 380, 1060, 741)
            black.addColorStop(0, "#24242a"); black.addColorStop(0.35, "#101014"); black.addColorStop(1, "#1a1a20")
            g.fillStyle = black; g.fill()
            g.lineWidth = 3; g.strokeStyle = "#0a0614"; g.stroke()

            // the rules beside the display
            g.strokeStyle = "#e9e6e0"; g.lineWidth = 3
            g.beginPath(); g.moveTo(178, 469); g.lineTo(340, 469); g.moveTo(824, 477); g.lineTo(988, 477); g.stroke()

            // INPUT CLIP tab
            g.fillStyle = "#8f9097"
            g.beginPath(); g.moveTo(143, 495); g.lineTo(277, 495); g.arc(277, 504.5, 9.5, -Math.PI / 2, Math.PI / 2); g.lineTo(140, 514); g.closePath(); g.fill()

            // the matrix
            for (let r = 0; r < 8; ++r) {
                const y = face.rowY(r), h = 9.4
                const left = face.lean(r, 139, 113), right = face.lean(r, 752, 769)
                g.fillStyle = r === row ? "#fff0a8" : face.cream
                g.beginPath()
                g.moveTo(left, y - h); g.lineTo(right, y - h); g.arc(right, y, h, -Math.PI / 2, Math.PI / 2)
                g.lineTo(left - 3, y + h); g.closePath(); g.fill()

                const cells = face.rows[r].cells.length
                for (let c = 0; c < cells; ++c) {
                    const x = face.cellX(r, c), w = c === 3 ? face.lean(r, 750, 768) - x : 84
                    g.fillStyle = r === row ? "#5a2fc0" : "#3a3b42"
                    g.beginPath()
                    g.moveTo(x + 4, y - 7); g.lineTo(x + w, y - 7); g.arc(x + w, y, 7, -Math.PI / 2, Math.PI / 2)
                    g.lineTo(x, y + 7); g.closePath(); g.fill()
                }
            }

            // the frames of the three lists
            g.strokeStyle = "#dcd8cc"; g.fillStyle = "#26272d"; g.lineWidth = 2
            for (const l of face.lists) {
                g.beginPath()
                g.moveTo(l.x - 10, l.y); g.lineTo(985, l.y); g.quadraticCurveTo(994, l.y, 995, l.y + 9)
                g.lineTo(998, l.y + l.h - 9); g.quadraticCurveTo(998, l.y + l.h, 988, l.y + l.h)
                g.lineTo(l.x - 4, l.y + l.h); g.closePath(); g.fill(); g.stroke()
            }

            // the tabs over the knobs and buttons
            const tabs = [[158, 246, 0], [256, 352, 0], [388, 493, 0], [530, 634, 0], [672, 776, 0], [820, 912, 1], [922, 1014, 0]]
            for (const t of tabs) {
                g.fillStyle = t[2] ? "#8f9097" : face.cream
                g.beginPath()
                g.moveTo(t[0], 739); g.lineTo(t[0], 720); g.quadraticCurveTo(t[0], 708, t[0] + 12, 708)
                g.lineTo(t[1] - 12, 708); g.quadraticCurveTo(t[1], 708, t[1], 720); g.lineTo(t[1], 739); g.closePath(); g.fill()
            }
        }
    }
    function cellX(r, c) { return lean(r, [288, 420, 546, 676][c], [264, 405, 543, 684][c]) }

    // ---- the top strip
    Printed { text: "VOCAL"; at: 334; middle: 429; align: Text.AlignRight; stretch: 1.38; font { pixelSize: 28; bold: true } }
    Printed { text: "300"; at: 334; middle: 452; align: Text.AlignRight; stretch: 1.3; font { pixelSize: 26; bold: true } }
    Repeater {
        model: ["VOCAL", "EFFECTS", "PROCESSOR"]
        Printed { text: modelData; at: 831; middle: 427 + index * 17.5; stretch: 1.28; font { pixelSize: 17; bold: true } }
    }

    Rectangle {
        x: 341; y: 408; width: 482; height: 82; radius: 8
        color: "#0b0b0d"; border { color: "#e9e6e0"; width: 3 }
        Rectangle {
            x: 6; y: 6; width: 346; height: 70; radius: 3
            gradient: Gradient {
                GradientStop { position: 0; color: "#0c5a35" }
                GradientStop { position: 0.5; color: "#0f7a47" }
                GradientStop { position: 1; color: "#0a4c2d" }
            }
            SegmentDisplay { objectName: "display"; anchors.fill: parent; text: panel.display; cells: 6; lit: "#e2ff6a"; ghost: "#26c8ff9a" }
            Repeater { model: 2; Rectangle { x: 346 / 3 * (index + 1); width: 1; height: 70; color: "#50000000" } }
        }
        Rectangle {
            x: 357; y: 6; width: 119; height: 70; radius: 3
            gradient: Gradient {
                GradientStop { position: 0; color: "#7a0d12" }
                GradientStop { position: 0.5; color: "#a5151a" }
                GradientStop { position: 1; color: "#690a0f" }
            }
            SegmentDisplay { anchors.fill: parent; text: panel.number; cells: 2; lit: "#ffd0b8"; ghost: "#30ff8a7a" }
        }
    }

    // ---- LEDs and names
    component Led: Rectangle {
        property bool on: false
        width: 9; height: 9; radius: 4.5
        color: on ? "#ff2a1a" : "#6d6a66"
        border { color: "#55000000"; width: 1 }
        Rectangle { visible: parent.on; anchors.centerIn: parent; width: 20; height: 20; radius: 10; color: "#48ff3020" }
    }

    Printed { text: "INPUT CLIP"; at: 264; middle: 504.5; align: Text.AlignRight; stretch: 0.85; font { pixelSize: 13; bold: true } color: "#ececf0" }
    Led { x: 270.5; y: 500; on: panel.clipping }

    Repeater {
        model: face.rows
        Item {
            id: matrixRow
            readonly property int r: index
            readonly property real cy: face.rowY(r)

            Printed { text: modelData.name; at: face.lean(r, 252, 225); middle: cy; align: Text.AlignRight; stretch: 0.82; color: face.ink; font { pixelSize: 13; bold: true } }
            Repeater {
                model: modelData.cells
                Printed { text: modelData; at: face.cellX(matrixRow.r, index) + 8; middle: matrixRow.cy; stretch: 0.84; font.pixelSize: 12 }
            }
            MouseArea {
                objectName: "row" + r
                x: face.lean(r, 139, 113); y: cy - 10.7; width: 640; height: 21.4
                cursorShape: Qt.PointingHandCursor
                onClicked: panel.selectRow(r)
            }
            Led { x: face.lean(r, 266, 239); y: cy - 4.5; on: panel.leds[r] }
            MouseArea {
                objectName: "led" + r
                x: face.lean(r, 257, 230); y: cy - 10.7; width: 27; height: 21.4
                cursorShape: Qt.PointingHandCursor
                onClicked: panel.toggleRow(r)
            }
        }
    }

    // ---- the lists of types: click one to use it
    Repeater {
        model: face.lists
        Item {
            id: list
            readonly property var spec: modelData
            Repeater {
                model: list.spec.names
                Printed {
                    readonly property bool active: index === list.spec.active
                    text: modelData
                    at: list.spec.x + (index % 4) * 53 - (index % 4 === 3 ? 4 : 0)
                    middle: list.spec.y + 13 + Math.floor(index / 4) * 15.6
                    stretch: 0.82
                    color: active ? "#ffe04a" : "#dedbd3"
                    font { pixelSize: 12; bold: active }
                    MouseArea {
                        objectName: "type" + list.spec.row + "_" + index
                        anchors { fill: parent; margins: -2 }
                        cursorShape: Qt.PointingHandCursor
                        onClicked: panel.pickType(list.spec.row, index)
                    }
                }
            }
        }
    }

    // ---- the tabs
    Repeater {
        model: [["SELECT", 206], ["LOW", 304], ["MIDRANGE", 441], ["HIGH", 582], ["MASTER LEVEL", 724], ["INPUT GAIN", 866], ["STORE", 974]]
        Printed {
            text: modelData[0]; at: modelData[1]; middle: 723; align: Text.AlignHCenter; stretch: 0.8
            color: index === 5 ? "#f0f0f4" : face.ink
            font { pixelSize: 15; bold: true }
        }
    }
    Led { x: 930; y: 718; on: face.storing }
}
