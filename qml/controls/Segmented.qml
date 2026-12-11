import QtQuick
import Vehicle 1.0
import Style 1.0
import ".."

// A row of buttons where exactly one is selected, like a rotary light switch.
// `current` is what was asked for; `actual` is what the ECU reports. While
// they differ the LED of the requested segment blinks.
Rectangle {
    id: root

    property var model: []          // [{ label, icon }]
    property int current: 0
    property int actual: current
    signal picked(int index)

    implicitWidth: model.length * 128
    implicitHeight: 92
    radius: 10
    color: Theme.raised
    border.color: Theme.edge

    Row {
        anchors.fill: parent

        Repeater {
            model: root.model

            Item {
                id: segment
                readonly property bool selected: index === root.current
                readonly property bool waiting: selected && root.actual !== root.current

                width: root.width / root.model.length
                height: root.height

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 1
                    radius: 9
                    color: area.pressed ? Theme.pressed : "transparent"
                }

                Rectangle {
                    visible: index > 0
                    width: 1
                    height: parent.height - 28
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.edge
                }

                Rectangle {
                    id: led
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 7
                    width: 30
                    height: 3
                    radius: 1.5
                    color: segment.selected ? Theme.led : Theme.edge
                    Behavior on color { ColorAnimation { duration: 140 } }

                    SequentialAnimation on opacity {
                        running: segment.waiting
                        loops: Animation.Infinite
                        alwaysRunToEnd: true
                        NumberAnimation { to: 0.25; duration: 220 }
                        NumberAnimation { to: 1; duration: 220 }
                    }
                }

                Icon {
                    id: symbol
                    visible: modelData.icon !== undefined
                    width: 34
                    height: 34
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: modelData.label !== "" ? 20 : (parent.height - height) / 2 + 3
                    fill: modelData.icon ? (modelData.icon.fill || "") : ""
                    stroke: modelData.icon ? (modelData.icon.stroke || "") : ""
                    color: segment.selected ? Theme.text : Theme.muted
                }

                Text {
                    visible: modelData.icon === undefined
                    anchors.centerIn: symbol
                    text: modelData.big || ""
                    color: segment.selected ? Theme.text : Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 21
                    font.weight: Font.Medium
                }

                Text {
                    visible: text !== ""
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 12
                    text: modelData.label
                    color: segment.selected ? Theme.text : Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 13
                    font.letterSpacing: 1.5
                }

                MouseArea {
                    id: area
                    anchors.fill: parent
                    onClicked: root.picked(index)
                }
            }
        }
    }
}
