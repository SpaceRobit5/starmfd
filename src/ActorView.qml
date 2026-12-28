import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Flickable {
    id: root
    contentWidth: width
    contentHeight: content.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    readonly property var a: backend.actor
    readonly property var c: backend.contract
    readonly property bool isEva: backend.activeMode === "eva"

    readonly property color mutedColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)
    readonly property color brightColor: theme.colors.bright_foreground || theme.foreground
    readonly property color goodColor: theme.colors.green || "#9ece6a"
    readonly property color warnColor: theme.colors.yellow || "#e0af68"
    readonly property color critColor: theme.colors.red || "#f7768e"
    readonly property color infoColor: theme.colors.cyan || theme.accent

    function fmtNum(val, decimals) {
        var _lang = translator.language
        return Number(val || 0).toLocaleString(Qt.locale(), "f", decimals)
    }

    function fmtCredits(val) {
        var _lang = translator.language
        return Number(val || 0).toLocaleString(Qt.locale(), "f", 0) + " aUEC"
    }

    function fmtEta(sec) {
        var total = Math.max(0, Math.round(sec || 0))
        var m = Math.floor(total / 60)
        var s = total % 60
        return String(m).padStart(2, "0") + ":" + String(s).padStart(2, "0")
    }

    function vitalColor(ratio) {
        if (ratio <= 0.25) return critColor
        if (ratio <= 0.50) return warnColor
        return goodColor
    }

    function intoxText(level) {
        if (level >= 3) return qsTr("Overdosed")
        if (level === 2) return qsTr("Intoxicated")
        if (level === 1) return qsTr("Mildly Intoxicated")
        return qsTr("Sober")
    }

    function eventText(type) {
        if (type === "spawn") return qsTr("Character spawned")
        if (type === "dead") return qsTr("Character incapacitated / dead")
        if (type === "enter_seat") return qsTr("Entered seat")
        if (type === "leave_seat") return qsTr("Left seat")
        if (type === "respawn") return qsTr("Respawned")
        if (type === "downed") return qsTr("Incapacitated")
        return type
    }

    ColumnLayout {
        id: content
        width: root.width
        spacing: 12

        // Character Identity, Location & Economy Header.
        MfdCard {
            Layout.fillWidth: true
            accentStripe: root.isEva ? root.infoColor : theme.accent

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            text: (root.a.playerName || "").length > 0 ? root.a.playerName : qsTr("Citizen")
                            font.pixelSize: 20
                            font.bold: true
                            color: root.brightColor
                        }
                        Rectangle {
                            implicitWidth: locModeLbl.implicitWidth + 14
                            implicitHeight: 22
                            radius: Math.min(4, theme.radius)
                            color: root.isEva
                                   ? Qt.rgba(root.infoColor.r, root.infoColor.g, root.infoColor.b, 0.22)
                                   : Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                            border.color: root.isEva ? root.infoColor : theme.accent
                            border.width: 1
                            Label {
                                id: locModeLbl
                                anchors.centerIn: parent
                                text: root.isEva ? qsTr("EVA ZERO-G") : qsTr("ON FOOT")
                                font.pixelSize: 10
                                font.bold: true
                                color: root.isEva ? root.infoColor : theme.accent
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            visible: (root.a.locationPath || "").length > 0
                            text: root.a.locationPath || ""
                            font.pixelSize: 12
                            color: root.infoColor
                            elide: Text.ElideRight
                        }
                        Label {
                            visible: (root.a.jurisdiction || "").length > 0
                            text: "\u2022 " + (root.a.jurisdiction || "")
                            font.pixelSize: 11
                            color: root.mutedColor
                            elide: Text.ElideRight
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                ColumnLayout {
                    spacing: 4
                    Label {
                        Layout.alignment: Qt.AlignRight
                        text: root.fmtCredits(root.a.uecBalance || 0)
                        font.pixelSize: 16
                        font.bold: true
                        color: theme.accent
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignRight
                        spacing: 6

                        Rectangle {
                            visible: !!root.a.armisticeZone
                            implicitWidth: aLbl.implicitWidth + 12
                            implicitHeight: 20
                            radius: Math.min(4, theme.radius)
                            color: Qt.rgba(root.goodColor.r, root.goodColor.g, root.goodColor.b, 0.18)
                            border.color: root.goodColor
                            border.width: 1
                            Label {
                                id: aLbl
                                anchors.centerIn: parent
                                text: qsTr("Armistice")
                                font.pixelSize: 10
                                font.bold: true
                                color: root.goodColor
                            }
                        }

                        Rectangle {
                            visible: (root.a.crimeStat || 0) > 0
                            implicitWidth: csLbl.implicitWidth + 12
                            implicitHeight: 20
                            radius: Math.min(4, theme.radius)
                            color: Qt.rgba(root.critColor.r, root.critColor.g, root.critColor.b, 0.22)
                            border.color: root.critColor
                            border.width: 1
                            Label {
                                id: csLbl
                                anchors.centerIn: parent
                                text: qsTr("CS %1").arg(root.a.crimeStat || 0)
                                font.pixelSize: 10
                                font.bold: true
                                color: root.critColor
                            }
                        }
                    }
                }
            }
        }

        // Biometrics Card: 4 Arc Gauges + Heart Rate / Body Temp / Status.
        MfdCard {
            Layout.fillWidth: true
            title: root.isEva ? qsTr("SUIT LIFE SUPPORT & BIOMETRICS") : qsTr("BIOMETRICS & VITALS")
            badge: root.intoxText(root.a.intoxicationLevel || 0)
            badgeColor: (root.a.intoxicationLevel || 0) > 0 ? root.warnColor : root.goodColor

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ArcGauge {
                    Layout.fillWidth: true
                    implicitHeight: 132
                    value: root.a.health || 0
                    displayValue: Math.round((root.a.health || 0) * 100) + "%"
                    label: qsTr("Health")
                    arcColor: root.vitalColor(root.a.health || 0)
                }

                ArcGauge {
                    Layout.fillWidth: true
                    implicitHeight: 132
                    value: root.a.oxygen || 0
                    displayValue: Math.round((root.a.oxygen || 0) * 100) + "%"
                    label: qsTr("Oxygen")
                    arcColor: (root.a.oxygen || 0) <= 0.3 ? root.critColor : root.infoColor
                }

                ArcGauge {
                    Layout.fillWidth: true
                    implicitHeight: 132
                    value: root.a.thirst || 0
                    displayValue: Math.round((root.a.thirst || 0) * 100) + "%"
                    label: qsTr("Hydration")
                    arcColor: (root.a.thirst || 0) <= 0.25 ? root.warnColor : theme.accent
                }

                ArcGauge {
                    Layout.fillWidth: true
                    implicitHeight: 132
                    value: root.a.hunger || 0
                    displayValue: Math.round((root.a.hunger || 0) * 100) + "%"
                    label: qsTr("Nutrition")
                    arcColor: (root.a.hunger || 0) <= 0.25 ? root.warnColor : root.goodColor
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: theme.colors.selection || root.mutedColor
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 24

                ColumnLayout {
                    spacing: 1
                    Label { text: qsTr("Heart Rate"); font.pixelSize: 10; color: root.mutedColor }
                    Label {
                        text: Math.round(root.a.heartRate || 0) + " BPM"
                        font.pixelSize: 16
                        font.bold: true
                        color: (root.a.heartRate || 0) >= 120 ? root.warnColor : root.brightColor
                    }
                }

                ColumnLayout {
                    spacing: 1
                    Label { text: qsTr("Body Temperature"); font.pixelSize: 10; color: root.mutedColor }
                    Label {
                        text: root.fmtNum(root.a.bodyTemp || 37.0, 1) + " \u00B0C"
                        font.pixelSize: 16
                        font.bold: true
                        color: ((root.a.bodyTemp || 37.0) < 35.5 || (root.a.bodyTemp || 37.0) > 38.5) ? root.warnColor : root.brightColor
                    }
                }

                ColumnLayout {
                    spacing: 1
                    Label { text: qsTr("Local Gravity"); font.pixelSize: 10; color: root.mutedColor }
                    Label {
                        text: root.fmtNum(root.a.gravity || 0, 2) + " G"
                        font.pixelSize: 16
                        font.bold: true
                        color: root.isEva ? root.infoColor : root.brightColor
                    }
                }

                Item { Layout.fillWidth: true }
            }
        }

        // Bottom Row: Environment Hazards (Left) & Tracked Contract (Right).
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: qsTr("ENVIRONMENT & HAZARDS")

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 38
                    radius: Math.min(4, theme.radius)
                    color: root.a.breathable
                           ? Qt.rgba(root.goodColor.r, root.goodColor.g, root.goodColor.b, 0.16)
                           : Qt.rgba(root.critColor.r, root.critColor.g, root.critColor.b, 0.18)
                    border.color: root.a.breathable ? root.goodColor : root.critColor
                    border.width: 1

                    Label {
                        anchors.centerIn: parent
                        text: root.a.breathable ? qsTr("Breathable Atmosphere") : qsTr("Unbreathable — Helmet Required")
                        font.pixelSize: 12
                        font.bold: true
                        color: root.a.breathable ? root.goodColor : root.critColor
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 14
                    rowSpacing: 10

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { text: qsTr("External Temp"); font.pixelSize: 11; color: root.mutedColor }
                        Label {
                            text: root.fmtNum(root.a.externalTemp || 0, 1) + " \u00B0C"
                            font.pixelSize: 16
                            font.bold: true
                            color: ((root.a.externalTemp || 0) < -30 || (root.a.externalTemp || 0) > 60) ? root.warnColor : root.brightColor
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { text: qsTr("Pressure"); font.pixelSize: 11; color: root.mutedColor }
                        Label {
                            text: root.fmtNum(root.a.pressure || 0, 2) + " atm"
                            font.pixelSize: 16
                            font.bold: true
                            color: (root.a.pressure || 0) < 0.05 ? root.infoColor : root.brightColor
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { text: qsTr("Radiation"); font.pixelSize: 11; color: root.mutedColor }
                        Label {
                            text: (root.a.radiationRate || 0) > 0.001
                                  ? root.fmtNum(root.a.radiationRate, 2) + " REM"
                                  : qsTr("Nominal")
                            font.pixelSize: 15
                            font.bold: true
                            color: (root.a.radiationRate || 0) > 0.25 ? root.warnColor : root.goodColor
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label { text: qsTr("Gravity"); font.pixelSize: 11; color: root.mutedColor }
                        Label {
                            text: (root.a.gravity || 0) < 0.01 ? qsTr("Zero-G") : root.fmtNum(root.a.gravity, 2) + " G"
                            font.pixelSize: 15
                            font.bold: true
                            color: root.brightColor
                        }
                    }
                }
            }

            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1.15
                title: qsTr("TRACKED CONTRACT")
                badge: root.c.present && root.c.hasTimer ? root.fmtEta(root.c.remainingSec) : ""
                badgeColor: root.warnColor

                ColumnLayout {
                    visible: !!root.c.present
                    Layout.fillWidth: true
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: root.c.title || ""
                        font.pixelSize: 16
                        font.bold: true
                        color: root.brightColor
                        wrapMode: Text.Wrap
                    }

                    Label {
                        visible: (root.c.giverName || "").length > 0
                        Layout.fillWidth: true
                        text: qsTr("Contractor: %1").arg(root.c.giverName || "")
                        font.pixelSize: 11
                        color: theme.accent
                    }

                    Label {
                        visible: (root.c.objective || "").length > 0
                        Layout.fillWidth: true
                        text: root.c.objective || ""
                        font.pixelSize: 13
                        color: theme.foreground
                        wrapMode: Text.Wrap
                    }

                    BarMeter {
                        visible: (root.c.total || 0) > 0
                        Layout.fillWidth: true
                        label: qsTr("Objectives")
                        valueText: (root.c.completed || 0) + " / " + (root.c.total || 0)
                        ratio: (root.c.total || 0) > 0 ? (root.c.completed || 0) / root.c.total : 0
                        fillColor: theme.accent
                    }
                }

                Label {
                    visible: !root.c.present
                    Layout.fillWidth: true
                    text: qsTr("No contract currently tracked.")
                    font.pixelSize: 13
                    color: root.mutedColor
                    wrapMode: Text.Wrap
                }

                ColumnLayout {
                    visible: backend.recentEvents.length > 0
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        text: qsTr("RECENT EVENTS")
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.0
                        color: root.mutedColor
                    }

                    Repeater {
                        model: backend.recentEvents
                        delegate: Label {
                            required property var modelData
                            Layout.fillWidth: true
                            text: "\u2022 " + root.eventText(modelData.type)
                            font.pixelSize: 11
                            color: root.mutedColor
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
