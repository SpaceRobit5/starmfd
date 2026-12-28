import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Flickable {
    id: root
    contentWidth: width
    contentHeight: content.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    readonly property var v: backend.vehicle
    readonly property var a: backend.actor
    readonly property var w: backend.weapons
    readonly property var t: backend.turret

    readonly property color mutedColor: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)
    readonly property color brightColor: theme.colors.bright_foreground || theme.foreground
    readonly property color goodColor: theme.colors.green || "#9ece6a"
    readonly property color warnColor: theme.colors.yellow || "#e0af68"
    readonly property color critColor: theme.colors.red || "#f7768e"
    readonly property color infoColor: theme.colors.cyan || theme.accent

    function healthColor(ratio) {
        if (ratio <= 0.25) return critColor
        if (ratio <= 0.55) return warnColor
        return goodColor
    }

    ColumnLayout {
        id: content
        width: root.width
        spacing: 12

        // Turret Station Header.
        MfdCard {
            Layout.fillWidth: true
            accentStripe: root.warnColor

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        text: (root.a.seatName || "").length > 0 ? root.a.seatName : qsTr("Manned Turret")
                        font.pixelSize: 20
                        font.bold: true
                        color: root.brightColor
                        elide: Text.ElideRight
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            visible: (root.v.name || "").length > 0
                            text: root.v.name || ""
                            font.pixelSize: 12
                            font.bold: true
                            color: theme.accent
                        }
                        Label {
                            visible: (root.a.locationPath || "").length > 0
                            text: "\u2022 " + (root.a.locationPath || "")
                            font.pixelSize: 12
                            color: root.mutedColor
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }

                Rectangle {
                    implicitWidth: nvgLbl.implicitWidth + 16
                    implicitHeight: 28
                    radius: Math.min(4, theme.radius)
                    color: root.t.lightAmplification
                           ? Qt.rgba(root.goodColor.r, root.goodColor.g, root.goodColor.b, 0.22)
                           : (theme.colors.dark_background || Qt.darker(theme.background, 1.1))
                    border.color: root.t.lightAmplification ? root.goodColor : (theme.colors.selection || root.mutedColor)
                    border.width: 1

                    Label {
                        id: nvgLbl
                        anchors.centerIn: parent
                        text: root.t.lightAmplification ? qsTr("NVG ON") : qsTr("NVG OFF")
                        font.pixelSize: 11
                        font.bold: true
                        color: root.t.lightAmplification ? root.goodColor : root.mutedColor
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            // Left: Weapons & Fire Control.
            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1.35
                title: qsTr("TURRET FIRE CONTROL")
                badge: root.w.presetName || ""

                Flow {
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: [
                            { label: qsTr("Staggered Fire"), on: !!root.w.staggeredFire },
                            { label: qsTr("Lag Pips"), on: !!root.w.lagPips },
                            { label: qsTr("Precision Lines"), on: !!root.w.precisionLines },
                            { label: qsTr("Magnified UI"), on: !!root.w.magnifiedUi },
                            { label: qsTr("Gimbals Locked"), on: !!root.w.gimbalsLocked }
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            implicitWidth: fcLbl.implicitWidth + 12
                            implicitHeight: 24
                            radius: Math.min(4, theme.radius)
                            color: modelData.on
                                   ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                                   : (theme.colors.dark_background || Qt.darker(theme.background, 1.1))
                            border.color: modelData.on ? theme.accent : (theme.colors.selection || root.mutedColor)
                            border.width: 1

                            Label {
                                id: fcLbl
                                anchors.centerIn: parent
                                text: modelData.label
                                font.pixelSize: 11
                                font.bold: modelData.on
                                color: modelData.on ? root.brightColor : root.mutedColor
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Repeater {
                        model: root.w.items || []
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 48
                            radius: Math.min(4, theme.radius)
                            color: theme.colors.dark_background || Qt.darker(theme.background, 1.1)
                            border.color: modelData.ready ? root.goodColor
                                          : (modelData.powered ? root.warnColor : (theme.colors.selection || root.mutedColor))
                            border.width: 1

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 10

                                Rectangle {
                                    implicitWidth: 10
                                    implicitHeight: 10
                                    radius: 5
                                    color: modelData.ready ? root.goodColor
                                           : (modelData.powered ? root.warnColor : root.mutedColor)
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData.name || ""
                                        font.pixelSize: 13
                                        font.bold: true
                                        color: root.brightColor
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: modelData.inPreset ? qsTr("Active Weapon Group") : qsTr("Standby Mount")
                                        font.pixelSize: 10
                                        color: root.mutedColor
                                    }
                                }

                                Label {
                                    text: modelData.ready ? qsTr("READY") : (modelData.powered ? qsTr("CHARGING") : qsTr("OFFLINE"))
                                    font.pixelSize: 11
                                    font.bold: true
                                    color: modelData.ready ? root.goodColor
                                           : (modelData.powered ? root.warnColor : root.mutedColor)
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 16
                    Label {
                        text: qsTr("Ship Decoys: %1").arg(root.w.decoys || 0)
                        font.pixelSize: 12
                        font.bold: true
                        color: root.infoColor
                    }
                    Label {
                        text: qsTr("Ship Noise: %1").arg(root.w.noise || 0)
                        font.pixelSize: 12
                        font.bold: true
                        color: root.infoColor
                    }
                    Item { Layout.fillWidth: true }
                }
            }

            // Right: Host Ship Defense & Gunner Vitals.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                spacing: 12

                MfdCard {
                    visible: !!root.v.present
                    Layout.fillWidth: true
                    title: qsTr("HOST SHIP DEFENSE")

                    ShieldDiagram {
                        visible: !!root.v.hasShields
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: 140
                        implicitHeight: 140
                        level: root.v.shieldLevel || 0
                        faces: root.v.shieldFaces || []
                    }

                    BarMeter {
                        visible: !!root.v.hasHealth
                        Layout.fillWidth: true
                        label: qsTr("Hull Integrity")
                        valueText: Math.round((root.v.health || 0) * 100) + "%"
                        ratio: root.v.health || 0
                        fillColor: root.healthColor(root.v.health || 0)
                    }

                    AnnunciatorGrid {
                        visible: !!root.v.hasAnnunciators
                        Layout.fillWidth: true
                        items: root.v.annunciators || []
                    }
                }

                MfdCard {
                    visible: !!root.a.present
                    Layout.fillWidth: true
                    title: qsTr("GUNNER VITALS")

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14
                        Label {
                            text: qsTr("HP %1%").arg(Math.round((root.a.health || 0) * 100))
                            font.pixelSize: 13
                            font.bold: true
                            color: root.healthColor(root.a.health || 0)
                        }
                        Label {
                            text: qsTr("O2 %1%").arg(Math.round((root.a.oxygen || 0) * 100))
                            font.pixelSize: 13
                            font.bold: true
                            color: root.infoColor
                        }
                        Label {
                            text: Math.round(root.a.heartRate || 0) + " BPM"
                            font.pixelSize: 13
                            color: root.brightColor
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
        }
    }
}
