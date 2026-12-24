import QtQuick 2.2
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import "../components"

Page {
    id: soundPickerPage

    allowedOrientations: Orientation.All

    readonly property bool canPreviewFocused: {
        var key = currentItemKey()
        if (key === "cuckoo") {
            return true
        }
        if (key === "custom") {
            return chimeSettings.customSoundPath.length > 0
        }
        return false
    }

    SoftKeys.left: SoftKeyAction {
        text: qsTr("Back")
        onTriggered: {
            chimeEngine.stopSound()
            pageStack.pop()
        }
    }
    SoftKeys.center: SoftKeyAction {
        text: qsTr("Select")
        onTriggered: soundPickerPage.activateFocused()
    }
    SoftKeys.right: SoftKeyAction {
        text: qsTr("Preview")
        enabled: soundPickerPage.canPreviewFocused
        onTriggered: soundPickerPage.previewFocused()
    }

    function restoreFocus() {
        listView.forceActiveFocus()
    }

    onStatusChanged: {
        if (status === PageStatus.Active) {
            syncInitialIndex()
            restoreFocus()
        } else if (status === PageStatus.Deactivating) {
            chimeEngine.stopSound()
        }
    }

    Component.onCompleted: {
        syncInitialIndex()
        restoreFocus()
    }

    function syncInitialIndex() {
        if (chimeSettings.soundMode === "none") {
            listView.currentIndex = 1
        } else if (chimeSettings.soundMode === "custom") {
            listView.currentIndex = 2
        } else {
            listView.currentIndex = 0
        }
    }

    function currentItemKey() {
        if (listView.currentIndex < 0 || listView.currentIndex >= soundModel.count) {
            return ""
        }
        return soundModel.get(listView.currentIndex).key
    }

    function customFileSubtitle() {
        if (chimeSettings.customSoundPath.length === 0) {
            return ""
        }
        var parts = chimeSettings.customSoundPath.split("/")
        return parts.length > 0 ? parts[parts.length - 1] : chimeSettings.customSoundPath
    }

    function previewFocused() {
        var key = currentItemKey()
        if (key === "cuckoo") {
            chimeEngine.playSound(chimeSettings.bundledSoundPath)
        } else if (key === "custom" && chimeSettings.customSoundPath.length > 0) {
            chimeEngine.playSound(chimeSettings.customSoundPath)
        } else {
            chimeEngine.stopSound()
        }
    }

    function activateFocused() {
        var key = currentItemKey()
        if (key === "cuckoo") {
            chimeSettings.soundMode = "default"
            chimeEngine.playSound(chimeSettings.resolvedSoundPath)
            pageStack.pop()
        } else if (key === "silent") {
            chimeEngine.stopSound()
            chimeSettings.soundMode = "none"
            pageStack.pop()
        } else if (key === "custom") {
            chimeEngine.stopSound()
            pageStack.push(filePickerComponent)
        }
    }

    Component {
        id: filePickerComponent
        FilePickerPage {
            title: qsTr("Select sound")
            nameFilters: [ "*.wav", "*.ogg", "*.oga", "*.mp3", "*.flac", "*.m4a", "*.aac", "*.opus" ]
            onSelectedContentPropertiesChanged: {
                if (selectedContentProperties && selectedContentProperties.filePath) {
                    chimeSettings.customSoundPath = selectedContentProperties.filePath
                }
            }
        }
    }

    ListModel {
        id: soundModel

        ListElement { key: "cuckoo"; section: "Built-in" }
        ListElement { key: "silent"; section: "Other" }
        ListElement { key: "custom"; section: "Other" }
    }

    SilicaListView {
        id: listView

        anchors.fill: parent
        clip: true
        focus: true
        currentIndex: 0
        keyNavigationWraps: true
        highlightFollowsCurrentItem: true
        model: soundModel

        header: PageHeader {
            title: qsTr("Sound")
        }

        section.property: "section"
        section.delegate: SectionHeader {
            text: section === "Built-in" ? qsTr("Built-in") : qsTr("Other")
        }

        delegate: NavRow {
            focused: listView.currentIndex === index
            title: {
                if (model.key === "cuckoo") return qsTr("Cuckoo")
                if (model.key === "silent") return qsTr("Silent")
                return qsTr("Custom")
            }
            subtitle: model.key === "custom" ? soundPickerPage.customFileSubtitle() : ""
            showChevron: model.key === "custom"
            showCheckmark: (model.key === "cuckoo" && chimeSettings.soundMode === "default")
                           || (model.key === "silent" && chimeSettings.soundMode === "none")
                           || (model.key === "custom" && chimeSettings.soundMode === "custom")

            onClicked: {
                listView.currentIndex = index
                soundPickerPage.activateFocused()
            }
        }

        VerticalScrollDecorator { }

        Keys.onPressed: {
            CallbackKeys.dispatch(event, {
                onUp: function() {
                    listView.decrementCurrentIndex()
                    listView.positionViewAtIndex(listView.currentIndex, ListView.Contain)
                },
                onDown: function() {
                    listView.incrementCurrentIndex()
                    listView.positionViewAtIndex(listView.currentIndex, ListView.Contain)
                },
                onMiddle: function() {
                    soundPickerPage.activateFocused()
                },
                onLeftSoftKey: function() {
                    chimeEngine.stopSound()
                    pageStack.pop()
                },
                onRightSoftKey: function() {
                    soundPickerPage.previewFocused()
                }
            })
        }
    }
}
