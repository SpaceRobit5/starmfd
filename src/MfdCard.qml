import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card
    property string title: ""
    property string badge: ""
    property color badgeColor: theme.accent
    property color accentStripe: "transparent"
    default property alias contentData: body.data

    readonly property color surfaceColor: {
        if (theme.light)
            return Qt.darker(theme.background, 1.04)
        return theme.colors.lighter_background || Qt.lighter(theme.background, 1.18)
    }
    readonly property color borderColor: theme.colors.selection || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.18)
    readonly property color subtleText: theme.colors.dark_foreground || Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.65)

    implicitWidth: innerLayout.implicitWidth + 24
    implicitHeight: innerLayout.implicitHeight + 24

    color: surfaceColor
    border.color: borderColor
    border.width: 1
    radius: theme.radius
    clip: true

    Rectangle {
        visible: card.accentStripe.a > 0
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 2
        color: card.accentStripe
    }

    ColumnLayout {
        id: innerLayout
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            visible: card.title.length > 0 || card.badge.length > 0
            Layout.fillWidth: true
            spacing: 8

            Label {
                Layout.fillWidth: true
                text: card.title
                font.pixelSize: 11
                font.bold: true
                font.letterSpacing: 1.2
                color: card.subtleText
                elide: Text.ElideRight
            }

            Rectangle {
                visible: card.badge.length > 0
                implicitWidth: badgeLabel.implicitWidth + 12
                implicitHeight: 20
                radius: Math.min(4, theme.radius)
                color: Qt.rgba(card.badgeColor.r, card.badgeColor.g, card.badgeColor.b, 0.18)
                border.color: Qt.rgba(card.badgeColor.r, card.badgeColor.g, card.badgeColor.b, 0.55)
                border.width: 1

                Label {
                    id: badgeLabel
                    anchors.centerIn: parent
                    text: card.badge
                    font.pixelSize: 10
                    font.bold: true
                    color: card.badgeColor
                }
            }
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8
        }
    }
}
