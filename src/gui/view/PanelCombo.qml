import QtQuick
import QtQuick.Controls.Basic

ComboBox {
    id: control
    implicitHeight: 36
    contentItem: Text {
        leftPadding: 10; rightPadding: 26
        text: control.displayText; color: "#f2f0f8"; font.pixelSize: 14
        elide: Text.ElideRight; verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle { radius: 5; color: "#24232b"; border { color: control.activeFocus ? "#b9a8ff" : "#55526a"; width: 1 } }
    palette { text: "#f2f0f8"; dark: "#f2f0f8"; buttonText: "#f2f0f8" }
    delegate: ItemDelegate {
        width: control.width
        highlighted: control.highlightedIndex === index
        contentItem: Text {
            text: control.textRole ? modelData[control.textRole] : modelData
            color: "#f2f0f8"; font.pixelSize: 14; elide: Text.ElideRight
        }
        background: Rectangle { color: highlighted ? "#5f45c4" : "transparent" }
    }
    popup: Popup {
        y: control.height + 2; width: control.width; padding: 2
        implicitHeight: Math.min(contentItem.implicitHeight + 4, 260)
        contentItem: ListView {
            clip: true; implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            ScrollBar.vertical: ScrollBar { }
        }
        background: Rectangle { color: "#24232b"; radius: 5; border { color: "#55526a"; width: 1 } }
    }
}
