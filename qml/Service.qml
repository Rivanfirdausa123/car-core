import QtQuick
import Vehicle 1.0
import "Theme.js" as Theme

// Service screen, opened by holding the clock. Which ECUs are talking and
// every frame on the bus, like cansniffer. Bytes that just changed are amber.
Rectangle {
    id: service

    signal done()

    color: Theme.background

    MouseArea { anchors.fill: parent }  // nothing underneath gets the taps

    Text {
        x: 32
        y: 24
        text: "Service"
        color: Theme.text
        font.family: Theme.font
        font.pixelSize: 24
    }
    Text {
        anchors.right: parent.right
        anchors.rightMargin: 32
        y: 28
        text: "Done"
        color: Theme.led
        font.family: Theme.font
        font.pixelSize: 19
        MouseArea {
            anchors.fill: parent
            anchors.margins: -16
            onClicked: service.done()
        }
    }

    // ECUs

    Grid {
        id: ecus
        x: 32
        y: 80
        columns: 2
        columnSpacing: 32
        rowSpacing: 0

        Repeater {
            model: [
                { name: "Body controller", on: Car.bcmOnline },
                { name: "Tyre pressure", on: Car.tpmsOnline },
                { name: "Engine, ABS, gearbox", on: Car.powertrainOnline },
                { name: "Climate panel", on: Car.climatePanelOnline },
                { name: "HVAC unit", on: Car.hvacOnline },
                { name: Car.busName !== "" ? Car.busName + ", " + Bus.totalRate + " frames/s" : "No interface",
                  on: Car.busName !== "" && Car.busError === "" }
            ]
            Row {
                width: 336
                height: 36
                spacing: 12
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 8; height: 8; radius: 4
                    color: modelData.on ? Theme.ok : Theme.dim
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData.name
                    color: modelData.on ? Theme.text : Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 16
                }
            }
        }
    }

    Text {
        x: 32
        anchors.top: ecus.bottom
        anchors.topMargin: 6
        visible: Car.crcErrors > 0
        text: Car.crcErrors + " frames with a bad CRC"
        color: Theme.warn
        font.family: Theme.font
        font.pixelSize: 15
    }

    // frames

    Rectangle {
        id: table
        x: 24
        y: 230
        width: parent.width - 48
        height: parent.height - y - 24
        radius: 12
        color: Theme.surface
        border.color: Theme.edge
        clip: true

        readonly property var cols: [18, 70, 214, 256, 316]

        Item {
            id: header
            width: parent.width
            height: 40
            Repeater {
                model: ["ID", "Name", "", "Hz", "Data"]
                Text {
                    x: table.cols[index]
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData
                    color: Theme.muted
                    font.family: Theme.font
                    font.pixelSize: 14
                }
            }
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Theme.edge
            }
        }

        ListView {
            id: list
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: parent.width
            model: Bus
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds

            delegate: Item {
                width: list.width
                height: 36

                Text {
                    x: table.cols[0]
                    anchors.verticalCenter: parent.verticalCenter
                    text: model.frameId
                    color: Theme.text
                    font.family: Theme.mono
                    font.pixelSize: 14
                }
                Text {
                    x: table.cols[1]
                    width: table.cols[2] - table.cols[1] - 8
                    elide: Text.ElideRight
                    anchors.verticalCenter: parent.verticalCenter
                    text: model.name !== "" ? model.name : "?"
                    color: model.name !== "" ? Theme.muted : Theme.dim
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
                Text {
                    x: table.cols[2]
                    anchors.verticalCenter: parent.verticalCenter
                    text: model.sent ? "TX" : ""
                    color: Theme.led
                    font.family: Theme.mono
                    font.pixelSize: 12
                }
                Text {
                    x: table.cols[3]
                    anchors.verticalCenter: parent.verticalCenter
                    text: model.rate < 9.5 ? model.rate.toFixed(1) : model.rate.toFixed(0)
                    color: model.rate > 0.05 ? Theme.text : Theme.dim
                    font.family: Theme.mono
                    font.pixelSize: 14
                }
                Row {
                    x: table.cols[4]
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Repeater {
                        model: bytes
                        Text {
                            text: modelData
                            color: changed[index] ? Theme.led : Theme.text
                            font.family: Theme.mono
                            font.pixelSize: 14
                        }
                    }
                }
            }
        }

        Text {
            visible: list.count === 0
            anchors.centerIn: parent
            text: Car.busName === "" ? "Started with --no-can" : "Nothing on " + Car.busName + " yet"
            color: Theme.dim
            font.family: Theme.font
            font.pixelSize: 16
        }
    }
}
