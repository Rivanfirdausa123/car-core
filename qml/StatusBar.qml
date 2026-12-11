import QtQuick
import Vehicle 1.0
import Style 1.0
import "Icons.js" as Icons

// Outside temperature, clock, light/dark button, CAN link. Holding the
// clock opens the service screen.
Item {
    id: bar

    signal serviceRequested()

    implicitHeight: 52

    property string clock: Qt.formatTime(new Date(), "hh:mm")

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: bar.clock = Qt.formatTime(new Date(), "hh:mm")
    }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 28
        anchors.verticalCenter: parent.verticalCenter
        text: isNaN(Car.outsideTemp) ? "" : Car.outsideTemp.toFixed(0) + "°C"
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 18
    }

    Text {
        id: time
        anchors.centerIn: parent
        text: bar.clock
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 20
        font.weight: Font.Medium

        MouseArea {
            anchors.fill: parent
            anchors.margins: -12
            pressAndHoldInterval: 1500
            onPressAndHold: bar.serviceRequested()
        }
    }

    // Only says something when the link is not fine
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 28
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        // Light / dark screen. Shows the current one.
        Item {
            anchors.verticalCenter: parent.verticalCenter
            width: 52
            height: 44

            Rectangle {
                anchors.fill: parent
                radius: 10
                color: Theme.pressed
                visible: themeArea.pressed
            }
            Icon {
                anchors.centerIn: parent
                width: 26
                height: 26
                fill: Theme.light ? Icons.sun.fill : Icons.moon.fill
                stroke: Theme.light ? Icons.sun.stroke : ""
                color: Theme.text
            }
            MouseArea {
                id: themeArea
                anchors.fill: parent
                onClicked: Display.toggle()
            }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: text !== ""
            text: Car.busName === "" ? "CAN off"
                : Car.busError !== "" ? "No CAN"
                : !Car.bcmOnline ? "No BCM" : ""
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 15
        }
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8
            height: 8
            radius: 4
            color: Car.busName === "" ? Theme.dim
                 : Car.busError !== "" ? Theme.fault
                 : Car.bcmOnline ? Theme.ok : Theme.warn
        }
    }
}
