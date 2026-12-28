import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Dialog {
    id: dlg
    objectName: "connectDialog"
    anchors.centerIn: Overlay.overlay
    modal: true
    title: qsTr("Star Citizen Telemetry Connection")
    Material.roundedScale: theme.radius
    standardButtons: Dialog.NoButton

    property bool rightToLeft: false
    property string validationError: ""
    property bool revealPassphrase: false

    background: Rectangle {
        color: theme.background
        border.color: theme.colors.selection || theme.accent
        border.width: 1
        radius: theme.radius
    }

    onOpened: {
        endpointField.text = backend.endpoint
        passphraseField.text = backend.passphrase
        validationError = ""
        revealPassphrase = false
        passphraseField.forceActiveFocus()
    }

    function submit() {
        var err = backend.connectLive(endpointField.text, passphraseField.text)
        if (err === "invalid_endpoint") {
            validationError = qsTr("Enter a valid host:port such as 127.0.0.1:2942.")
            return
        }
        if (err === "passphrase_too_long") {
            validationError = qsTr("Passphrase must be 128 characters or fewer.")
            return
        }
        if (err === "passphrase_non_ascii") {
            validationError = qsTr("Passphrase may contain only printable ASCII characters.")
            return
        }
        validationError = ""
        dlg.accept()
    }

    ColumnLayout {
        implicitWidth: 400
        spacing: 12
        LayoutMirroring.enabled: dlg.rightToLeft
        LayoutMirroring.childrenInherit: true

        Label {
            Layout.fillWidth: true
            text: qsTr("Connect to Star Citizen's local gRPC server. Paste the passphrase from Options \u203A Comms, FOIP, VR & Head Tracking.")
            font.pixelSize: 12
            color: theme.colors.dark_foreground || theme.foreground
            wrapMode: Text.Wrap
        }

        TextField {
            id: endpointField
            objectName: "endpointField"
            Layout.fillWidth: true
            placeholderText: qsTr("Endpoint (default 127.0.0.1:2942)")
            Material.roundedScale: theme.radius
            onAccepted: dlg.submit()
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            TextField {
                id: passphraseField
                objectName: "passphraseField"
                Layout.fillWidth: true
                placeholderText: qsTr("Game Telemetry Passphrase")
                echoMode: dlg.revealPassphrase ? TextInput.Normal : TextInput.Password
                Material.roundedScale: theme.radius
                onAccepted: dlg.submit()
            }

            Button {
                text: dlg.revealPassphrase ? qsTr("Hide") : qsTr("Show")
                Material.roundedScale: theme.radius
                focusPolicy: Qt.NoFocus
                onClicked: dlg.revealPassphrase = !dlg.revealPassphrase
            }
        }

        Label {
            visible: dlg.validationError.length > 0
            Layout.fillWidth: true
            text: dlg.validationError
            font.pixelSize: 12
            color: theme.colors.red || "#f7768e"
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Cancel")
                Material.roundedScale: theme.radius
                focusPolicy: Qt.NoFocus
                onClicked: dlg.reject()
            }

            Button {
                id: saveConnectBtn
                objectName: "saveConnectButton"
                text: qsTr("Connect")
                highlighted: true
                Material.roundedScale: theme.radius
                focusPolicy: Qt.NoFocus
                onClicked: dlg.submit()
                contentItem: Label {
                    text: saveConnectBtn.text
                    font: saveConnectBtn.font
                    color: theme.accentForeground
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
