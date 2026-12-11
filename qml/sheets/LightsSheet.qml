import QtQuick
import Vehicle 1.0
import Style 1.0
import ".."
import "../controls"
import "../Icons.js" as Icons

Item {
    Segmented {
        id: lightSwitch
        width: parent.width
        current: Car.lightSwitch
        model: [
            { label: "", big: "0" },
            { label: "", big: "AUTO" },
            { label: "", icon: Icons.parkingLamps },
            { label: "", icon: Icons.lowBeam }
        ]
        onPicked: index => Car.lightSwitch = index
    }

    Row {
        id: fog
        anchors.top: lightSwitch.bottom
        anchors.topMargin: 16
        spacing: 16

        PanelButton {
            width: (lightSwitch.width - 16) / 2
            height: 92
            iconFill: Icons.fogFront.fill
            iconStroke: Icons.fogFront.stroke
            checked: Car.fogFrontOn
            onClicked: Car.fogFront = !Car.fogFront
        }
        PanelButton {
            width: (lightSwitch.width - 16) / 2
            height: 92
            iconFill: Icons.fogRear.fill
            iconStroke: Icons.fogRear.stroke
            checked: Car.fogRearOn
            onClicked: Car.fogRear = !Car.fogRear
        }
    }

    Text {
        id: ambientLabel
        anchors.top: fog.bottom
        anchors.topMargin: 34
        text: "Ambient light"
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 18
    }
    Text {
        anchors.right: parent.right
        anchors.baseline: ambientLabel.baseline
        text: Car.ambientLevel === 0 ? "Off" : Car.ambientLevel
        color: Theme.muted
        font.family: Theme.font
        font.pixelSize: 18
    }
    LevelSlider {
        id: ambient
        anchors.top: ambientLabel.bottom
        anchors.topMargin: 8
        width: parent.width
        from: 0
        to: 10
        stepSize: 1
        snapMode: LevelSlider.SnapAlways
        value: Car.ambientLevel
        onMoved: Car.ambientLevel = value
    }

    // Day / night for the screen itself. Auto follows the lamps.
    Text {
        id: screenLabel
        anchors.top: ambient.bottom
        anchors.topMargin: 30
        text: "Screen"
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 18
    }
    Text {
        anchors.right: parent.right
        anchors.baseline: screenLabel.baseline
        text: Theme.light ? "Day" : "Night"
        color: Theme.muted
        font.family: Theme.font
        font.pixelSize: 18
    }
    Segmented {
        anchors.top: screenLabel.bottom
        anchors.topMargin: 14
        width: parent.width
        height: 80
        current: Display.mode
        model: [
            { label: "", big: "AUTO" },
            { label: "", icon: Icons.sun },
            { label: "", icon: Icons.moon }
        ]
        onPicked: index => Display.mode = index
    }
}
