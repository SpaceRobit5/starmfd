import QtQuick
import QtQuick.Controls

Item {
    id: shield
    property real level: 1.0
    property var faces: []

    readonly property color nominalColor: theme.colors.cyan || theme.accent
    readonly property color warnColor: theme.colors.yellow || "#e0af68"
    readonly property color critColor: theme.colors.red || "#f7768e"
    readonly property color trackColor: theme.colors.selection || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.2)
    readonly property color hullColor: theme.colors.bright_foreground || theme.foreground

    implicitWidth: 148
    implicitHeight: 148

    function faceColor(ratio) {
        if (ratio <= 0.25)
            return critColor
        if (ratio <= 0.55)
            return warnColor
        return nominalColor
    }

    onLevelChanged: canvas.requestPaint()
    onFacesChanged: canvas.requestPaint()
    onNominalColorChanged: canvas.requestPaint()
    onTrackColorChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            var cx = width / 2
            var cy = height / 2
            var r = Math.max(18, Math.min(cx, cy) - 14)

            var f = shield.faces && shield.faces.length > 0 ? shield.faces : [shield.level]
            var gap = 0.14

            function drawArc(startRad, endRad, ratio) {
                // Track arc.
                ctx.beginPath()
                ctx.arc(cx, cy, r, startRad, endRad, false)
                ctx.strokeStyle = shield.trackColor
                ctx.lineWidth = 8
                ctx.lineCap = "round"
                ctx.stroke()

                // Filled arc scaled by ratio from the center of the quadrant.
                var cl = Math.max(0.0, Math.min(1.0, ratio))
                if (cl > 0.01) {
                    const mid = (startRad + endRad) / 2
                    const half = ((endRad - startRad) / 2) * cl
                    ctx.beginPath()
                    ctx.arc(cx, cy, r, mid - half, mid + half, false)
                    ctx.strokeStyle = shield.faceColor(cl)
                    ctx.lineWidth = 8
                    ctx.lineCap = "round"
                    ctx.stroke()
                }
            }

            if (f.length >= 4) {
                // Face order from CIG proto: 0=Front (top), 1=Back (bottom), 2=Left, 3=Right.
                drawArc(-Math.PI * 0.75 + gap, -Math.PI * 0.25 - gap, f[0])
                drawArc(Math.PI * 0.25 + gap, Math.PI * 0.75 - gap, f[1])
                drawArc(Math.PI * 0.75 + gap, Math.PI * 1.25 - gap, f[2])
                drawArc(-Math.PI * 0.25 + gap, Math.PI * 0.25 - gap, f[3])
            } else if (f.length === 2) {
                drawArc(-Math.PI + gap, 0 - gap, f[0])
                drawArc(0 + gap, Math.PI - gap, f[1])
            } else {
                drawArc(-Math.PI / 2, Math.PI * 1.5, f[0])
            }

            // Sleek spacecraft silhouette in the center.
            var s = r * 0.44
            ctx.beginPath()
            ctx.moveTo(cx, cy - s)
            ctx.lineTo(cx + s * 0.32, cy - s * 0.18)
            ctx.lineTo(cx + s * 0.92, cy + s * 0.46)
            ctx.lineTo(cx + s * 0.34, cy + s * 0.42)
            ctx.lineTo(cx + s * 0.22, cy + s * 0.82)
            ctx.lineTo(cx - s * 0.22, cy + s * 0.82)
            ctx.lineTo(cx - s * 0.34, cy + s * 0.42)
            ctx.lineTo(cx - s * 0.92, cy + s * 0.46)
            ctx.lineTo(cx - s * 0.32, cy - s * 0.18)
            ctx.closePath()
            ctx.fillStyle = Qt.rgba(shield.hullColor.r, shield.hullColor.g, shield.hullColor.b, 0.18)
            ctx.fill()
            ctx.strokeStyle = Qt.rgba(shield.hullColor.r, shield.hullColor.g, shield.hullColor.b, 0.65)
            ctx.lineWidth = 1.4
            ctx.stroke()
        }
    }

    Label {
        anchors.centerIn: parent
        text: Math.round(Math.max(0, Math.min(1, shield.level)) * 100) + "%"
        font.pixelSize: 13
        font.bold: true
        color: theme.colors.bright_foreground || theme.foreground
    }
}
