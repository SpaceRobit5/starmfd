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
    readonly property var c: backend.contract
    readonly property bool isGround: backend.activeMode === "ground"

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

    function fmtDist(meters) {
        var _lang = translator.language
        if (meters >= 1e9)
            return (meters / 1e9).toLocaleString(Qt.locale(), "f", 2) + " Gm"
        if (meters >= 1e6)
            return (meters / 1e6).toLocaleString(Qt.locale(), "f", 1) + " Mm"
        if (meters >= 1e3)
            return (meters / 1e3).toLocaleString(Qt.locale(), "f", 1) + " km"
        return Math.round(meters) + " m"
    }

    function fmtEta(sec) {
        var total = Math.max(0, Math.round(sec || 0))
        var m = Math.floor(total / 60)
        var s = total % 60
        return String(m).padStart(2, "0") + ":" + String(s).padStart(2, "0")
    }

    function healthColor(ratio) {
        if (ratio <= 0.25)
            return critColor
        if (ratio <= 0.55)
            return warnColor
        return goodColor
    }

    function gearText(state) {
        if (state === "deployed") return qsTr("Gear Down")
        if (state === "deploying") return qsTr("Gear Deploying")
        if (state === "retracting") return qsTr("Gear Retracting")
        return qsTr("Gear Up")
    }

    function qtStateText(state) {
        if (state === "aligning") return qsTr("Aligning")
        if (state === "traveling") return qsTr("Quantum Travel")
        if (state === "cooldown") return qsTr("Cooldown")
        if (state === "idle") return qsTr("Ready")
        return qsTr("Offline")
    }

    ColumnLayout {
        id: content
        width: root.width
        spacing: 10

        // Ship Identity & Tactical Header.
        MfdCard {
            Layout.fillWidth: true
            accentStripe: theme.accent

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
                            text: root.v.name || qsTr("Unknown Vehicle")
                            font.pixelSize: 20
                            font.bold: true
                            color: root.brightColor
                            elide: Text.ElideRight
                        }

                        Label {
                            visible: (root.v.manufacturer || "").length > 0
                            text: root.v.manufacturer || ""
                            font.pixelSize: 12
                            color: root.mutedColor
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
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

                // Mode & Law Badges.
                RowLayout {
                    spacing: 6

                    Rectangle {
                        visible: (root.v.masterMode || "").length > 0
                        implicitWidth: mmLbl.implicitWidth + 16
                        implicitHeight: 26
                        radius: Math.min(4, theme.radius)
                        color: root.v.masterMode === "NAV"
                               ? Qt.rgba(root.infoColor.r, root.infoColor.g, root.infoColor.b, 0.2)
                               : Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.2)
                        border.color: root.v.masterMode === "NAV" ? root.infoColor : theme.accent
                        border.width: 1

                        Label {
                            id: mmLbl
                            anchors.centerIn: parent
                            text: (root.v.masterMode || "") + (root.v.masterModeSpooled ? "" : " \u2026")
                            font.pixelSize: 11
                            font.bold: true
                            color: root.v.masterMode === "NAV" ? root.infoColor : theme.accent
                        }
                    }

                    Rectangle {
                        visible: (root.a.operatorMode || "").length > 0
                        implicitWidth: opLbl.implicitWidth + 14
                        implicitHeight: 26
                        radius: Math.min(4, theme.radius)
                        color: theme.colors.selection || "transparent"

                        Label {
                            id: opLbl
                            anchors.centerIn: parent
                            text: root.a.operatorMode || ""
                            font.pixelSize: 11
                            font.bold: true
                            color: root.brightColor
                        }
                    }

                    Rectangle {
                        visible: !!root.a.armisticeZone
                        implicitWidth: armLbl.implicitWidth + 14
                        implicitHeight: 26
                        radius: Math.min(4, theme.radius)
                        color: Qt.rgba(root.goodColor.r, root.goodColor.g, root.goodColor.b, 0.2)
                        border.color: root.goodColor
                        border.width: 1

                        Label {
                            id: armLbl
                            anchors.centerIn: parent
                            text: qsTr("Armistice")
                            font.pixelSize: 11
                            font.bold: true
                            color: root.goodColor
                        }
                    }

                    Rectangle {
                        visible: (root.a.crimeStat || 0) > 0
                        implicitWidth: csLbl.implicitWidth + 14
                        implicitHeight: 26
                        radius: Math.min(4, theme.radius)
                        color: Qt.rgba(root.critColor.r, root.critColor.g, root.critColor.b, 0.22)
                        border.color: root.critColor
                        border.width: 1

                        Label {
                            id: csLbl
                            anchors.centerIn: parent
                            text: qsTr("CS %1").arg(root.a.crimeStat || 0)
                            font.pixelSize: 11
                            font.bold: true
                            color: root.critColor
                        }
                    }
                }
            }
        }

        // Active Quantum Travel Banner (shown when spooling, traveling, or cooling down).
        MfdCard {
            visible: !!root.v.hasQuantum && (root.v.qtState === "aligning" || root.v.qtState === "traveling" || root.v.qtState === "cooldown")
            Layout.fillWidth: true
            accentStripe: root.infoColor

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                ColumnLayout {
                    spacing: 2
                    Label {
                        text: root.qtStateText(root.v.qtState)
                        font.pixelSize: 11
                        font.bold: true
                        font.letterSpacing: 1.1
                        color: root.infoColor
                    }
                    Label {
                        text: (root.v.qtDestination || "").length > 0 ? root.v.qtDestination : qsTr("Quantum Drive Active")
                        font.pixelSize: 16
                        font.bold: true
                        color: root.brightColor
                    }
                }

                BarMeter {
                    Layout.fillWidth: true
                    label: qsTr("Spool")
                    valueText: Math.round((root.v.qtSpool || 0) * 100) + "%"
                    ratio: root.v.qtSpool || 0
                    fillColor: root.infoColor
                }

                BarMeter {
                    Layout.fillWidth: true
                    label: qsTr("Calibration")
                    valueText: Math.round((root.v.qtCalibration || 0) * 100) + "%"
                    ratio: root.v.qtCalibration || 0
                    fillColor: theme.accent
                }

                ColumnLayout {
                    visible: !!root.v.qtHasEta || !!root.v.qtHasDist
                    spacing: 2
                    Label {
                        visible: !!root.v.qtHasDist
                        text: root.fmtDist(root.v.qtDistM || 0)
                        font.pixelSize: 15
                        font.bold: true
                        color: root.brightColor
                    }
                    Label {
                        visible: !!root.v.qtHasEta
                        text: qsTr("ETA %1").arg(root.fmtEta(root.v.qtEtaSec || 0))
                        font.pixelSize: 11
                        color: root.infoColor
                    }
                }
            }
        }

        // Primary 3-Column Instrumentation Row.
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            // Column 1: Velocity, G-Meter & Boost.
            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: root.isGround ? qsTr("PROPULSION") : qsTr("FLIGHT DYNAMICS")
                badge: root.v.boostEngaged ? qsTr("BOOST") : ""
                badgeColor: root.v.boostCritical ? root.critColor : root.warnColor

                ArcGauge {
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: 118
                    implicitHeight: 124
                    value: Math.min(1.0, (root.v.speed || 0) / (root.isGround ? 80.0 : (root.v.masterMode === "NAV" ? 1200.0 : 350.0)))
                    displayValue: root.fmtNum(root.isGround ? (root.v.speed || 0) * 3.6 : (root.v.speed || 0), 0)
                    unit: root.isGround ? "km/h" : "m/s"
                    label: qsTr("Velocity")
                    arcColor: root.v.boostEngaged ? root.warnColor : theme.accent
                }

                BarMeter {
                    Layout.fillWidth: true
                    label: qsTr("Boost Reserves")
                    valueText: Math.round((root.v.boostReserves || 0) * 100) + "%"
                    ratio: root.v.boostReserves || 0
                    fillColor: root.v.boostCritical ? root.critColor : (root.v.boostEngaged ? root.warnColor : theme.accent)
                }

                RowLayout {
                    visible: !!root.v.hasGMeter
                    Layout.fillWidth: true
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("G-Force")
                        font.pixelSize: 11
                        color: root.mutedColor
                    }
                    Label {
                        text: root.fmtNum(root.v.gCurrent || 0, 1) + " G"
                        font.pixelSize: 13
                        font.bold: true
                        color: (root.v.gCurrent || 0) >= 5.0 ? root.critColor
                               : ((root.v.gCurrent || 0) >= 3.0 ? root.warnColor : root.brightColor)
                    }
                    Label {
                        text: qsTr("Peak %1 G").arg(root.fmtNum(root.v.gPeak || 0, 1))
                        font.pixelSize: 11
                        color: root.mutedColor
                    }
                }
            }

            // Column 2: Navigation, Altitude & IFCS.
            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1.35
                title: qsTr("NAVIGATION & IFCS")
                badge: root.v.isLanded ? qsTr("LANDED") : (root.isGround ? qsTr("SURFACE") : qsTr("AIRBORNE"))
                badgeColor: root.v.isLanded ? root.goodColor : root.infoColor

                CompassTape {
                    Layout.fillWidth: true
                    heading: root.v.heading || 0
                }

                // Altitude / Radar Alt / VSI / Atmo numeric grid.
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 6

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Label { text: "ALT"; font.pixelSize: 10; font.bold: true; color: root.mutedColor }
                        Label {
                            text: root.v.hasAltitude ? root.fmtDist(root.v.altitude) : "\u2014"
                            font.pixelSize: 15
                            font.bold: true
                            color: root.brightColor
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Label { text: "RALT"; font.pixelSize: 10; font.bold: true; color: root.mutedColor }
                        Label {
                            text: (root.v.radarAltitude || 0) > 0.1 ? root.fmtDist(root.v.radarAltitude) : "\u2014"
                            font.pixelSize: 15
                            font.bold: true
                            color: (root.v.radarAltitude || 0) > 0.1 && (root.v.radarAltitude || 0) < 150 ? root.warnColor : root.brightColor
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Label { text: "VSI"; font.pixelSize: 10; font.bold: true; color: root.mutedColor }
                        Label {
                            text: ((root.v.vsi || 0) >= 0 ? "+" : "") + root.fmtNum(root.v.vsi || 0, 1) + " m/s"
                            font.pixelSize: 13
                            font.bold: true
                            color: root.brightColor
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Label { text: "ATMO"; font.pixelSize: 10; font.bold: true; color: root.mutedColor }
                        Label {
                            text: (root.v.atmoDensity || 0) > 0.001
                                  ? root.fmtNum(root.v.atmoDensity, 2) + " kg/m\u00B3"
                                  : qsTr("Vacuum")
                            font.pixelSize: 13
                            font.bold: true
                            color: root.brightColor
                        }
                    }
                }

                // IFCS & Mechanical State Pills.
                Flow {
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: {
                            var list = []
                            var cpl = root.v.coupled || {}
                            if (cpl.enabled)
                                list.push({ label: cpl.active ? qsTr("Coupled") : qsTr("Decoupled"), active: true, warn: !cpl.active })
                            if (root.v.hasGear)
                                list.push({ label: root.gearText(root.v.gear), active: root.v.gear !== "retracted", warn: root.v.gear === "deploying" || root.v.gear === "retracting" })
                            if (root.v.hasVtol && root.v.vtol !== "retracted")
                                list.push({ label: "VTOL", active: true, warn: false })
                            var cr = root.v.cruiseMode || {}
                            if (cr.enabled)
                                list.push({ label: qsTr("Cruise"), active: !!cr.active, warn: false })
                            var gs = root.v.gSafe || {}
                            if (gs.enabled)
                                list.push({ label: "G-SAFE", active: !!gs.active, warn: !gs.active })
                            var esp = root.v.esp || {}
                            if (esp.enabled)
                                list.push({ label: "ESP", active: !!esp.active, warn: false })
                            var lim = root.v.speedLimiter || {}
                            if (lim.enabled)
                                list.push({ label: qsTr("Limiter"), active: !!lim.active, warn: false })
                            if (root.v.lightsEnabled)
                                list.push({ label: qsTr("Lights"), active: true, warn: false })
                            if (root.v.hasDoors)
                                list.push({ label: root.v.doorOpen ? qsTr("Doors Open") : (root.v.doorLocked ? qsTr("Locked") : qsTr("Doors Closed")), active: !root.v.doorOpen, warn: !!root.v.doorOpen })
                            return list
                        }
                        delegate: Rectangle {
                            required property var modelData
                            implicitWidth: chipLbl.implicitWidth + 12
                            implicitHeight: 22
                            radius: Math.min(4, theme.radius)
                            color: modelData.warn
                                   ? Qt.rgba(root.warnColor.r, root.warnColor.g, root.warnColor.b, 0.2)
                                   : (modelData.active
                                      ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.16)
                                      : (theme.colors.dark_background || Qt.darker(theme.background, 1.1)))
                            border.color: modelData.warn
                                          ? root.warnColor
                                          : (modelData.active ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.5)
                                                              : (theme.colors.selection || root.mutedColor))
                            border.width: 1

                            Label {
                                id: chipLbl
                                anchors.centerIn: parent
                                text: modelData.label
                                font.pixelSize: 10
                                font.bold: true
                                color: modelData.warn ? root.warnColor : (modelData.active ? root.brightColor : root.mutedColor)
                            }
                        }
                    }
                }
            }

            // Column 3: Shields, Hull & Fuel.
            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: qsTr("DEFENSE & FUEL")
                badge: root.v.hasQuantum ? root.qtStateText(root.v.qtState) : ""
                badgeColor: root.v.qtState === "traveling" || root.v.qtState === "aligning" ? root.infoColor : root.mutedColor

                ShieldDiagram {
                    visible: !!root.v.hasShields
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: 112
                    implicitHeight: 112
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

                BarMeter {
                    Layout.fillWidth: true
                    label: qsTr("Hydrogen Fuel")
                    valueText: Math.round((root.v.hydrogenFuel || 0) * 100) + "%"
                    ratio: root.v.hydrogenFuel || 0
                    fillColor: (root.v.hydrogenFuel || 0) < 0.2 ? root.critColor : root.infoColor
                }

                BarMeter {
                    visible: !!root.v.hasQuantumFuel
                    Layout.fillWidth: true
                    label: qsTr("Quantum Fuel")
                    valueText: Math.round((root.v.quantumFuel || 0) * 100) + "%"
                    ratio: root.v.quantumFuel || 0
                    fillColor: theme.accent
                }
            }
        }

        // Bottom Tactical Row: Annunciators + Power (Left) & Weapons + Pilot/Contract (Right).
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            MfdCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                title: qsTr("ANNUNCIATORS & POWER")

                AnnunciatorGrid {
                    visible: !!root.v.hasAnnunciators
                    Layout.fillWidth: true
                    items: root.v.annunciators || []
                }

                // 9-Bus Power Matrix.
                GridLayout {
                    visible: !!root.v.hasPower
                    Layout.fillWidth: true
                    columns: 3
                    columnSpacing: 6
                    rowSpacing: 6

                    Repeater {
                        model: {
                            var p = root.v.power || {}
                            return [
                                { name: qsTr("Reactors"), on: !!p.powerplants },
                                { name: qsTr("Engines"), on: !!p.engines },
                                { name: qsTr("Weapons"), on: !!p.weapons },
                                { name: qsTr("Coolers"), on: !!p.coolers },
                                { name: qsTr("Life Supp."), on: !!p.lifeSupport },
                                { name: qsTr("Gravity"), on: !!p.gravity },
                                { name: qsTr("Sensors"), on: !!p.sensors },
                                { name: qsTr("Shield Gen"), on: !!p.shieldGen },
                                { name: qsTr("Emitters"), on: !!p.shieldEmit }
                            ]
                        }
                        delegate: Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: 24
                            radius: Math.min(3, theme.radius)
                            color: theme.colors.dark_background || Qt.darker(theme.background, 1.1)
                            border.color: modelData.on
                                          ? Qt.rgba(root.goodColor.r, root.goodColor.g, root.goodColor.b, 0.35)
                                          : (theme.colors.selection || root.mutedColor)
                            border.width: 1

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 6

                                Rectangle {
                                    implicitWidth: 7
                                    implicitHeight: 7
                                    radius: 3.5
                                    color: modelData.on ? root.goodColor : root.mutedColor
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    font.pixelSize: 10
                                    font.bold: modelData.on
                                    color: modelData.on ? root.brightColor : root.mutedColor
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
            }

            // Right: Weapons, Countermeasures, Pilot Vitals & Tracked Contract.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1.1
                spacing: 12

                MfdCard {
                    visible: !!root.w.present
                    Layout.fillWidth: true
                    title: qsTr("WEAPONS & COUNTERMEASURES")
                    badge: root.w.presetName || ""

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Repeater {
                            model: root.w.items || []
                            delegate: RowLayout {
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 8

                                Rectangle {
                                    implicitWidth: 8
                                    implicitHeight: 8
                                    radius: 4
                                    color: modelData.ready ? root.goodColor
                                           : (modelData.powered ? root.warnColor : root.mutedColor)
                                }

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.name || ""
                                    font.pixelSize: 12
                                    color: modelData.inPreset ? root.brightColor : root.mutedColor
                                    elide: Text.ElideRight
                                }

                                Label {
                                    text: modelData.ready ? qsTr("RDY") : (modelData.powered ? qsTr("WAIT") : qsTr("OFF"))
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: modelData.ready ? root.goodColor
                                           : (modelData.powered ? root.warnColor : root.mutedColor)
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        Label {
                            text: qsTr("Decoys: %1").arg(root.w.decoys || 0)
                            font.pixelSize: 11
                            font.bold: true
                            color: (root.w.decoys || 0) <= 5 ? root.warnColor : root.infoColor
                        }

                        Label {
                            text: qsTr("Noise: %1").arg(root.w.noise || 0)
                            font.pixelSize: 11
                            font.bold: true
                            color: (root.w.noise || 0) <= 2 ? root.warnColor : root.infoColor
                        }

                        Item { Layout.fillWidth: true }

                        Label {
                            visible: !!root.w.gimbalsLocked
                            text: qsTr("Fixed")
                            font.pixelSize: 10
                            font.bold: true
                            color: root.mutedColor
                        }

                        Label {
                            visible: !!root.w.staggeredFire
                            text: qsTr("Staggered")
                            font.pixelSize: 10
                            font.bold: true
                            color: theme.accent
                        }
                    }
                }

                // Compact Pilot Vitals & Tracked Contract Strip.
                MfdCard {
                    visible: !!root.a.present
                    Layout.fillWidth: true
                    title: root.c.present ? qsTr("TRACKED CONTRACT & PILOT") : qsTr("PILOT VITALS")

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14

                        Label {
                            text: qsTr("HP %1%").arg(Math.round((root.a.health || 0) * 100))
                            font.pixelSize: 12
                            font.bold: true
                            color: root.healthColor(root.a.health || 0)
                        }
                        Label {
                            text: qsTr("O2 %1%").arg(Math.round((root.a.oxygen || 0) * 100))
                            font.pixelSize: 12
                            font.bold: true
                            color: root.infoColor
                        }
                        Label {
                            text: Math.round(root.a.heartRate || 0) + " BPM"
                            font.pixelSize: 12
                            color: root.brightColor
                        }
                        Label {
                            text: root.fmtNum(root.a.bodyTemp || 37.0, 1) + " \u00B0C"
                            font.pixelSize: 12
                            color: root.mutedColor
                        }
                        Item { Layout.fillWidth: true }
                    }

                    ColumnLayout {
                        visible: !!root.c.present
                        Layout.fillWidth: true
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: root.c.title || ""
                                font.pixelSize: 12
                                font.bold: true
                                color: theme.accent
                                elide: Text.ElideRight
                            }
                            Label {
                                visible: (root.c.total || 0) > 0
                                text: (root.c.completed || 0) + "/" + (root.c.total || 0)
                                font.pixelSize: 11
                                font.bold: true
                                color: root.mutedColor
                            }
                        }

                        Label {
                            visible: (root.c.objective || "").length > 0
                            Layout.fillWidth: true
                            text: root.c.objective || ""
                            font.pixelSize: 11
                            color: root.mutedColor
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }
        }
    }
}
