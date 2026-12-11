import QtQuick
import Vehicle 1.0
import Style 1.0
import QtQuick.Controls

// Flat slider with a thin track, in the same style as the climate panel.
// `actual` draws a second, dimmer bar for where the hardware really is
// (a window still moving, for example).
Slider {
    id: control

    property real actual: value
    property color fillColor: Theme.led
    property bool showActual: false

    implicitWidth: 300
    implicitHeight: 44
    focusPolicy: Qt.NoFocus
    live: false

    background: Item {
        x: control.leftPadding
        y: control.topPadding
        width: control.availableWidth
        height: control.availableHeight

        Rectangle {
            id: track
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            height: 6
            radius: 3
            color: Theme.edge
        }

        // Where it really is
        Rectangle {
            visible: control.showActual
            anchors.verticalCenter: parent.verticalCenter
            height: 6
            radius: 3
            width: track.width * (control.actual - control.from) / (control.to - control.from)
            color: control.fillColor
            opacity: 0.35
        }

        // Where it was asked to go
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            height: 6
            radius: 3
            width: track.width * control.visualPosition
            color: control.fillColor
            opacity: control.showActual ? 0 : 1
        }

        // Tick per step when there are only a few
        Repeater {
            model: control.stepSize > 0 && (control.to - control.from) / control.stepSize <= 10
                   ? (control.to - control.from) / control.stepSize + 1 : 0
            Rectangle {
                x: index * (track.width / ((control.to - control.from) / control.stepSize)) - width / 2
                anchors.verticalCenter: parent.verticalCenter
                anchors.verticalCenterOffset: 12
                width: 2
                height: 5
                radius: 1
                color: Theme.dim
            }
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: 26
        height: 26
        radius: 13
        color: control.pressed ? control.fillColor : Theme.text
        border.color: Theme.background
        border.width: 3
    }
}
