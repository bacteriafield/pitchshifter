import QtQuick
import QtQuick.Controls.Basic

// One of the five knobs. Drag up or down, Shift for fine; the wheel steps.
Item {
    id: knob
    property int number: 0
    readonly property var state_: panel.knobs[number]
    width: 92; height: 92

    Rectangle {   // shadow on the tray
        x: 3; y: 8; width: 92; height: 92; radius: 46; color: "#50080020"
    }
    Rectangle {   // skirt
        anchors.fill: parent; radius: 46
        gradient: Gradient {
            GradientStop { position: 0; color: "#3a3a40" }
            GradientStop { position: 0.6; color: "#1b1b1f" }
            GradientStop { position: 1; color: "#0c0c0f" }
        }
        border { color: "#08080a"; width: 1.5 }
    }
    Item {
        anchors.fill: parent
        rotation: -135 + 270 * knob.state_.position
        Behavior on rotation { NumberAnimation { duration: 70 } }
        Rectangle { x: 44.5; y: 6; width: 3; height: 34; radius: 1.5; color: knob.state_.used ? "#f4f4f4" : "#6a6a70" }
    }
    Rectangle {   // cap
        anchors.centerIn: parent; width: 54; height: 54; radius: 27
        gradient: Gradient {
            GradientStop { position: 0; color: "#66666d" }
            GradientStop { position: 0.45; color: "#3b3b41" }
            GradientStop { position: 1; color: "#1e1e22" }
        }
        Rectangle {   // finger dimple
            anchors.centerIn: parent; width: 24; height: 24; radius: 12
            gradient: Gradient {
                GradientStop { position: 0; color: "#26262a" }
                GradientStop { position: 1; color: "#5b5b62" }
            }
        }
        Item {
            anchors.fill: parent
            rotation: -135 + 270 * knob.state_.position
            Rectangle { x: 25.5; y: 1; width: 3; height: 15; color: knob.state_.used ? "#f4f4f4" : "#6a6a70" }
        }
    }

    MouseArea {
        objectName: "knob" + knob.number
        anchors { fill: parent; margins: -4 }
        hoverEnabled: true
        cursorShape: knob.state_.used ? Qt.SizeVerCursor : Qt.ArrowCursor
        property real lastY: 0
        property real at: 0
        onPressed: (m) => { lastY = m.y; at = knob.state_.position }
        onPositionChanged: (m) => {
            if (!pressed || !knob.state_.used) return
            at = Math.max(0, Math.min(1, at + (lastY - m.y) / (m.modifiers & Qt.ShiftModifier ? 1500 : 260)))
            lastY = m.y
            panel.turnKnob(knob.number, at)
        }
        onWheel: (w) => panel.nudgeKnob(knob.number, w.angleDelta.y > 0 ? 1 : -1)

        ToolTip.visible: (containsMouse || pressed) && knob.state_.used
        ToolTip.delay: 250
        ToolTip.text: knob.state_.name + ": " + knob.state_.text
    }
}
