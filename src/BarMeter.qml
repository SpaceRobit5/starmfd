import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: meter
    property string label: ""
    property string valueText: ""
    property real ratio: 0.0
    property color fillColor: theme.accent
    property int barHeight: 7

    readonly property real clamped: Math.max(0.0, Math.min(1.0, ratio))
    readonly property color trackColor: theme.colors.dark_background || Qt.darker(theme.background, 1.15)
    readonly property color mutedColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)

    spacing: 4

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: meter.label
            font.pixelSize: 11
            color: meter.mutedColor
            elide: Text.ElideRight
        }

        Label {
            text: meter.valueText
            font.pixelSize: 11
            font.bold: true
            color: theme.colors.bright_foreground || theme.foreground
        }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: meter.barHeight
        radius: Math.min(3, theme.radius)
        color: meter.trackColor
        border.color: theme.colors.selection || meter.trackColor
        border.width: 1
        clip: true

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: Math.round(parent.width * meter.clamped)
            radius: parent.radius
            color: meter.fillColor
        }
    }
}
