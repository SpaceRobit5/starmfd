import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GridLayout {
    id: grid
    property var items: []
    columns: 5
    columnSpacing: 6
    rowSpacing: 6

    property bool flashOn: true

    // Single shared flash pulse for any flashing annunciator, paused if none flash.
    readonly property bool hasFlashing: {
        if (!items)
            return false
        for (let i = 0; i < items.length; ++i) {
            const st = items[i].state
            if (st === "minor_flashing" || st === "major_flashing")
                return true
        }
        return false
    }

    Timer {
        interval: 450
        running: grid.hasFlashing && grid.visible
        repeat: true
        onTriggered: grid.flashOn = !grid.flashOn
        onRunningChanged: if (!running) grid.flashOn = true
    }

    Repeater {
        model: grid.items || []
        delegate: Rectangle {
            required property var modelData
            readonly property string st: modelData.state || "off"
            readonly property bool isMajor: st === "major_on" || st === "major_flashing"
            readonly property bool isMinor: st === "minor_on" || st === "minor_flashing"
            readonly property bool isFlashing: st === "minor_flashing" || st === "major_flashing"
            readonly property bool lit: !isFlashing || grid.flashOn

            readonly property color alertColor: {
                if (isMajor)
                    return theme.colors.red || "#f7768e"
                if (isMinor)
                    return theme.colors.yellow || "#e0af68"
                if (st === "nominal")
                    return theme.colors.green || "#9ece6a"
                return theme.colors.muted || theme.foreground
            }

            Layout.fillWidth: true
            implicitHeight: 28
            radius: Math.min(4, theme.radius)
            color: {
                if ((isMajor || isMinor) && lit)
                    return Qt.rgba(alertColor.r, alertColor.g, alertColor.b, 0.24)
                if (st === "nominal")
                    return Qt.rgba(alertColor.r, alertColor.g, alertColor.b, 0.08)
                return theme.colors.dark_background || Qt.darker(theme.background, 1.1)
            }
            border.color: {
                if ((isMajor || isMinor) && lit)
                    return alertColor
                if (st === "nominal")
                    return Qt.rgba(alertColor.r, alertColor.g, alertColor.b, 0.35)
                return theme.colors.selection || alertColor
            }
            border.width: (isMajor || isMinor) ? 1.5 : 1

            Label {
                anchors.centerIn: parent
                text: modelData.id
                font.pixelSize: 11
                font.bold: true
                font.letterSpacing: 0.8
                color: {
                    if ((isMajor || isMinor) && lit)
                        return alertColor
                    if (st === "nominal")
                        return alertColor
                    return theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.45)
                }
            }
        }
    }
}
