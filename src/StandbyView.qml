import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Flickable {
    id: root
    signal openConnectDialog()

    contentWidth: width
    contentHeight: content.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    readonly property color mutedColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)
    readonly property color brightColor: theme.colors.bright_foreground || theme.foreground
    readonly property color goodColor: theme.colors.green || "#9ece6a"
    readonly property color warnColor: theme.colors.yellow || "#e0af68"
    readonly property color critColor: theme.colors.red || "#f7768e"
    readonly property color infoColor: theme.colors.cyan || theme.accent

    readonly property string headline: {
        if (backend.connectionState === "connected") {
            if (backend.gameState === "loading")
                return qsTr("Loading Universe")
            if (backend.gameState === "front_end")
                return qsTr("Star Citizen Main Menu")
            return qsTr("Connected — Waiting for Telemetry")
        }
        if (backend.connectionState === "auth_error")
            return qsTr("Passphrase Rejected")
        if (backend.connectionState === "rate_limited")
            return qsTr("Telemetry Rate Limited")
        if (backend.connectionState === "connecting")
            return qsTr("Connecting to Star Citizen")
        return qsTr("Standby — Waiting for Star Citizen")
    }

    readonly property string subtitle: {
        if (backend.connectionState === "connected")
            return qsTr("Live gRPC stream is active on %1. Enter the verse to switch into Flight, Turret, On-Foot, or EVA readouts automatically.").arg(backend.endpoint)
        if (backend.connectionState === "auth_error")
            return qsTr("The game rejected the passphrase. Copy the current passphrase from Star Citizen settings and update your connection.")
        if (backend.connectionState === "rate_limited")
            return qsTr("Too many failed attempts. Retrying automatically in a moment.")
        if (backend.connectionState === "unavailable")
            return qsTr("No telemetry service responded at %1. Retrying automatically while you launch Star Citizen.").arg(backend.endpoint)
        return qsTr("Listening for Star Citizen's local gRPC telemetry server at %1.").arg(backend.endpoint)
    }

    ColumnLayout {
        id: content
        width: Math.min(root.width, 760)
        x: Math.round((root.width - width) / 2)
        spacing: 16

        Item { implicitHeight: 8 }

        MfdCard {
            Layout.fillWidth: true
            accentStripe: backend.connectionState === "auth_error" ? root.critColor
                          : (backend.connectionState === "connected" ? root.goodColor : theme.accent)

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Rectangle {
                        implicitWidth: 12
                        implicitHeight: 12
                        radius: 6
                        color: backend.connectionState === "connected" ? root.goodColor
                               : (backend.connectionState === "auth_error" ? root.critColor : root.warnColor)
                    }

                    Label {
                        Layout.fillWidth: true
                        text: root.headline
                        font.pixelSize: 22
                        font.bold: true
                        color: root.brightColor
                        wrapMode: Text.Wrap
                    }
                }

                Label {
                    Layout.fillWidth: true
                    text: root.subtitle
                    font.pixelSize: 13
                    color: theme.foreground
                    wrapMode: Text.Wrap
                }

                Label {
                    visible: backend.errorDetail.length > 0 && backend.connectionState !== "connected"
                    Layout.fillWidth: true
                    text: backend.errorDetail
                    font.pixelSize: 11
                    color: root.mutedColor
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Button {
                        id: connectBtn
                        objectName: "connectButton"
                        text: qsTr("Configure Connection")
                        highlighted: true
                        Material.roundedScale: theme.radius
                        focusPolicy: Qt.NoFocus
                        onClicked: root.openConnectDialog()
                        contentItem: Label {
                            text: connectBtn.text
                            font: connectBtn.font
                            color: theme.accentForeground
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    Button {
                        objectName: "demoButton"
                        text: qsTr("Preview Live Demo")
                        Material.roundedScale: theme.radius
                        focusPolicy: Qt.NoFocus
                        onClicked: backend.toggleDemo()
                    }

                    Button {
                        text: qsTr("Reconnect")
                        Material.roundedScale: theme.radius
                        focusPolicy: Qt.NoFocus
                        onClicked: backend.reconnect()
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        // Quick Demo Mode Launchers.
        MfdCard {
            Layout.fillWidth: true
            title: qsTr("PREVIEW MODE-AWARE READOUTS")

            Flow {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: [
                        { id: 0, label: qsTr("1 \u00B7 Ship Flight") },
                        { id: 1, label: qsTr("2 \u00B7 Combat / QT") },
                        { id: 2, label: qsTr("3 \u00B7 Manned Turret") },
                        { id: 3, label: qsTr("4 \u00B7 On-Foot FPS") },
                        { id: 4, label: qsTr("5 \u00B7 EVA Zero-G") }
                    ]
                    delegate: Button {
                        required property var modelData
                        text: modelData.label
                        Material.roundedScale: theme.radius
                        focusPolicy: Qt.NoFocus
                        onClicked: backend.setDemoScenario(modelData.id)
                    }
                }
            }
        }

        // 3-Step Star Citizen Telemetry Setup Guide.
        MfdCard {
            Layout.fillWidth: true
            title: qsTr("ENABLE STAR CITIZEN TELEMETRY")

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    Layout.fillWidth: true
                    text: qsTr("1. In Star Citizen, open Options \u203A Comms, FOIP, VR & Head Tracking and scroll to the bottom.")
                    font.pixelSize: 12
                    color: theme.foreground
                    wrapMode: Text.Wrap
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("2. Enable Game Telemetry (and optionally Game Telemetry Debug Info for FPS and server stats).")
                    font.pixelSize: 12
                    color: theme.foreground
                    wrapMode: Text.Wrap
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("3. Click Game Telemetry Passphrase to copy it, then press C here to paste and connect on port 2942.")
                    font.pixelSize: 12
                    color: theme.foreground
                    wrapMode: Text.Wrap
                }
            }
        }
    }
}
