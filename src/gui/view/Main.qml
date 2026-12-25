import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: window
    readonly property real bar: 46
    readonly property real fit: Math.min(1, Screen.desktopAvailableWidth * 0.92 / 1580, Screen.desktopAvailableHeight * 0.88 / (1030 + bar))

    visible: true
    title: "PitchShifter"
    color: "#17161c"
    width: 1580 * fit
    height: 1030 * fit + bar
    minimumWidth: 620; minimumHeight: 450

    // What the hardware does not have stays off it: audio interfaces and recording
    Rectangle {
        id: toolbar
        width: parent.width; height: window.bar
        color: "#201f27"
        RowLayout {
            anchors { fill: parent; leftMargin: 12; rightMargin: 12 }
            spacing: 12
            PanelButton { objectName: "audioButton"; text: qsTr("Audio…"); onClicked: audioDialog.open() }
            PanelButton {
                objectName: "recordButton"
                text: panel.recording ? "■  " + panel.recordTime : "●  REC"
                onClicked: panel.toggleRecording()
                contentItem: Text {
                    text: parent.text; color: panel.recording ? "#ffffff" : "#ff6a5a"; font { pixelSize: 14; bold: true }
                    horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle { radius: 5; color: panel.recording ? "#c0261c" : parent.hovered ? "#3d3b48" : "#312f3a"; border { color: "#55526a"; width: 1 } }
            }
            Text {
                objectName: "status"
                Layout.fillWidth: true
                text: panel.status; color: "#b9b5c8"; font.pixelSize: 13
                elide: Text.ElideMiddle; verticalAlignment: Text.AlignVCenter
            }
            Text { text: panel.presetName; color: "#f2f0f8"; font { pixelSize: 14; bold: true } }
        }
    }

    Item {
        id: stage
        anchors { fill: parent; topMargin: window.bar }
        focus: true
        Keys.onUpPressed: panel.changePreset(1)
        Keys.onDownPressed: panel.changePreset(-1)
        Keys.onSpacePressed: panel.toggleBypass()

        Pedalboard {
            id: pedalboard
            anchors.centerIn: parent
            scale: Math.min(stage.width / 1580, stage.height / 1030)
            storing: storeDialog.visible
            onStoreRequested: storeDialog.open()
        }
    }

    PanelDialog {
        id: storeDialog
        objectName: "storeDialog"
        title: qsTr("Store preset")
        accept: qsTr("Store")
        onOpened: { presetName.text = panel.presetName; presetName.selectAll(); presetName.forceActiveFocus() }
        onAccepted: { error = panel.store(presetName.text); if (error === "") close() }
        onClosed: stage.forceActiveFocus()
        Text { text: qsTr("Name. An existing user preset with this name is replaced."); color: "#b9b5c8"; font.pixelSize: 13 }
        TextField {
            id: presetName
            objectName: "presetName"
            Layout.fillWidth: true
            maximumLength: 40
            color: "#f2f0f8"; selectionColor: "#5f45c4"; selectedTextColor: "#ffffff"
            font.pixelSize: 15; padding: 9
            background: Rectangle { radius: 5; color: "#24232b"; border { color: "#b9a8ff"; width: 1 } }
        }
    }

    PanelDialog {
        id: audioDialog
        objectName: "audioDialog"
        title: qsTr("Audio")
        accept: qsTr("Apply")
        property var devices: ({ inputs: [], outputs: [], input: 0, output: 0 })
        onAboutToShow: {
            devices = panel.devices()
            inputBox.currentIndex = devices.input
            outputBox.currentIndex = devices.output
            formatBox.currentIndex = panel.format
        }
        onAccepted: {
            error = panel.applyAudio(devices.inputs[inputBox.currentIndex].id, devices.outputs[outputBox.currentIndex].id, formatBox.currentIndex)
            if (error === "") close()
        }
        onClosed: stage.forceActiveFocus()
        Text { text: qsTr("Input"); color: "#b9b5c8"; font.pixelSize: 13 }
        PanelCombo { id: inputBox; objectName: "inputBox"; model: audioDialog.devices.inputs; textRole: "name"; Layout.fillWidth: true }
        Text { text: qsTr("Output"); color: "#b9b5c8"; font.pixelSize: 13 }
        PanelCombo { id: outputBox; objectName: "outputBox"; model: audioDialog.devices.outputs; textRole: "name"; Layout.fillWidth: true }
        Text { text: qsTr("Record as"); color: "#b9b5c8"; font.pixelSize: 13 }
        PanelCombo { id: formatBox; objectName: "formatBox"; model: panel.formats; Layout.fillWidth: true }
    }
}
