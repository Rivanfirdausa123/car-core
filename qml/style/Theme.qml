pragma Singleton
import QtQuick
import Vehicle 1.0

// Colours for day and night. Night uses the same surfaces as climate-panel
// and the lamp colours of instrument-cluster. Day is for bright sun, with
// darker lamp colours so they still read on white.
//
// Auto follows the lamps, like the illumination wire in a car: parking or
// low beam on means night.
QtObject {
    readonly property bool light: Display.mode === Display.Day
        || (Display.mode === Display.Auto && !Car.parkingLampsOn && !Car.lowBeamOn)

    readonly property color background: light ? "#eceef1" : "#0d0f12"
    readonly property color surface: light ? "#f7f8fa" : "#15181c"
    readonly property color raised: light ? "#ffffff" : "#1c2025"
    readonly property color pressed: light ? "#e1e5e9" : "#23282e"
    readonly property color edge: light ? "#d3d8de" : "#262b32"

    readonly property color text: light ? "#15181c" : "#e8ebee"
    readonly property color muted: light ? "#5d6670" : "#8a929b"
    readonly property color dim: light ? "#a8b0b9" : "#454c55"

    // Indicator LED on active buttons
    readonly property color led: light ? "#ec8a00" : "#ffa21f"

    // Lamp colours (ISO 2575, as in the cluster)
    readonly property color red: light ? "#dd2f26" : "#ff3b30"
    readonly property color amber: light ? "#ee9600" : "#ffad1f"
    readonly property color green: light ? "#1a9e45" : "#2ed158"
    readonly property color blue: light ? "#1f6fe0" : "#3b8cff"

    readonly property color ok: light ? "#1d9a52" : "#3cc46f"
    readonly property color warn: light ? "#dc8700" : "#ffa21f"
    readonly property color fault: light ? "#d8392b" : "#ff4d3d"

    // Car drawing
    readonly property color body: light ? "#dde1e6" : "#1a1e23"
    readonly property color bodyEdge: light ? "#959fa9" : "#3a414b"
    readonly property color roof: light ? "#cfd5db" : "#20252b"
    readonly property color crease: light ? "#c3c9d0" : "#262c33"
    readonly property color glass: light ? "#a9b4c0" : "#141a22"
    readonly property color tyre: light ? "#2b2f34" : "#08090b"
    readonly property color tyreEdge: light ? "#565d66" : "#2b3038"
    readonly property color lampOff: light ? "#b7bec6" : "#3a3f46"
    readonly property color lampOn: light ? "#f2b632" : "#fff4dc"
    readonly property color beam: light ? "#f2b632" : "#fff4dc"
    readonly property real beamStrength: light ? 0.5 : 0.32
    readonly property color parkingOff: light ? "#c2c8cf" : "#2f3339"
    readonly property color tailOff: light ? "#dcbcbc" : "#3b2326"
    readonly property color scrim: light ? "#1a1e23" : "#000000"
    readonly property real scrimOpacity: light ? 0.35 : 0.55

    readonly property string font: "Ubuntu"
    readonly property string mono: "DejaVu Sans Mono"

    readonly property var cold: light ? [24, 104, 220] : [58, 150, 255]
    readonly property var neutral: light ? [21, 24, 28] : [232, 235, 238]
    readonly property var warm: light ? [222, 74, 34] : [255, 98, 54]

    function hex(rgb) {
        var s = "#"
        for (var i = 0; i < 3; ++i) {
            var c = Math.max(0, Math.min(255, Math.round(rgb[i]))).toString(16)
            s += c.length === 1 ? "0" + c : c
        }
        return s
    }

    function mix(a, b, t) {
        return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t]
    }

    // Blue below 22 degrees, plain at 22, red above. Same as the climate panel.
    function tempColor(celsius) {
        if (celsius <= 22)
            return hex(mix(cold, neutral, Math.max(0, (celsius - 15.5) / 6.5)))
        return hex(mix(neutral, warm, Math.min(1, (celsius - 22) / 6.5)))
    }

    function setpoint(celsius) {
        if (isNaN(celsius))
            return "– –"
        if (celsius <= 15.5)
            return "LO"
        if (celsius >= 28.5)
            return "HI"
        return celsius.toFixed(1)
    }

    // Tyre pressure colour: fine, a bit off, low
    function pressureColor(bar, low) {
        if (isNaN(bar))
            return dim
        if (low || bar < 1.9)
            return fault
        if (bar < 2.2 || bar > 2.8)
            return warn
        return text
    }
}
