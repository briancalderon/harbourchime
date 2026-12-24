import QtQuick 2.2
import Sailfish.Silica 1.0
import "../components"

Page {
    id: mainPage
    objectName: "mainPageRoot"

    // Keep native Ambience wallpaper visible; disallow swipe-back off root page
    backNavigation: false
    allowedOrientations: Orientation.All

    // Native Sailfish OS 5.3 soft keys:
    // Left = Exit, Center = Enable / Disable, Right = Options (via SoftKeys.menu)
    SoftKeys.left: SoftKeyAction {
        text: qsTr("Exit")
        onTriggered: Qt.quit()
    }
    SoftKeys.center: SoftKeyAction {
        text: chimeSettings.enabled ? qsTr("Disable") : qsTr("Enable")
        onTriggered: chimeSettings.enabled = !chimeSettings.enabled
    }
    SoftKeys.menu: Component {
        ContextMenu {
            MenuItem {
                text: chimeSettings.enabled ? qsTr("Disable") : qsTr("Enable")
                onClicked: chimeSettings.enabled = !chimeSettings.enabled
            }
            MenuItem {
                text: qsTr("Settings")
                onDelayedClick: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }
            MenuItem {
                text: qsTr("About")
                onDelayedClick: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
        }
    }

    function restoreFocus() {
        mainPage.forceActiveFocus()
    }

    onStatusChanged: {
        if (status === PageStatus.Active) {
            appWindow.liveNextChimeText = chimeSettings.computeNextChimeText()
            chimeScheduler.refreshStatus()
            restoreFocus()
        }
    }

    Component.onCompleted: restoreFocus()

    PageHeader {
        id: header
        title: qsTr("Chime")
    }

    Column {
        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            verticalCenterOffset: Theme.paddingMedium
            leftMargin: Theme.horizontalPageMargin
            rightMargin: Theme.horizontalPageMargin
        }
        spacing: Theme.paddingSmall

        Label {
            width: parent.width
            text: chimeSettings.enabled ? qsTr("Active") : qsTr("Inactive")
            font.pixelSize: Theme.fontSizeExtraLarge
            color: chimeSettings.enabled ? Theme.highlightColor : Theme.secondaryColor
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
        }

        Label {
            width: parent.width
            visible: chimeSettings.enabled
            text: qsTr("Next chime at %1").arg(appWindow.liveNextChimeText)
            font.pixelSize: Theme.fontSizeMedium
            color: Theme.primaryColor
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
        }
    }

    // Fallback key handler when OS soft-key filter is not active (never intercepts F1-F3)
    Keys.onPressed: {
        CallbackKeys.dispatch(event, {
            onMiddle: function() {
                chimeSettings.enabled = !chimeSettings.enabled
            },
            onLeftSoftKey: function() {
                Qt.quit()
            }
        })
    }
}
