import QtQuick

// The whole unit, laid out in the coordinates of the reference photo.
Item {
    id: board
    readonly property real originX: 30
    readonly property real originY: 230
    property bool storing: false
    signal storeRequested
    width: 1540; height: 990

    Chassis { anchors.fill: parent }

    Item {
        x: -board.originX; y: -board.originY

        Faceplate { storing: board.storing }

        SideButton { objectName: "select"; x: 110; y: 728; onClicked: panel.select() }
        SideButton { objectName: "store"; x: 974; y: 728; mirrored: true; onClicked: board.storeRequested() }
        Repeater {
            model: [303, 446, 587, 728, 869]
            Knob { number: index; x: modelData - 46; y: 749 }
        }

        Printed { text: "BYPASS"; at: 942; middle: 932; align: Text.AlignHCenter; stretch: 0.68; font { pixelSize: 33; bold: true } color: "#f2f0f8" }

        Footswitch { objectName: "down"; x: 60; y: 958; onPressed: panel.changePreset(-1) }
        Footswitch { objectName: "up"; x: 423; y: 958; onPressed: panel.changePreset(1) }
        Footswitch { objectName: "bypass"; x: 779; y: 958; onPressed: panel.toggleBypass() }

        ExpressionPedal { x: 1171; y: 236 }
    }
}
