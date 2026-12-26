import QtQuick 2.2
import Sailfish.Silica 1.0
import Nemo.Notifications 1.0
import "pages"
import "cover"

ApplicationWindow {
    id: appWindow

    readonly property string appVersion: "2"
    property string liveNextChimeText: chimeSettings.computeNextChimeText()

    // Respect system theme and Ambience wallpaper (no opaque custom background)
    initialPage: Component { MainPage { } }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    Connections {
        target: chimeSettings
        onScheduleParametersChanged: appWindow.liveNextChimeText = chimeSettings.computeNextChimeText()
    }

    // Restore keyboard/D-pad focus whenever the app returns from cover/background
    Connections {
        target: Qt.application
        onStateChanged: {
            if (Qt.application.state === Qt.ApplicationActive) {
                appWindow.liveNextChimeText = chimeSettings.computeNextChimeText()
                if (pageStack.currentPage) {
                    if (typeof pageStack.currentPage.restoreFocus === "function") {
                        pageStack.currentPage.restoreFocus()
                    } else {
                        pageStack.currentPage.forceActiveFocus()
                    }
                }
            }
        }
    }

    // Native Sailfish compact single-line status banner (Nemo.Notifications)
    // Keeping previewBody & remoteActions empty makes Lipstick select "showBanner"
    // (identical to the "Charging" / "MTP" top-edge status bar alert).
    Notification {
        id: chimeBanner
        appName: qsTr("Chime")
        appIcon: "harbour-chime"
        category: "x-nemo.general"
        isTransient: true
        maxContentLines: 1
        expireTimeout: 2500
    }

    // Periodic UI clock refresh so "Next chime at HH:MM" stays accurate on screen
    Timer {
        id: clockRefreshTimer
        interval: 30000
        repeat: true
        running: Qt.application.state === Qt.ApplicationActive
        onTriggered: {
            appWindow.liveNextChimeText = chimeSettings.computeNextChimeText()
            chimeScheduler.refreshStatus()
        }
    }

    function triggerTransientBanner(isTest) {
        chimeBanner.replacesId = 0
        chimeBanner.summary = ""
        chimeBanner.body = ""
        chimeBanner.previewSummary = chimeSettings.formatBannerSummary(isTest)
        chimeBanner.previewBody = ""
        chimeBanner.remoteActions = []
        chimeBanner.maxContentLines = 1
        chimeBanner.isTransient = true
        chimeBanner.publish()
    }

    function triggerVibration() {
        if (!chimeSettings.vibrationEnabled) {
            return
        }
        chimeEngine.triggerVibrationPattern(
            chimeSettings.vibrationPulseCount,
            chimeSettings.vibrationDurationMs,
            chimeSettings.vibrationGapMs
        )
    }

    function triggerTestChime() {
        if (chimeEngine.shouldSkipForDnd()) {
            return
        }
        var soundPath = chimeSettings.resolvedSoundPath
        if (soundPath.length > 0) {
            chimeEngine.playSound(soundPath)
        }
        if (chimeSettings.bannerEnabled) {
            triggerTransientBanner(true)
        }
        var shouldVibrate = chimeSettings.vibrationEnabled
                && (!chimeSettings.syncWithRingerVolume || chimeEngine.shouldVibrateForSystem())
        if (shouldVibrate) {
            triggerVibration()
        }
    }
}
