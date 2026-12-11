import QtQuick
import Vehicle 1.0
import Style 1.0

// Home screen tile: symbol, name, current state. The LED on top is lit
// while the function is on, same as the buttons on the climate panel.
Item {
    id: tile

    property string iconFill: ""
    property string iconStroke: ""
    property string label: ""
    property string value: ""
    property bool lit: false
    property bool available: true
    signal clicked()

    implicitWidth: 224
    implicitHeight: 108
    opacity: available ? 1 : 0.4

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: area.pressed ? Theme.pressed : Theme.raised
        border.color: Theme.edge
        Behavior on color { ColorAnimation { duration: 90 } }
    }

    Rectangle {
        x: 20
        y: 8
        width: 30
        height: 3
        radius: 1.5
        color: tile.lit ? Theme.led : Theme.edge
        Behavior on color { ColorAnimation { duration: 140 } }
    }

    Icon {
        x: 18
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: 4
        width: 40
        height: 40
        fill: tile.iconFill
        stroke: tile.iconStroke
        color: tile.lit ? Theme.text : Theme.muted
    }

    Column {
        x: 76
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: 4
        spacing: 3

        Text {
            text: tile.label
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 19
        }
        Text {
            text: tile.value
            visible: text !== ""
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 15
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        enabled: tile.available
        onClicked: tile.clicked()
    }
}
