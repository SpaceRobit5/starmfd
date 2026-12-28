import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: gauge
    property real value: 0.0
    property string displayValue: "0"
    property string unit: ""
    property string label: ""
    property color arcColor: theme.accent
    property real ringWidth: 7

    readonly property real clamped: Math.max(0.0, Math.min(1.0, value))
    readonly property color trackColor: theme.colors.selection || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.16)
    readonly property color mutedColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)

    implicitWidth: 112
    implicitHeight: 118

    onClampedChanged: canvas.requestPaint()
    onArcColorChanged: canvas.requestPaint()
    onTrackColorChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, parent.height - (gauge.label.length > 0 ? 18 : 0))
        height: width
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            var cx = width / 2
            var cy = height / 2
            var r = Math.max(10, Math.min(cx, cy) - gauge.ringWidth - 4)
            var startAngle = Math.PI * 0.75
            var sweep = Math.PI * 1.5

            // Background arc track.
            ctx.beginPath()
            ctx.arc(cx, cy, r, startAngle, startAngle + sweep, false)
            ctx.strokeStyle = gauge.trackColor
            ctx.lineWidth = gauge.ringWidth
            ctx.lineCap = "round"
            ctx.stroke()

            // Subtle outer tick marks.
            ctx.strokeStyle = Qt.rgba(gauge.mutedColor.r, gauge.mutedColor.g, gauge.mutedColor.b, 0.45)
            ctx.lineWidth = 1
            for (let i = 0; i <= 10; ++i) {
                const a = startAngle + (sweep * i) / 10
                const r0 = r + gauge.ringWidth * 0.55
                const r1 = r0 + (i % 5 === 0 ? 4 : 2)
                ctx.beginPath()
                ctx.moveTo(cx + Math.cos(a) * r0, cy + Math.sin(a) * r0)
                ctx.lineTo(cx + Math.cos(a) * r1, cy + Math.sin(a) * r1)
                ctx.stroke()
            }

            // Active value arc.
            if (gauge.clamped > 0.002) {
                ctx.beginPath()
                ctx.arc(cx, cy, r, startAngle, startAngle + sweep * gauge.clamped, false)
                ctx.strokeStyle = gauge.arcColor
                ctx.lineWidth = gauge.ringWidth
                ctx.lineCap = "round"
                ctx.stroke()
            }
        }

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 0

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: gauge.displayValue
                font.pixelSize: Math.max(16, Math.round(canvas.width * 0.22))
                font.bold: true
                color: theme.colors.bright_foreground || theme.foreground
            }

            Label {
                visible: gauge.unit.length > 0
                Layout.alignment: Qt.AlignHCenter
                text: gauge.unit
                font.pixelSize: 10
                font.bold: true
                color: gauge.mutedColor
            }
        }
    }

    Label {
        visible: gauge.label.length > 0
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        horizontalAlignment: Text.AlignHCenter
        text: gauge.label
        font.pixelSize: 11
        font.bold: true
        color: gauge.mutedColor
        elide: Text.ElideRight
    }
}
