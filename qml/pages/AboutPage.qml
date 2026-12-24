import QtQuick 2.2
import Sailfish.Silica 1.0
import "../components"

Page {
    id: aboutPage

    allowedOrientations: Orientation.All

    SoftKeys.left: SoftKeyAction {
        text: qsTr("Back")
        onTriggered: pageStack.pop()
    }
    SoftKeys.center: SoftKeyAction { }
    SoftKeys.right: SoftKeyAction { }

    function restoreFocus() {
        aboutPage.forceActiveFocus()
    }

    onStatusChanged: {
        if (status === PageStatus.Active) {
            restoreFocus()
        }
    }

    Component.onCompleted: restoreFocus()

    PageHeader {
        title: qsTr("About")
    }

    Column {
        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: Theme.horizontalPageMargin
            rightMargin: Theme.horizontalPageMargin
        }
        spacing: Theme.paddingMedium

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: "/usr/share/icons/hicolor/128x128/apps/harbour-chime.png"
            width: Theme.iconSizeLarge
            height: Theme.iconSizeLarge
            fillMode: Image.PreserveAspectFit
        }

        Label {
            width: parent.width
            text: qsTr("Harbour Chime")
            font.pixelSize: Theme.fontSizeLarge
            color: Theme.highlightColor
            horizontalAlignment: Text.AlignHCenter
        }

        Label {
            width: parent.width
            text: qsTr("Version %1").arg(appWindow.appVersion)
            font.pixelSize: Theme.fontSizeMedium
            color: Theme.primaryColor
            horizontalAlignment: Text.AlignHCenter
        }

        Label {
            width: parent.width
            text: qsTr("Hourly Chime App for Sailfish OS")
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.secondaryColor
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }

        SectionHeader {
            text: qsTr("Notes")
        }

        Label {
            width: parent.width
            text: qsTr("This app may contain code written and modified by AI, such as Google Gemini and Anti-Gravity. Use this software at your own discretion and your own risk when modifying your device, such as the Commodore Callback. Enabling developer mode may interfere with the ability to use your device and warranty.")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            wrapMode: Text.Wrap
        }
    }

    Keys.onPressed: {
        CallbackKeys.dispatch(event, {
            onLeftSoftKey: function() {
                pageStack.pop()
            }
        })
    }
}
