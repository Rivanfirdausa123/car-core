import QtQuick
import Vehicle 1.0
import "Theme.js" as Theme
import "Icons.js" as Icons

// Climate along the bottom, as climate-panel puts it on the bus. Read only;
// the controls stay in that program.
Item {
    id: bar

    implicitHeight: 96

    readonly property bool live: Car.climatePanelOnline
    readonly property bool on: live && Car.climatePower

    Rectangle {
        anchors.fill: parent
        color: Theme.surface
    }
    Rectangle {
        width: parent.width
        height: 1
        color: Theme.edge
    }

    component Setpoint: Row {
        property real value: NaN
        spacing: 4

        Text {
            id: number
            text: bar.on ? Theme.setpoint(parent.value) : "– –"
            color: bar.on ? Theme.tempColor(parent.value) : Theme.dim
            font.family: Theme.font
            font.pixelSize: 44
            font.weight: Font.Light
            Behavior on color { ColorAnimation { duration: 300 } }
        }
        Text {
            visible: bar.on && parent.value > 15.5 && parent.value < 28.5
            anchors.top: number.top
            anchors.topMargin: 6
            text: "°"
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 22
        }
    }

    Setpoint {
        anchors.left: parent.left
        anchors.leftMargin: 32
        anchors.verticalCenter: parent.verticalCenter
        value: Car.driverSetpoint
    }

    Column {
        anchors.centerIn: parent
        spacing: 8

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 14

            Icon {
                width: 26
                height: 26
                anchors.verticalCenter: parent.verticalCenter
                fill: Icons.fan.fill
                color: bar.on && Car.fanSpeed > 0 ? Theme.text : Theme.dim

                RotationAnimation on rotation {
                    running: bar.on && Car.fanSpeed > 0
                    loops: Animation.Infinite
                    from: 0
                    to: 360
                    duration: 2400 / Math.max(1, Car.fanSpeed)
                }
            }
            Row {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4
                Repeater {
                    model: 7
                    Rectangle {
                        width: 10
                        height: 4 + index * 2
                        anchors.bottom: parent.bottom
                        radius: 1.5
                        color: bar.on && index < Car.fanSpeed ? Theme.text : Theme.edge
                    }
                }
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: bar.on && Car.climateAuto
                text: "AUTO"
                color: Theme.led
                font.family: Theme.font
                font.pixelSize: 15
                font.weight: Font.Medium
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: !bar.live ? "Climate off"
                : isNaN(Car.cabinTemp) ? "" : "Inside " + Car.cabinTemp.toFixed(1) + "°"
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 15
        }
    }

    Setpoint {
        anchors.right: parent.right
        anchors.rightMargin: 32
        anchors.verticalCenter: parent.verticalCenter
        value: Car.passengerSetpoint
    }
}
