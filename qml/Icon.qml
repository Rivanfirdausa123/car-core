import QtQuick
import QtQuick.Shapes

// Draws a symbol from Icons.js at any size.
Item {
    id: icon

    property string fill: ""
    property string stroke: ""
    property color color: "white"
    property real lineWidth: 3.4

    implicitWidth: 40
    implicitHeight: 40

    Item {
        width: 48
        height: 48
        scale: Math.min(icon.width, icon.height) / 48
        transformOrigin: Item.TopLeft

        Shape {
            anchors.fill: parent

            ShapePath {
                fillColor: icon.color
                fillRule: ShapePath.OddEvenFill
                strokeColor: "transparent"
                PathSvg { path: icon.fill !== "" ? icon.fill : "M0 0" }
            }
            ShapePath {
                fillColor: "transparent"
                strokeColor: icon.stroke !== "" ? icon.color : "transparent"
                strokeWidth: icon.lineWidth
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: icon.stroke !== "" ? icon.stroke : "M0 0" }
            }
        }
    }
}
