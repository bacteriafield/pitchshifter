import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A form with a title, an error line, and Cancel / OK. Enter accepts.
Popup {
    id: dialog
    property string title: ""
    property string accept: "OK"
    property string error: ""
    default property alias fields: form.data
    signal accepted

    modal: true
    focus: true
    padding: 22
    width: 460
    anchors.centerIn: Overlay.overlay
    onAboutToShow: error = ""
    background: Rectangle { color: "#1b1a21"; radius: 10; border { color: "#5f45c4"; width: 1 } }
    Overlay.modal: Rectangle { color: "#a0000000" }

    contentItem: ColumnLayout {
        spacing: 14
        Keys.onReturnPressed: dialog.accepted()
        Keys.onEnterPressed: dialog.accepted()
        Text { text: dialog.title; color: "#f2f0f8"; font { pixelSize: 18; bold: true } }
        ColumnLayout { id: form; spacing: 8; Layout.fillWidth: true }
        Text {
            visible: text !== ""; text: dialog.error; color: "#ff8f7f"; font.pixelSize: 13
            wrapMode: Text.WordWrap; Layout.fillWidth: true
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: 10
            PanelButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            PanelButton { objectName: dialog.objectName + "Accept"; text: dialog.accept; primary: true; onClicked: dialog.accepted() }
        }
    }
}
