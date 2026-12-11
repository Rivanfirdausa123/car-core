import QtQuick
import Vehicle 1.0
import Style 1.0

// Panel that slides up from the climate bar. Tap above it to close.
Item {
    id: sheet

    property bool open: false
    property string title: ""
    property real panelHeight: 460
    // Whoever opens the sheet closes it; writing `open` here would break
    // that binding and the sheet would never open again.
    signal closeRequested()
    default property alias content: body.data

    anchors.fill: parent
    visible: panel.y < height

    MouseArea {
        anchors.fill: parent
        enabled: sheet.open
        onClicked: sheet.closeRequested()
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.scrim
        opacity: sheet.open ? Theme.scrimOpacity : 0
        Behavior on opacity { NumberAnimation { duration: 200 } }
    }

    Rectangle {
        id: panel
        width: parent.width
        height: sheet.panelHeight + 24
        y: sheet.open ? parent.height - sheet.panelHeight : parent.height
        radius: 18
        color: Theme.surface
        border.color: Theme.edge
        Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }

        // swallow taps so they do not close the sheet
        MouseArea { anchors.fill: parent }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 10
            width: 44
            height: 4
            radius: 2
            color: Theme.dim
        }

        Text {
            x: 32
            y: 30
            text: sheet.title
            color: Theme.text
            font.family: Theme.font
            font.pixelSize: 24
        }

        Item {
            id: body
            x: 32
            y: 82
            width: parent.width - 64
            height: sheet.panelHeight - 82
        }
    }
}
