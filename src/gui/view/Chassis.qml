import QtQuick

// The painted metal: body, bezel, knob tray and the arrows, none of which move.
// Coordinates everywhere in this folder are those of the photo the layout was
// measured on, so a detail can be compared with it directly.
Canvas {
    renderStrategy: Canvas.Threaded

    onPaint: {
        const g = getContext("2d")
        g.reset()
        g.translate(-parent.originX, -parent.originY)

        const gradient = (x1, y1, x2, y2, stops) => {
            const l = g.createLinearGradient(x1, y1, x2, y2)
            for (const s of stops) l.addColorStop(s[0], s[1])
            return l
        }
        // Metallic paint: specks of light and dark inside the current clip
        const flakes = (x, y, w, h, n) => {
            for (let i = 0; i < n; ++i) {
                g.fillStyle = Math.random() < 0.6 ? Qt.rgba(0.80, 0.72, 1, 0.05 + 0.22 * Math.random()) : Qt.rgba(0.05, 0, 0.2, 0.25)
                g.fillRect(x + Math.random() * w, y + Math.random() * h, 1.4, 1.4)
            }
        }

        // ---- the plate the pedal stands on
        g.save()
        g.beginPath()
        g.moveTo(1080, 260); g.lineTo(1546, 260); g.quadraticCurveTo(1562, 260, 1562, 278)
        g.lineTo(1562, 1190); g.quadraticCurveTo(1562, 1208, 1544, 1208); g.lineTo(1080, 1208); g.closePath()
        g.fillStyle = gradient(0, 260, 0, 1208, [[0, "#401b7b"], [0.8, "#3b1873"], [0.94, "#522b9a"], [0.955, "#805aca"], [0.97, "#502896"], [1, "#2a0a50"]])
        g.fill(); g.clip()
        flakes(1080, 260, 482, 948, 5000)
        g.restore()

        // The shadow in the gap
        g.fillStyle = gradient(1085, 0, 1180, 0, [[0, "#0b0522"], [0.55, "#21063e"], [1, "#0d0628"]])
        g.beginPath(); g.moveTo(1084, 262); g.lineTo(1178, 262); g.lineTo(1178, 1120); g.lineTo(1120, 1120); g.closePath(); g.fill()

        // ---- the main body
        const body = () => {
            g.beginPath()
            g.moveTo(92, 238); g.lineTo(1056, 238); g.quadraticCurveTo(1086, 238, 1088, 268)
            g.lineTo(1112, 940); g.quadraticCurveTo(1118, 1060, 1142, 1168)
            g.quadraticCurveTo(1148, 1208, 1120, 1208); g.lineTo(52, 1208)
            g.quadraticCurveTo(32, 1208, 34, 1186); g.lineTo(60, 268); g.quadraticCurveTo(62, 238, 92, 238); g.closePath()
        }
        g.save()
        body()
        g.fillStyle = gradient(0, 238, 0, 1208, [[0, "#613cb1"], [0.03, "#4c2893"], [0.12, "#492390"], [0.5, "#51299c"],
                                                 [0.66, "#5630a4"], [0.9, "#46208e"], [0.965, "#5c35ac"], [0.98, "#341268"], [1, "#250746"]])
        g.fill(); g.clip()
        g.fillStyle = gradient(34, 0, 1140, 0, [[0, "#66ffffff"], [0.015, "#22ffffff"], [0.06, "#00ffffff"], [0.93, "#00000000"], [1, "#55000020"]])
        g.fillRect(30, 230, 1120, 985)
        flakes(30, 238, 1120, 970, 13000)

        // ---- the bezel: a raised lip arching over the faceplate
        const arch = (o) => {
            g.beginPath()
            g.moveTo(88 - o, 752); g.quadraticCurveTo(100 - o, 720, 108 - o, 690)
            g.lineTo(146 - o, 440); g.quadraticCurveTo(156 - o, 384 - o, 216, 374 - o)
            g.quadraticCurveTo(590, 330 - o, 978, 376 - o); g.quadraticCurveTo(1040 + o, 386 - o, 1048 + o, 440)
            g.lineTo(1066 + o, 690); g.quadraticCurveTo(1070 + o, 722, 1084 + o, 752)
        }
        g.lineJoin = "round"
        for (const s of [[26, 26, [0, 0, 0.19, 0.10]], [18, 20, [0.79, 0.72, 1, 0.19]], [13, 10, [0.85, 0.8, 1, 0.4]], [10, 4, [0.93, 0.91, 1, 0.56]], [0, 10, [0.02, 0, 0.09, 0.33]]]) {
            arch(s[0]); g.lineWidth = s[1]; 
            // It melts into the body beside the knobs
            const c = s[2]
            g.strokeStyle = gradient(0, 560, 0, 745, [[0, Qt.rgba(c[0], c[1], c[2], c[3])], [1, Qt.rgba(c[0], c[1], c[2], 0)]])
            g.stroke()
        }

        // ---- the tray under the knobs
        g.beginPath()
        g.moveTo(198, 738); g.lineTo(200, 800); g.quadraticCurveTo(206, 862, 270, 862)
        g.lineTo(905, 862); g.quadraticCurveTo(968, 862, 974, 800); g.lineTo(976, 738); g.closePath()
        g.fillStyle = gradient(0, 738, 0, 862, [[0, "#603ab1"], [0.7, "#50289a"], [1, "#35126c"]])
        g.fill()
        g.lineWidth = 5; g.strokeStyle = "#66100538"; g.stroke()
        g.beginPath()
        g.moveTo(206, 830); g.quadraticCurveTo(222, 868, 270, 868); g.lineTo(905, 868); g.quadraticCurveTo(954, 868, 968, 830)
        g.lineWidth = 3; g.strokeStyle = "#a08ce8"; g.stroke()

        // ---- the arrows over the footswitches
        g.lineWidth = 3; g.strokeStyle = "#f2f0f8"; g.lineJoin = "miter"
        g.beginPath(); g.moveTo(164, 913); g.lineTo(291, 913); g.lineTo(228, 941); g.closePath(); g.stroke()
        g.beginPath(); g.moveTo(526, 941); g.lineTo(654, 941); g.lineTo(590, 913); g.closePath(); g.stroke()
        g.restore()
    }
}
