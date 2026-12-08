import QtQuick
import Vehicle 1.0
import "../Theme.js" as Theme

Column {
    spacing: 12

    Repeater {
        model: ["Eco", "Comfort", "Sport"]

        Rectangle {
            id: row
            readonly property bool active: index === Car.driveModeActual
            readonly property bool asked: index === Car.driveMode

            width: parent.width
            height: 84
            radius: 12
            color: area.pressed ? Theme.pressed : Theme.raised
            border.color: Theme.edge

            Text {
                x: 24
                anchors.verticalCenter: parent.verticalCenter
                text: modelData
                color: row.active ? Theme.text : Theme.muted
                font.family: Theme.font
                font.pixelSize: 26
            }

            // LED; blinks until the BCM has switched
            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 26
                anchors.verticalCenter: parent.verticalCenter
                width: 30
                height: 4
                radius: 2
                color: row.asked ? Theme.led : Theme.edge

                SequentialAnimation on opacity {
                    running: row.asked && !row.active
                    loops: Animation.Infinite
                    alwaysRunToEnd: true
                    NumberAnimation { to: 0.25; duration: 220 }
                    NumberAnimation { to: 1; duration: 220 }
                }
            }

            MouseArea {
                id: area
                anchors.fill: parent
                onClicked: Car.driveMode = index
            }
        }
    }
}
