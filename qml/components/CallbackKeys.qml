pragma Singleton
import QtQuick 2.2

QtObject {
    id: callbackKeys

    // Centralized Commodore Callback 8020 key classification.
    // IMPORTANT: F1, F2, and F3 are strictly reserved for system-wide commands
    // on the Callback 8020 and are NEVER bound or consumed by this app.

    function isReservedSystemKey(key) {
        return key === Qt.Key_F1
                || key === Qt.Key_F2
                || key === Qt.Key_F3
    }

    function isUp(key) {
        return key === Qt.Key_Up
    }

    function isDown(key) {
        return key === Qt.Key_Down
    }

    function isLeft(key) {
        return key === Qt.Key_Left
    }

    function isRight(key) {
        return key === Qt.Key_Right
    }

    // Center D-pad press / Middle selector soft key
    function isMiddleSelect(key) {
        return key === Qt.Key_Return
                || key === Qt.Key_Enter
                || key === Qt.Key_Select
                || key === Qt.Key_Space
    }

    // Left selector soft key (Exit on main screen, Back inside submenus/pages)
    // Call/end phone buttons (Qt.Key_Yes / Qt.Key_No) are intentionally NOT mapped.
    function isLeftSelector(key) {
        return key === Qt.Key_Back
                || key === Qt.Key_Escape
                || key === Qt.Key_Cancel
                || key === Qt.Key_Context1
    }

    // Right selector soft key (contextual secondary action: Test / Preview / Apply)
    // Call/end phone buttons (Qt.Key_Yes / Qt.Key_No) are intentionally NOT mapped.
    function isRightSelector(key) {
        return key === Qt.Key_Menu
                || key === Qt.Key_Context2
                || key === Qt.Key_Context3
    }

    // Dispatch a KeyEvent to a page's handler map.
    // Returns true if consumed, false if passed through to the system.
    function dispatch(event, handlers) {
        if (!event) {
            return false
        }

        if (isReservedSystemKey(event.key)) {
            event.accepted = false
            return false
        }

        if (isUp(event.key) && handlers.onUp) {
            handlers.onUp()
            event.accepted = true
            return true
        }
        if (isDown(event.key) && handlers.onDown) {
            handlers.onDown()
            event.accepted = true
            return true
        }
        if (isLeft(event.key) && handlers.onLeft) {
            if (handlers.onLeft() !== false) {
                event.accepted = true
                return true
            }
            return false
        }
        if (isRight(event.key) && handlers.onRight) {
            if (handlers.onRight() !== false) {
                event.accepted = true
                return true
            }
            return false
        }
        if (isMiddleSelect(event.key) && handlers.onMiddle) {
            handlers.onMiddle()
            event.accepted = true
            return true
        }
        if (isLeftSelector(event.key) && handlers.onLeftSoftKey) {
            handlers.onLeftSoftKey()
            event.accepted = true
            return true
        }
        if (isRightSelector(event.key) && handlers.onRightSoftKey) {
            handlers.onRightSoftKey()
            event.accepted = true
            return true
        }

        return false
    }
}
