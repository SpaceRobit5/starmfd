import QtQuick
import QtQuick.Controls

Item {
    id: compass
    property real heading: 0.0

    readonly property color bgColor: theme.colors.dark_background || Qt.darker(theme.background, 1.15)
    readonly property color tickColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.6)
    readonly property color textColor: theme.colors.bright_foreground || theme.foreground

    implicitWidth: 260
    implicitHeight: 54

    onHeadingChanged: canvas.requestPaint()
    onBgColorChanged: canvas.requestPaint()
    onTickColorChanged: canvas.requestPaint()

    Rectangle {
        anchors.fill: parent
        radius: Math.min(4, theme.radius)
        color: compass.bgColor
        border.color: theme.colors.selection || compass.tickColor
        border.width: 1
        clip: true

        Canvas {
            id: canvas
            anchors.fill: parent
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()

            onPaint: {
                var ctx = getContext("2d")
                ctx.reset()
                var w = width
                var h = height
                var cx = w / 2
                var pxPerDeg = 3.2
                var hdg = ((compass.heading % 360) + 360) % 360

                var cardinals = { 0: "N", 45: "NE", 90: "E", 135: "SE", 180: "S", 225: "SW", 270: "W", 315: "NW" }
                var startDeg = Math.floor((hdg - (cx / pxPerDeg)) / 5) * 5
                var endDeg = Math.ceil((hdg + (cx / pxPerDeg)) / 5) * 5

                ctx.font = "bold 10px sans-serif"
                ctx.textAlign = "center"

                for (let d = startDeg; d <= endDeg; d += 5) {
                    const x = cx + (d - hdg) * pxPerDeg
                    if (x < 6 || x > w - 6)
                        continue
                    const norm = ((d % 360) + 360) % 360
                    const major = (norm % 15 === 0)
                    ctx.beginPath()
                    ctx.moveTo(x, h - 2)
                    ctx.lineTo(x, h - (major ? 14 : 8))
                    ctx.strokeStyle = major ? compass.textColor : compass.tickColor
                    ctx.lineWidth = major ? 1.5 : 1
                    ctx.stroke()

                    if (cardinals[norm] !== undefined) {
                        ctx.fillStyle = theme.accent
                        ctx.fillText(cardinals[norm], x, 24)
                    } else if (norm % 30 === 0) {
                        ctx.fillStyle = compass.tickColor
                        ctx.fillText(String(norm).padStart(3, "0"), x, 24)
                    }
                }

                // Center lubber triangle.
                ctx.beginPath()
                ctx.moveTo(cx, 2)
                ctx.lineTo(cx - 5, 9)
                ctx.lineTo(cx + 5, 9)
                ctx.closePath()
                ctx.fillStyle = theme.accent
                ctx.fill()
            }
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4
            implicitWidth: hdgLabel.implicitWidth + 12
            implicitHeight: 18
            radius: Math.min(3, theme.radius)
            color: theme.accent

            Label {
                id: hdgLabel
                anchors.centerIn: parent
                text: String(Math.round(((compass.heading % 360) + 360) % 360) % 360).padStart(3, "0") + "\u00B0"
                font.pixelSize: 11
                font.bold: true
                color: theme.accentForeground
            }
        }
    }
}
