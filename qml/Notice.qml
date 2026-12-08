import QtQuick
import Vehicle 1.0
import "Theme.js" as Theme

// Short message above the climate bar, e.g. "Stop the car first".
Rectangle {
    id: pill

    readonly property bool shown: Car.notice !== ""
    property real restY: 0

    width: label.implicitWidth + 48
    height: 44
    radius: 22
    color: Theme.raised
    border.color: Theme.led
    opacity: shown ? 1 : 0
    y: shown ? restY : restY + 24

    Behavior on opacity { NumberAnimation { duration: 200 } }
    Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }

    Text {
        id: label
        anchors.centerIn: parent
        text: Car.notice
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 17
    }

    Connections {
        target: Car
        function onNoticeChanged() {
            if (Car.notice !== "")
                hold.restart()
        }
    }
    Timer {
        id: hold
        interval: 2800
        onTriggered: Car.clearNotice()
    }
}
