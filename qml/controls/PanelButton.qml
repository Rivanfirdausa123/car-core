import QtQuick
import Vehicle 1.0
import Style 1.0
import QtQuick.Controls
import ".."

// Hard-key style button: symbol or short label, caption underneath and an
// indicator LED along the top edge, like the buttons on a centre console.
Button {
    id: control

    property string iconFill: ""
    property string iconStroke: ""
    property string label: ""
    property string caption: ""
    property int leds: 1          // number of LED segments
    property int ledsLit: checked ? leds : 0

    implicitWidth: 112
    implicitHeight: 92
    focusPolicy: Qt.NoFocus

    contentItem: Item {
        Icon {
            id: symbol
            visible: control.label === ""
            width: Math.min(38, control.height - 22)
            height: width
            anchors.horizontalCenter: parent.horizontalCenter
            // contentItem sits inside the button padding, so centre on the
            // button itself when there is no caption
            y: control.caption !== "" ? 14 - control.topPadding
                                      : (control.height - height) / 2 - control.topPadding
            fill: control.iconFill
            stroke: control.iconStroke
            color: control.enabled ? Theme.text : Theme.dim
        }

        Text {
            visible: control.label !== ""
            anchors.centerIn: symbol
            text: control.label
            color: control.enabled ? Theme.text : Theme.dim
            font.family: Theme.font
            font.pixelSize: 22
            font.weight: Font.Medium
            font.letterSpacing: 0.5
        }

        Text {
            visible: control.caption !== ""
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 10
            text: control.caption
            color: Theme.muted
            font.family: Theme.font
            font.pixelSize: 13
            font.letterSpacing: 1
        }
    }

    background: Rectangle {
        radius: 10
        color: control.down ? Theme.pressed : Theme.raised
        border.color: Theme.edge
        border.width: 1

        Behavior on color { ColorAnimation { duration: 90 } }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 7
            spacing: 4

            Repeater {
                model: control.leds
                Rectangle {
                    readonly property bool lit: index < control.ledsLit
                    width: control.leds === 1 ? 30 : 12
                    height: 3
                    radius: 1.5
                    color: lit ? Theme.led : Theme.edge
                    Behavior on color { ColorAnimation { duration: 140 } }
                }
            }
        }
    }
}
