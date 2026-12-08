import QtQuick
import Vehicle 1.0
import ".."
import "../controls"
import "../Theme.js" as Theme
import "../Icons.js" as Icons

// Laid out like the seats. One press runs the glass all the way, a second
// press stops it.
Item {
    id: sheet

    Grid {
        id: grid
        columns: 2
        columnSpacing: 16
        rowSpacing: 16

        Repeater {
            model: ["Driver", "Passenger", "Rear left", "Rear right"]

            Rectangle {
                readonly property int open: Car.windows[index] || 0

                width: (sheet.width - 16) / 2
                height: 128
                radius: 12
                color: Theme.raised
                border.color: Theme.edge

                Text {
                    x: 18
                    y: 16
                    text: modelData
                    color: Theme.text
                    font.family: Theme.font
                    font.pixelSize: 17
                }
                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 18
                    y: 16
                    text: parent.open === 0 ? "Closed" : parent.open + " %"
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 17
                }

                // how far it is open
                Rectangle {
                    x: 18
                    y: 48
                    width: parent.width - 36
                    height: 4
                    radius: 2
                    color: Theme.edge
                    Rectangle {
                        width: parent.width * parent.parent.open / 100
                        height: parent.height
                        radius: 2
                        color: Theme.blue
                    }
                }

                Row {
                    x: 12
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 10
                    spacing: 8

                    PanelButton {
                        width: (parent.parent.width - 32) / 2
                        height: 54
                        leds: 0
                        iconStroke: Icons.windowUp.stroke
                        onClicked: Car.windowUp(index)
                    }
                    PanelButton {
                        width: (parent.parent.width - 32) / 2
                        height: 54
                        leds: 0
                        iconStroke: Icons.windowDown.stroke
                        onClicked: Car.windowDown(index)
                    }
                }
            }
        }
    }

    Row {
        anchors.top: grid.bottom
        anchors.topMargin: 16
        spacing: 16

        PanelButton {
            width: (sheet.width - 16) / 2
            height: 64
            leds: 0
            label: "Close all"
            onClicked: Car.setAllWindows(0)
        }
        PanelButton {
            width: (sheet.width - 16) / 2
            height: 64
            leds: 0
            label: "Vent"
            onClicked: Car.setAllWindows(15)
        }
    }
}
