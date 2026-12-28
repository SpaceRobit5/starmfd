import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1120
    height: 760
    minimumWidth: 760
    minimumHeight: 540
    visible: true
    title: "StarMFD"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    readonly property bool typing: connectDialog.opened
    readonly property color mutedColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)
    readonly property color brightColor: theme.colors.bright_foreground || theme.foreground
    readonly property color goodColor: theme.colors.green || "#9ece6a"
    readonly property color warnColor: theme.colors.yellow || "#e0af68"
    readonly property color critColor: theme.colors.red || "#f7768e"
    readonly property color infoColor: theme.colors.cyan || theme.accent

    // Single source of truth for which mode page fills the main area.
    readonly property int modeIndex: {
        if (backend.activeMode === "flight" || backend.activeMode === "ground")
            return 1
        if (backend.activeMode === "turret")
            return 2
        if (backend.activeMode === "on_foot" || backend.activeMode === "eva")
            return 3
        return 0
    }

    function modeLabel(mode) {
        if (mode === "flight") return qsTr("FLIGHT")
        if (mode === "ground") return qsTr("VEHICLE")
        if (mode === "turret") return qsTr("TURRET")
        if (mode === "on_foot") return qsTr("ON FOOT")
        if (mode === "eva") return qsTr("EVA")
        return qsTr("STANDBY")
    }

    function connectionLabel(state) {
        if (state === "demo") return qsTr("DEMO")
        if (state === "connected") return qsTr("LIVE")
        if (state === "connecting") return qsTr("CONNECTING")
        if (state === "auth_error") return qsTr("AUTH ERROR")
        if (state === "rate_limited") return qsTr("RATE LIMITED")
        if (state === "unavailable") return qsTr("WAITING")
        return qsTr("OFFLINE")
    }

    function connectionColor(state) {
        if (state === "demo") return infoColor
        if (state === "connected") return goodColor
        if (state === "auth_error" || state === "error") return critColor
        return warnColor
    }

    function fmtNum(val, decimals) {
        var _lang = translator.language
        return Number(val || 0).toLocaleString(Qt.locale(), "f", decimals)
    }

    // Keyboard-first Omarchy controls; single-key shortcuts pause while typing in a dialog.
    Shortcut { sequence: "?"; enabled: !win.typing; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "C"; enabled: !win.typing; onActivated: connectDialog.open() }
    Shortcut { sequence: "D"; enabled: !win.typing; onActivated: backend.toggleDemo() }
    Shortcut { sequence: "R"; enabled: !win.typing; onActivated: backend.reconnect() }
    Shortcut { sequence: "P"; enabled: !win.typing; onActivated: backend.toggleDebugBar() }
    Shortcut { sequence: "Space"; enabled: !win.typing; onActivated: backend.togglePause() }
    Shortcut { sequence: "1"; enabled: !win.typing; onActivated: backend.setDemoScenario(0) }
    Shortcut { sequence: "2"; enabled: !win.typing; onActivated: backend.setDemoScenario(1) }
    Shortcut { sequence: "3"; enabled: !win.typing; onActivated: backend.setDemoScenario(2) }
    Shortcut { sequence: "4"; enabled: !win.typing; onActivated: backend.setDemoScenario(3) }
    Shortcut { sequence: "5"; enabled: !win.typing; onActivated: backend.setDemoScenario(4) }
    Shortcut { sequence: "Q"; enabled: !win.typing; onActivated: Qt.quit() }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Top Cockpit Status Bar.
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 48
                color: theme.light
                       ? Qt.darker(theme.background, 1.06)
                       : (theme.colors.dark_background || Qt.darker(theme.background, 1.15))

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 10

                    Label {
                        text: "STARMFD"
                        font.pixelSize: 13
                        font.bold: true
                        font.letterSpacing: 1.8
                        color: theme.accent
                    }

                    // Active Telemetry Mode Pill.
                    Rectangle {
                        objectName: "modeBadge"
                        implicitWidth: modeLbl.implicitWidth + 16
                        implicitHeight: 24
                        radius: Math.min(4, theme.radius)
                        color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.16)
                        border.color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.55)
                        border.width: 1

                        Label {
                            id: modeLbl
                            objectName: "modeLabel"
                            anchors.centerIn: parent
                            text: win.modeLabel(backend.activeMode)
                            font.pixelSize: 11
                            font.bold: true
                            font.letterSpacing: 1.0
                            color: win.brightColor
                        }
                    }

                    // Live Demo Scenario Switcher (only shown while in demo mode).
                    RowLayout {
                        visible: backend.demoMode
                        spacing: 4

                        Repeater {
                            model: [
                                { id: 0, text: qsTr("Flight") },
                                { id: 1, text: qsTr("Combat/QT") },
                                { id: 2, text: qsTr("Turret") },
                                { id: 3, text: qsTr("On-Foot") },
                                { id: 4, text: qsTr("EVA") }
                            ]
                            delegate: Rectangle {
                                required property var modelData
                                readonly property bool selected: backend.demoScenario === modelData.id
                                implicitWidth: scLbl.implicitWidth + 14
                                implicitHeight: 24
                                radius: Math.min(4, theme.radius)
                                color: selected ? theme.accent : "transparent"
                                border.color: selected ? theme.accent : (theme.colors.selection || win.mutedColor)
                                border.width: 1

                                Label {
                                    id: scLbl
                                    anchors.centerIn: parent
                                    text: modelData.text
                                    font.pixelSize: 11
                                    font.bold: selected
                                    color: selected ? theme.accentForeground : win.mutedColor
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: backend.setDemoScenario(modelData.id)
                                }
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    // Pause Pill.
                    Rectangle {
                        visible: backend.paused
                        objectName: "pausedBadge"
                        implicitWidth: pauseLbl.implicitWidth + 14
                        implicitHeight: 24
                        radius: Math.min(4, theme.radius)
                        color: Qt.rgba(win.warnColor.r, win.warnColor.g, win.warnColor.b, 0.2)
                        border.color: win.warnColor
                        border.width: 1

                        Label {
                            id: pauseLbl
                            anchors.centerIn: parent
                            text: qsTr("PAUSED")
                            font.pixelSize: 10
                            font.bold: true
                            color: win.warnColor
                        }
                    }

                    // Game Pause Menu indicator.
                    Label {
                        visible: backend.hasFrame && backend.gameMenuOpen
                        text: qsTr("MENU OPEN")
                        font.pixelSize: 10
                        font.bold: true
                        color: win.warnColor
                    }

                    // Live Hz indicator.
                    Label {
                        visible: backend.hasFrame && backend.frameRateHz > 0
                        text: win.fmtNum(backend.frameRateHz, 0) + " Hz"
                        font.pixelSize: 11
                        color: win.mutedColor
                    }

                    // Connection Status Button (opens ConnectDialog).
                    Rectangle {
                        id: connectionPill
                        objectName: "connectionPill"
                        implicitWidth: connRow.implicitWidth + 18
                        implicitHeight: 28
                        radius: Math.min(4, theme.radius)
                        readonly property color stColor: win.connectionColor(backend.connectionState)
                        color: Qt.rgba(stColor.r, stColor.g, stColor.b, 0.14)
                        border.color: Qt.rgba(stColor.r, stColor.g, stColor.b, 0.55)
                        border.width: 1

                        RowLayout {
                            id: connRow
                            anchors.centerIn: parent
                            spacing: 6

                            Rectangle {
                                implicitWidth: 8
                                implicitHeight: 8
                                radius: 4
                                color: connectionPill.stColor
                            }

                            Label {
                                objectName: "connectionLabel"
                                text: win.connectionLabel(backend.connectionState)
                                font.pixelSize: 11
                                font.bold: true
                                color: connectionPill.stColor
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: connectDialog.open()
                        }
                    }

                    // Shortcuts Help Button.
                    Rectangle {
                        implicitWidth: 28
                        implicitHeight: 28
                        radius: Math.min(4, theme.radius)
                        color: "transparent"
                        border.color: theme.colors.selection || win.mutedColor
                        border.width: 1

                        Label {
                            anchors.centerIn: parent
                            text: "?"
                            font.pixelSize: 12
                            font.bold: true
                            color: win.mutedColor
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: help.opened ? help.close() : help.open()
                        }
                    }
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: theme.colors.selection || win.mutedColor
                }
            }

            // Main Mode-Aware Telemetry Display.
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: win.modeIndex

                // 0: Standby / Setup / Main Menu.
                Item {
                    StandbyView {
                        anchors.fill: parent
                        anchors.margins: 16
                        onOpenConnectDialog: connectDialog.open()
                    }
                }

                // 1: Ship Flight & Surface Vehicle.
                Item {
                    FlightView {
                        anchors.fill: parent
                        anchors.margins: 16
                    }
                }

                // 2: Manned Turret Gunner.
                Item {
                    TurretView {
                        anchors.fill: parent
                        anchors.margins: 16
                    }
                }

                // 3: On-Foot FPS & EVA Zero-G.
                Item {
                    ActorView {
                        anchors.fill: parent
                        anchors.margins: 16
                    }
                }
            }

            // Optional Performance & Network Telemetry Strip (when GameDebugInfo is enabled).
            Rectangle {
                visible: backend.showDebugBar && !!backend.debugInfo.present
                Layout.fillWidth: true
                implicitHeight: 30
                color: theme.light
                       ? Qt.darker(theme.background, 1.06)
                       : (theme.colors.dark_background || Qt.darker(theme.background, 1.15))

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: theme.colors.selection || win.mutedColor
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 16

                    Label {
                        text: "FPS " + win.fmtNum(backend.debugInfo.fps || 0, 0)
                        font.pixelSize: 11
                        font.bold: true
                        color: (backend.debugInfo.fps || 0) < 30 ? win.warnColor : win.goodColor
                    }

                    Label {
                        text: win.fmtNum(backend.debugInfo.frameTimeMs || 0, 1) + " ms"
                        font.pixelSize: 11
                        color: win.mutedColor
                    }

                    Label {
                        visible: !!backend.debugInfo.hasGpu
                        text: "GPU " + win.fmtNum(backend.debugInfo.gpuMs || 0, 1) + " ms"
                        font.pixelSize: 11
                        color: win.mutedColor
                    }

                    Label {
                        visible: !!backend.debugInfo.hasVram
                        text: "VRAM " + (backend.debugInfo.vramUsedMb || 0) + "/" + (backend.debugInfo.vramBudgetMb || 0) + " MiB"
                        font.pixelSize: 11
                        color: win.mutedColor
                    }

                    Label {
                        visible: !!backend.debugInfo.hasServer
                        text: qsTr("Server %1 FPS").arg(win.fmtNum(backend.debugInfo.serverFps || 0, 1))
                        font.pixelSize: 11
                        font.bold: true
                        color: (backend.debugInfo.serverFps || 0) < 15 ? win.warnColor : win.infoColor
                    }

                    Label {
                        visible: !!backend.debugInfo.hasNetwork
                        text: qsTr("Ping %1 ms").arg(win.fmtNum(backend.debugInfo.pingMs || 0, 0))
                        font.pixelSize: 11
                        color: win.mutedColor
                    }

                    Item { Layout.fillWidth: true }

                    Label {
                        visible: (backend.debugInfo.shardName || "").length > 0
                        text: backend.debugInfo.shardName || ""
                        font.pixelSize: 11
                        color: win.mutedColor
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    ConnectDialog {
        id: connectDialog
        rightToLeft: win.rightToLeft
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection || theme.accent
            border.width: 1
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Label {
                text: qsTr("Keyboard Shortcuts")
                font.pixelSize: 15
                font.bold: true
                color: win.brightColor
                Layout.bottomMargin: 4
            }

            Repeater {
                model: [
                    { keys: "C", action: qsTr("Configure telemetry connection and passphrase") },
                    { keys: "D", action: qsTr("Toggle live demo mode") },
                    { keys: "1 \u2013 5", action: qsTr("Preview Flight, Combat/QT, Turret, On-Foot, or EVA") },
                    { keys: "Space", action: qsTr("Pause or resume live telemetry updates") },
                    { keys: "R", action: qsTr("Reconnect to Star Citizen telemetry") },
                    { keys: "P", action: qsTr("Show or hide performance and network bar") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 64
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
