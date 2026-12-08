import QtQuick
import QtQuick.Window
import Vehicle 1.0
import "sheets"
import "Theme.js" as Theme

Window {
    id: window

    property string startSheet: ""
    property bool startService: false

    width: 768
    height: 1024
    minimumWidth: 384
    minimumHeight: 512
    visible: true
    color: Theme.background
    title: "Car"

    // Portrait centre screen, laid out for 768 x 1024 and scaled to the window
    Item {
        id: stage

        width: 768
        height: 1024
        anchors.centerIn: parent
        scale: Math.min(window.width / width, window.height / height)

        property string sheet: window.startSheet

        StatusBar {
            id: statusBar
            width: parent.width
            onServiceRequested: service.visible = true
        }

        Item {
            id: content
            y: statusBar.height
            width: parent.width
            height: parent.height - statusBar.height - climateBar.height

            Home {
                anchors.fill: parent
                onOpenSheet: name => stage.sheet = name
            }

            Sheet {
                title: "Lights"
                panelHeight: 420
                open: stage.sheet === "lights"
                onOpenChanged: if (!open && stage.sheet === "lights") stage.sheet = ""
                LightsSheet { anchors.fill: parent }
            }
            Sheet {
                title: "Windows"
                panelHeight: 470
                open: stage.sheet === "windows"
                onOpenChanged: if (!open && stage.sheet === "windows") stage.sheet = ""
                WindowsSheet { anchors.fill: parent }
            }
            Sheet {
                title: "Drive mode"
                panelHeight: 382
                open: stage.sheet === "drive"
                onOpenChanged: if (!open && stage.sheet === "drive") stage.sheet = ""
                DriveSheet { anchors.fill: parent }
            }

            Notice {
                anchors.horizontalCenter: parent.horizontalCenter
                restY: parent.height - height - 18
            }
        }

        ClimateBar {
            id: climateBar
            width: parent.width
            anchors.bottom: parent.bottom
        }

        Service {
            id: service
            anchors.fill: parent
            visible: window.startService
            onDone: visible = false
        }
    }
}
