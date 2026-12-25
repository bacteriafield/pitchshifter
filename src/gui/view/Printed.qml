import QtQuick

// Text silk-screened on the unit. "stretch" makes it wider or narrower, for the
// extended and condensed lettering DigiTech used without shipping its fonts.
// Placed by its left edge, or by its centre or right edge through "align".
Text {
    property real stretch: 1
    property int align: Text.AlignLeft
    property real at: 0            // x of the edge or centre
    property real middle: 0        // y of the vertical centre

    font.family: "Liberation Sans"
    font.pixelSize: 13
    color: "#e9e6e0"
    x: align === Text.AlignHCenter ? at - width / 2 : align === Text.AlignRight ? at - width : at
    y: middle - height / 2
    transform: Scale {
        xScale: stretch
        origin.x: align === Text.AlignHCenter ? width / 2 : align === Text.AlignRight ? width : 0
    }
}
