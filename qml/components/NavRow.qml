import QtQuick 2.2
import Sailfish.Silica 1.0

// Native Silica list row optimized for physical D-pad focus + touch.
// Uses pure Ambience theme colors with no opaque custom backgrounds.
BackgroundItem {
    id: rowItem

    property string title: ""
    property string subtitle: ""
    property string valueText: ""
    property bool focused: false
    property bool isToggle: false
    property bool checked: false
    property bool showChevron: false
    property bool showCheckmark: false
    property bool accentAction: false
    property bool dimmed: false

    width: parent ? parent.width : Screen.width
    height: Math.max(Theme.itemSizeSmall, contentColumn.implicitHeight + Theme.paddingMedium * 1.4)
    highlighted: down || focused

    // Subtle Silica focus strip on the left edge when focused via D-pad
    Rectangle {
        visible: rowItem.focused
        anchors {
            left: parent.left
            top: parent.top
            bottom: parent.bottom
            topMargin: Theme.paddingSmall / 2
            bottomMargin: Theme.paddingSmall / 2
        }
        width: Math.max(4, Math.round(Theme.paddingSmall * 0.5))
        radius: width / 2
        color: Theme.highlightColor
    }

    Item {
        id: rightSlot
        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
        }
        width: {
            if (rowItem.isToggle) return switchVisual.width
            if (rowItem.showCheckmark) return checkIcon.width
            if (rowItem.valueText.length > 0) return valueRow.implicitWidth
            if (rowItem.showChevron) return chevronIcon.width
            return 0
        }
        height: parent.height

        // Compact native Silica switch indicator (read-only visual; row click/D-pad toggles)
        GlassItem {
            id: switchVisual
            visible: rowItem.isToggle
            anchors.centerIn: parent
            width: Theme.itemSizeExtraSmall * 0.65
            height: width
            dimmed: !rowItem.checked
            color: rowItem.checked
                   ? Theme.highlightColor
                   : Theme.secondaryColor
            falloffRadius: rowItem.checked ? 0.22 : 0.14
            radius: rowItem.checked ? 0.28 : 0.18
            cache: false
        }

        // Value label + optional right chevron for submenu rows
        Row {
            id: valueRow
            visible: !rowItem.isToggle && !rowItem.showCheckmark && rowItem.valueText.length > 0
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.paddingSmall / 2

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: rowItem.valueText
                font.pixelSize: Theme.fontSizeSmall
                color: rowItem.focused
                       ? Theme.highlightColor
                       : Theme.secondaryHighlightColor
                truncationMode: TruncationMode.Fade
                maximumLineCount: 1
            }

            Image {
                visible: rowItem.showChevron
                anchors.verticalCenter: parent.verticalCenter
                source: "image://theme/icon-m-right?" + (rowItem.focused ? Theme.highlightColor : Theme.secondaryColor)
                width: Theme.iconSizeSmall
                height: Theme.iconSizeSmall
            }
        }

        Image {
            id: chevronIcon
            visible: !rowItem.isToggle && !rowItem.showCheckmark && rowItem.valueText.length === 0 && rowItem.showChevron
            anchors.centerIn: parent
            source: "image://theme/icon-m-right?" + (rowItem.focused ? Theme.highlightColor : Theme.secondaryColor)
            width: Theme.iconSizeSmall
            height: Theme.iconSizeSmall
        }

        Image {
            id: checkIcon
            visible: rowItem.showCheckmark
            anchors.centerIn: parent
            source: "image://theme/icon-s-installed?" + Theme.highlightColor
            width: Theme.iconSizeSmall
            height: Theme.iconSizeSmall
        }
    }

    Column {
        id: contentColumn
        anchors {
            left: parent.left
            leftMargin: Theme.horizontalPageMargin
            right: rightSlot.left
            rightMargin: rightSlot.width > 0 ? Theme.paddingMedium : 0
            verticalCenter: parent.verticalCenter
        }
        spacing: Math.round(Theme.paddingSmall * 0.25)

        Label {
            width: parent.width
            text: rowItem.title
            font.pixelSize: Theme.fontSizeMedium
            font.bold: rowItem.accentAction
            color: {
                if (rowItem.dimmed) return Theme.secondaryColor
                if (rowItem.focused || rowItem.accentAction) return Theme.highlightColor
                return Theme.primaryColor
            }
            truncationMode: TruncationMode.Fade
            maximumLineCount: 1
        }

        Label {
            visible: rowItem.subtitle.length > 0
            width: parent.width
            text: rowItem.subtitle
            font.pixelSize: Theme.fontSizeExtraSmall
            color: rowItem.focused
                   ? Theme.secondaryHighlightColor
                   : Theme.secondaryColor
            truncationMode: TruncationMode.Fade
            maximumLineCount: 1
        }
    }
}
