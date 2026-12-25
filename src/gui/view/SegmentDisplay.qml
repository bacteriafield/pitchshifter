import QtQuick

// Fourteen-segment characters behind a coloured filter, as in the unit's window:
// every segment shows faintly, the lit ones glow.
Canvas {
    id: display
    property string text: ""
    property int cells: 6
    property color lit: "#d9ff5a"
    property color ghost: "#22000000"

    // Segments, by bit:  0 top, 1 upper right, 2 lower right, 3 bottom, 4 lower
    // left, 5 upper left, 6 middle left, 7 middle right, 8 diagonal up-left,
    // 9 up, 10 diagonal up-right, 11 diagonal down-left, 12 down, 13 diagonal down-right
    readonly property var glyphs: ({
        "0": 0x003F, "1": 0x0006, "2": 0x00DB, "3": 0x008F, "4": 0x00E6, "5": 0x00ED, "6": 0x00FD, "7": 0x0007,
        "8": 0x00FF, "9": 0x00EF, "A": 0x00F7, "B": 0x128F, "C": 0x0039, "D": 0x120F, "E": 0x00F9, "F": 0x0071,
        "G": 0x00BD, "H": 0x00F6, "I": 0x1209, "J": 0x001E, "K": 0x2470, "L": 0x0038, "M": 0x0536, "N": 0x2136,
        "O": 0x003F, "P": 0x00F3, "Q": 0x203F, "R": 0x20F3, "S": 0x00ED, "T": 0x1201, "U": 0x003E, "V": 0x0C30,
        "W": 0x2836, "X": 0x2D00, "Y": 0x1500, "Z": 0x0C09, "+": 0x12C0, "-": 0x00C0, "/": 0x0C00, "%": 0x0C24,
        "'": 0x0200, "=": 0x00C8, "*": 0x3FC0, "_": 0x0008, "(": 0x2400, ")": 0x0900, "&": 0x2359, "#": 0x12CE,
        "?": 0x1083, "!": 0x1200, ":": 0x1200, ",": 0x0800
    })

    onTextChanged: requestPaint()
    onLitChanged: requestPaint()

    onPaint: {
        const g = getContext("2d")
        g.reset()
        const cw = width / cells, h = height * 0.7, w = cw * 0.6, top = height * 0.15
        g.lineCap = "round"

        // "4.0" is three characters but the point sits beside the 4
        const shown = []
        for (const c of text) {
            if (c === "." && shown.length) shown[shown.length - 1].dot = true
            else shown.push({ c: c, dot: false })
        }

        for (let i = 0; i < cells; ++i) {
            const x = i * cw + (cw - w) / 2, m = top + h / 2, b = top + h, r = x + w, c = x + w / 2, p = w * 0.13
            const lines = [
                [x + p, top, r - p, top], [r, top + p, r, m - p], [r, m + p, r, b - p], [x + p, b, r - p, b],
                [x, m + p, x, b - p], [x, top + p, x, m - p], [x + p, m, c - p / 2, m], [c + p / 2, m, r - p, m],
                [x + p, top + p * 1.5, c - p, m - p * 1.4], [c, top + p, c, m - p], [r - p, top + p * 1.5, c + p, m - p * 1.4],
                [x + p, b - p * 1.5, c - p, m + p * 1.4], [c, m + p, c, b - p], [r - p, b - p * 1.5, c + p, m + p * 1.4]
            ]
            const cell = shown[i] || { c: " ", dot: false }
            const bits = glyphs[cell.c] || 0
            // Lean a little to the right, like the real characters
            const lean = (px, py) => px + (m - py) * 0.09
            const draw = (on, width, style) => {
                g.lineWidth = width
                g.strokeStyle = style
                g.beginPath()
                for (let s = 0; s < 14; ++s) {
                    if (((bits >> s) & 1) !== on) continue
                    const l = lines[s]
                    g.moveTo(lean(l[0], l[1]), l[1])
                    g.lineTo(lean(l[2], l[3]), l[3])
                }
                g.stroke()
            }
            draw(0, w * 0.1, ghost)
            draw(1, w * 0.26, Qt.rgba(lit.r, lit.g, lit.b, 0.28))   // glow
            draw(1, w * 0.12, lit)
            g.fillStyle = cell.dot ? lit : ghost
            g.beginPath()
            g.arc(r + w * 0.17, b, w * 0.09, 0, 2 * Math.PI)
            g.fill()
        }
    }
}
