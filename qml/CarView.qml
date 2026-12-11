import QtQuick
import QtQuick.Shapes
import Vehicle 1.0
import Style 1.0
import "Icons.js" as Icons

// The car seen from above, nose up. Everything on it comes from what the
// body controller reports: doors swing out, windows show how far they are
// open, the tailgate lifts, mirrors fold, lamps light up.
//
// Drawn on a 240 x 520 grid and scaled to fit.
Item {
    id: view

    property bool showTyres: true

    implicitWidth: 240
    implicitHeight: 520

    readonly property var doors: Car.doorsOpen
    readonly property var windows: Car.windows
    readonly property var pressures: Car.tyrePressures
    readonly property var tyreLow: Car.tyreLow

    Item {
        id: art
        width: 240
        height: 520
        anchors.centerIn: parent
        scale: Math.min(view.width / width, view.height / height)

        // light ahead of and behind the car

        component Beam: Shape {
            property real spread: 1
            property color tint: Theme.beam
            property real strength: Theme.beamStrength
            property bool lit: false
            property real fromX: 0
            property real fromY: 0
            property real length: 70
            property real reach: 34

            opacity: lit ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 260 } }

            ShapePath {
                strokeColor: "transparent"
                fillGradient: LinearGradient {
                    x1: 0; y1: fromY
                    x2: 0; y2: fromY - length
                    GradientStop { position: 0; color: Qt.rgba(tint.r, tint.g, tint.b, strength) }
                    GradientStop { position: 1; color: Qt.rgba(tint.r, tint.g, tint.b, 0) }
                }
                startX: fromX - 8; startY: fromY
                PathLine { x: fromX + 8; y: fromY }
                PathLine { x: fromX + 8 + reach * spread; y: fromY - length }
                PathLine { x: fromX - 8 - reach * spread; y: fromY - length }
                PathLine { x: fromX - 8; y: fromY }
            }
        }

        Beam { lit: Car.lowBeamOn; fromX: 78; fromY: 66 }
        Beam { lit: Car.lowBeamOn; fromX: 162; fromY: 66 }
        Beam { lit: Car.fogFrontOn; fromX: 66; fromY: 70; length: 36; reach: 40; strength: 0.22 }
        Beam { lit: Car.fogFrontOn; fromX: 174; fromY: 70; length: 36; reach: 40; strength: 0.22 }

        // Rear fog: one lamp, driver side, shining backwards
        Beam {
            lit: Car.fogRearOn
            fromX: 76; fromY: 462
            length: -40; reach: 10
            tint: Theme.red
            strength: 0.4
        }

        // wheels, under the body

        Repeater {
            model: [
                { x: 40, y: 108 }, { x: 188, y: 108 },
                { x: 40, y: 380 }, { x: 188, y: 380 }
            ]
            Rectangle {
                x: modelData.x
                y: modelData.y
                width: 12
                height: 52
                radius: 4
                color: Theme.tyre
                border.width: 1.5
                border.color: view.tyreLow[index] ? Theme.fault : Theme.tyreEdge
            }
        }

        // body

        Shape {
            anchors.fill: parent
            ShapePath {
                fillColor: Theme.body
                strokeColor: Theme.bodyEdge
                strokeWidth: 1.5
                PathSvg { path: "M50 124 C50 82 74 62 120 62 C166 62 190 82 190 124 V424 C190 456 170 472 120 472 C70 472 50 456 50 424 Z" }
            }
            // windscreen
            ShapePath {
                fillColor: Theme.glass
                strokeColor: Theme.bodyEdge
                strokeWidth: 1
                PathSvg { path: "M62 182 C90 168 150 168 178 182 L168 226 C140 218 100 218 72 226 Z" }
            }
            // roof
            ShapePath {
                fillColor: Theme.roof
                strokeColor: "transparent"
                PathSvg { path: "M74 232 C100 226 140 226 166 232 V352 C140 358 100 358 74 352 Z" }
            }
            // rear window
            ShapePath {
                fillColor: Theme.glass
                strokeColor: Theme.bodyEdge
                strokeWidth: 1
                PathSvg { path: "M72 360 C100 366 140 366 168 360 L178 396 C150 406 90 406 62 396 Z" }
            }
            // bonnet crease
            ShapePath {
                fillColor: "transparent"
                strokeColor: Theme.crease
                strokeWidth: 1
                PathSvg { path: "M88 74 C92 110 92 140 90 168 M152 74 C148 110 148 140 150 168" }
            }
        }

        // side windows: glass strip, blue part = open

        Repeater {
            model: [
                { x: 56, y: 196, h: 96 }, { x: 180, y: 196, h: 96 },
                { x: 56, y: 300, h: 80 }, { x: 180, y: 300, h: 80 }
            ]
            Rectangle {
                x: modelData.x
                y: modelData.y
                width: 4
                height: modelData.h
                radius: 2
                color: Theme.glass

                Rectangle {
                    width: parent.width
                    radius: 2
                    height: parent.height * Math.min(100, view.windows[index] || 0) / 100
                    color: Theme.blue
                    Behavior on height { NumberAnimation { duration: 140 } }
                }
            }
        }

        // doors: hinge at the front edge, swing out when open

        Repeater {
            model: [
                { x: 46, y: 194, h: 100, side: -1 }, { x: 190, y: 194, h: 100, side: 1 },
                { x: 46, y: 298, h: 84, side: -1 }, { x: 190, y: 298, h: 84, side: 1 }
            ]
            Rectangle {
                readonly property bool open: view.doors[index] === true

                x: modelData.x
                y: modelData.y
                width: 4
                height: modelData.h
                radius: 2
                transformOrigin: Item.Top
                rotation: open ? -modelData.side * 48 : 0
                color: open ? Theme.led : Theme.bodyEdge
                Behavior on rotation { NumberAnimation { duration: 380; easing.type: Easing.OutCubic } }
                Behavior on color { ColorAnimation { duration: 200 } }
            }
        }

        // mirrors

        Rectangle {
            x: 30; y: 180
            width: 20; height: 9; radius: 4
            color: Theme.body
            border.color: Theme.bodyEdge
            transformOrigin: Item.Right
            rotation: Car.mirrorsFolded ? -62 : 0
            Behavior on rotation { NumberAnimation { duration: 600; easing.type: Easing.InOutQuad } }
        }
        Rectangle {
            x: 190; y: 180
            width: 20; height: 9; radius: 4
            color: Theme.body
            border.color: Theme.bodyEdge
            transformOrigin: Item.Left
            rotation: Car.mirrorsFolded ? 62 : 0
            Behavior on rotation { NumberAnimation { duration: 600; easing.type: Easing.InOutQuad } }
        }

        // lamps

        // headlights
        Repeater {
            model: [62, 146]
            Rectangle {
                x: modelData
                y: 70
                width: 32
                height: 7
                radius: 3.5
                color: Car.lowBeamOn ? Theme.lampOn : Theme.lampOff
                Behavior on color { ColorAnimation { duration: 200 } }
            }
        }
        // parking lamps / tail lamps
        Repeater {
            model: [56, 176]
            Rectangle {
                x: modelData
                y: 88
                width: 8
                height: 8
                radius: 4
                color: Car.parkingLampsOn ? Theme.amber : Theme.parkingOff
            }
        }
        Repeater {
            model: [60, 150]
            Rectangle {
                x: modelData
                y: 458
                width: 30
                height: 6
                radius: 3
                color: Car.parkingLampsOn ? Theme.red : Theme.tailOff
                opacity: Car.parkingLampsOn ? 0.9 : 1
            }
        }

        // tailgate: lifts back when open

        Rectangle {
            x: 66
            width: 108
            height: 12
            radius: 6
            y: Car.tailgateOpen ? 482 : 466
            color: Theme.led
            opacity: Car.tailgateOpen ? 1 : 0
            Behavior on y { NumberAnimation { duration: 420; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: 200 } }
        }

        // lock in the middle of the roof

        Icon {
            width: 34
            height: 34
            x: 120 - width / 2
            y: 282
            fill: Car.locked ? Icons.locked.fill : Icons.unlocked.fill
            stroke: Car.locked ? Icons.locked.stroke : Icons.unlocked.stroke
            color: Car.locked ? Theme.text : Theme.muted
        }

        // tyre pressures next to the wheels

        Repeater {
            model: view.showTyres ? [
                { x: -8, y: 134, right: true }, { x: 248, y: 134, right: false },
                { x: -8, y: 406, right: true }, { x: 248, y: 406, right: false }
            ] : []
            Column {
                readonly property real bar: view.pressures[index]
                x: modelData.right ? modelData.x - width : modelData.x
                y: modelData.y - height / 2
                spacing: 0

                Text {
                    anchors.right: modelData.right ? parent.right : undefined
                    text: isNaN(parent.bar) ? "– –" : parent.bar.toFixed(1)
                    color: Theme.pressureColor(parent.bar, view.tyreLow[index])
                    font.family: Theme.font
                    font.pixelSize: 24
                }
                Text {
                    anchors.right: modelData.right ? parent.right : undefined
                    text: "bar"
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 12
                    font.letterSpacing: 1
                }
            }
        }
    }
}
