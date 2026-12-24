import QtQuick 2.2
import Sailfish.Silica 1.0

CoverBackground {
    id: coverPage

    Column {
        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: Theme.paddingMedium
            rightMargin: Theme.paddingMedium
        }
        spacing: Theme.paddingSmall

        Label {
            width: parent.width
            text: qsTr("Chime")
            font.pixelSize: Theme.fontSizeLarge
            color: Theme.highlightColor
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
        }

        Label {
            width: parent.width
            text: chimeSettings.enabled ? qsTr("Active") : qsTr("Inactive")
            font.pixelSize: Theme.fontSizeMedium
            color: chimeSettings.enabled ? Theme.primaryColor : Theme.secondaryColor
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
        }

        Label {
            width: parent.width
            visible: chimeSettings.enabled
            text: qsTr("Next: %1").arg(appWindow.liveNextChimeText)
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.secondaryHighlightColor
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
        }
    }

    CoverActionList {
        CoverAction {
            iconSource: chimeSettings.enabled
                        ? "image://theme/icon-cover-pause"
                        : "image://theme/icon-cover-play"
            onTriggered: chimeSettings.enabled = !chimeSettings.enabled
        }
        CoverAction {
            iconSource: "image://theme/icon-cover-refresh"
            onTriggered: appWindow.triggerTestChime()
        }
    }
}
