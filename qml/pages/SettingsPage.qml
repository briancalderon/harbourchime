import QtQuick 2.2
import Sailfish.Silica 1.0

Page {
    id: settingsPage

    property bool _initialized: false
    property Item _lastFocusedControl: null
    property string liveRingerStatus: ""

    allowedOrientations: Orientation.All

    // Native Sailfish OS 5.3 soft keys:
    // Left = Back, Center = per-control Select / Toggle, Right = Test
    SoftKeys.left: SoftKeyAction {
        text: qsTr("Back")
        onTriggered: pageStack.pop()
    }
    SoftKeys.right: SoftKeyAction {
        text: qsTr("Test")
        onTriggered: appWindow.triggerTestChime()
    }

    function restoreFocus() {
        var target = (_lastFocusedControl && _lastFocusedControl.enabled && _lastFocusedControl.visible) ? _lastFocusedControl : repeatCombo
        target.forceActiveFocus()
    }

    function intervalIndexForMinutes(minutes) {
        switch (minutes) {
        case 15: return 0
        case 30: return 1
        case 45: return 2
        case 60:
        default: return 3
        }
    }

    function minutesForIntervalIndex(index) {
        switch (index) {
        case 0: return 15
        case 1: return 30
        case 2: return 45
        case 3:
        default: return 60
        }
    }

    function refreshRingerStatus() {
        liveRingerStatus = chimeEngine.ringerStatusSummary()
    }

    onStatusChanged: {
        if (status === PageStatus.Active) {
            refreshRingerStatus()
            restoreFocus()
        }
    }

    Component.onCompleted: {
        repeatCombo.currentIndex = intervalIndexForMinutes(chimeSettings.intervalMinutes)
        patternCombo.currentIndex = chimeSettings.vibrationPattern
        strengthCombo.currentIndex = chimeSettings.vibrationStrength
        refreshRingerStatus()
        _initialized = true
        repeatCombo.forceActiveFocus()
    }

    Timer {
        id: statusRefreshTimer
        interval: 2000
        repeat: true
        running: settingsPage.status === PageStatus.Active && chimeSettings.syncWithRingerVolume
        onTriggered: settingsPage.refreshRingerStatus()
    }

    SilicaFlickable {
        id: flickable

        anchors.fill: parent
        contentHeight: contentColumn.height + Theme.paddingLarge

        VerticalScrollDecorator { }

        Column {
            id: contentColumn
            width: parent.width

            PageHeader {
                title: qsTr("Settings")
            }

            ComboBox {
                id: repeatCombo
                width: parent.width
                label: qsTr("Repeat")
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = repeatCombo

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Select")
                    onTriggered: repeatCombo.clicked(null)
                }

                menu: ContextMenu {
                    MenuItem { text: qsTr("15 min") }
                    MenuItem { text: qsTr("30 min") }
                    MenuItem { text: qsTr("45 min") }
                    MenuItem { text: qsTr("60 min") }
                }

                onCurrentIndexChanged: {
                    if (settingsPage._initialized) {
                        chimeSettings.intervalMinutes = settingsPage.minutesForIntervalIndex(currentIndex)
                    }
                }
            }

            ValueButton {
                id: soundButton
                width: parent.width
                label: qsTr("Sound")
                value: chimeSettings.soundDisplayName
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = soundButton

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Select")
                    onTriggered: pageStack.push(Qt.resolvedUrl("SoundPickerPage.qml"))
                }

                onClicked: pageStack.push(Qt.resolvedUrl("SoundPickerPage.qml"))
            }

            TextSwitch {
                id: syncRingerSwitch
                width: parent.width
                text: qsTr("Sync with ringer volume")
                description: qsTr("Follow phone ringer volume, silent mode, and system vibration")
                automaticCheck: false
                checked: chimeSettings.syncWithRingerVolume
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = syncRingerSwitch

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Toggle")
                    onTriggered: {
                        chimeSettings.syncWithRingerVolume = !chimeSettings.syncWithRingerVolume
                        settingsPage.refreshRingerStatus()
                    }
                }

                onClicked: {
                    chimeSettings.syncWithRingerVolume = !chimeSettings.syncWithRingerVolume
                    settingsPage.refreshRingerStatus()
                }
            }

            Label {
                id: ringerStatusLabel
                width: parent.width - Theme.horizontalPageMargin * 2
                x: Theme.horizontalPageMargin
                bottomPadding: Theme.paddingSmall
                visible: chimeSettings.syncWithRingerVolume
                text: settingsPage.liveRingerStatus
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.highlightColor
                wrapMode: Text.Wrap
            }

            TextSwitch {
                id: dndSwitch
                width: parent.width
                text: qsTr("Obey Do Not Disturb")
                description: qsTr("Temporarily pauses all interruptions (visual, vibration, and sound)")
                automaticCheck: false
                checked: chimeSettings.obeyDoNotDisturb
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = dndSwitch

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Toggle")
                    onTriggered: chimeSettings.obeyDoNotDisturb = !chimeSettings.obeyDoNotDisturb
                }

                onClicked: chimeSettings.obeyDoNotDisturb = !chimeSettings.obeyDoNotDisturb
            }

            TextSwitch {
                id: notificationSwitch
                width: parent.width
                text: qsTr("Notification")
                description: qsTr("Show notification on chime")
                automaticCheck: false
                checked: chimeSettings.bannerEnabled
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = notificationSwitch

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Toggle")
                    onTriggered: chimeSettings.bannerEnabled = !chimeSettings.bannerEnabled
                }

                onClicked: chimeSettings.bannerEnabled = !chimeSettings.bannerEnabled
            }

            ComboBox {
                id: patternCombo
                width: parent.width
                label: qsTr("Vibration pattern")
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = patternCombo

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Select")
                    onTriggered: patternCombo.clicked(null)
                }

                menu: ContextMenu {
                    MenuItem { text: qsTr("Off") }
                    MenuItem { text: qsTr("Single short") }
                    MenuItem { text: qsTr("Single long") }
                    MenuItem { text: qsTr("Double short") }
                    MenuItem { text: qsTr("Double long") }
                }

                onCurrentIndexChanged: {
                    if (settingsPage._initialized) {
                        chimeSettings.vibrationPattern = currentIndex
                    }
                }
            }

            ComboBox {
                id: strengthCombo
                width: parent.width
                label: qsTr("Vibration strength")
                enabled: chimeSettings.vibrationEnabled
                onActiveFocusChanged: if (activeFocus) settingsPage._lastFocusedControl = strengthCombo

                SoftKeys.center: SoftKeyAction {
                    text: qsTr("Select")
                    onTriggered: strengthCombo.clicked(null)
                }

                menu: ContextMenu {
                    MenuItem { text: qsTr("Light") }
                    MenuItem { text: qsTr("Medium") }
                    MenuItem { text: qsTr("Strong") }
                }

                onCurrentIndexChanged: {
                    if (settingsPage._initialized) {
                        chimeSettings.vibrationStrength = currentIndex
                    }
                }
            }
        }
    }
}
