import QtQuick
import Vehicle 1.0
import Style 1.0
import "Icons.js" as Icons

// The car, six tiles, and a line of vehicle data.
Item {
    id: home

    signal openSheet(string name)

    // A real BCM or the stand-in one in car-core
    readonly property bool bcm: Car.bcmOnline || Car.localBody
    readonly property var modes: ["Eco", "Comfort", "Sport"]
    readonly property var lightModes: ["Off", "Auto", "Parking", "Low beam"]

    readonly property bool anyWindowOpen: {
        var w = Car.windows
        for (var i = 0; i < 4; ++i)
            if (w[i] > 0) return true
        return false
    }

    CarView {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 6
        width: 420
        height: 500
        opacity: home.bcm ? 1 : 0.45
        Behavior on opacity { NumberAnimation { duration: 300 } }
    }

    Grid {
        id: tiles
        anchors.horizontalCenter: parent.horizontalCenter
        y: 526
        columns: 3
        spacing: 12

        Tile {
            iconFill: Car.locked ? Icons.locked.fill : Icons.unlocked.fill
            iconStroke: Car.locked ? Icons.locked.stroke : Icons.unlocked.stroke
            label: Car.locked ? "Locked" : "Unlocked"
            lit: Car.locked
            available: home.bcm
            onClicked: Car.locked ? Car.unlock() : Car.lock()
        }
        Tile {
            iconStroke: Icons.tailgate.stroke
            label: "Tailgate"
            value: Car.tailgateOpen ? "Open" : ""
            lit: Car.tailgateOpen
            available: home.bcm
            onClicked: Car.openTailgate()
        }
        Tile {
            iconStroke: Icons.mirror.stroke
            label: "Mirrors"
            value: Car.mirrorsFolded ? "Folded" : ""
            lit: Car.mirrorsFolded
            available: home.bcm
            onClicked: Car.foldMirrors = !Car.foldMirrors
        }
        Tile {
            iconFill: Icons.lowBeam.fill
            iconStroke: Icons.lowBeam.stroke
            label: "Lights"
            value: home.lightModes[Car.lightSwitch]
            lit: Car.lowBeamOn || Car.parkingLampsOn
            available: home.bcm
            onClicked: home.openSheet("lights")
        }
        Tile {
            iconStroke: Icons.windowDown.stroke
            label: "Windows"
            value: home.anyWindowOpen ? "Open" : "Closed"
            lit: home.anyWindowOpen
            available: home.bcm
            onClicked: home.openSheet("windows")
        }
        Tile {
            iconStroke: Icons.wheel.stroke
            label: "Drive mode"
            value: home.bcm ? home.modes[Car.driveModeActual] : ""
            lit: home.bcm && Car.driveModeActual !== 1
            available: home.bcm
            onClicked: home.openSheet("drive")
        }
    }

    // Fuel, battery, odometer
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: tiles.bottom
        anchors.topMargin: 26
        spacing: 56

        component Reading: Row {
            property string label
            property string value
            property string unit
            spacing: 8

            Text {
                anchors.baseline: number.baseline
                text: parent.label
                color: Theme.muted
                font.family: Theme.font
                font.pixelSize: 15
            }
            Text {
                id: number
                text: parent.value
                color: parent.value === "–" ? Theme.dim : Theme.text
                font.family: Theme.font
                font.pixelSize: 22
            }
            Text {
                anchors.baseline: number.baseline
                text: parent.unit
                color: Theme.muted
                font.family: Theme.font
                font.pixelSize: 15
            }
        }

        Reading {
            label: "Fuel"
            value: isNaN(Car.fuelLevel) ? "–" : Car.fuelLevel.toFixed(0)
            unit: "%"
        }
        Reading {
            label: "Battery"
            value: isNaN(Car.batteryVoltage) ? "–" : Car.batteryVoltage.toFixed(1)
            unit: "V"
        }
        Reading {
            label: "Odometer"
            value: isNaN(Car.odometer) ? "–"
                   : Math.floor(Car.odometer).toString().replace(/\B(?=(\d{3})+(?!\d))/g, " ")
            unit: "km"
        }
    }
}
