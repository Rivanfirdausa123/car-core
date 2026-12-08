.pragma library

// Same surfaces as climate-panel, lamp colours from instrument-cluster, so
// the three screens look like they came out of the same car.

var background = "#0d0f12"
var surface = "#15181c"
var raised = "#1c2025"
var pressed = "#23282e"
var edge = "#262b32"

var text = "#e8ebee"
var muted = "#8a929b"
var dim = "#454c55"

// Indicator LED on active buttons
var led = "#ffa21f"

// Lamp colours (ISO 2575, as in the cluster)
var red = "#ff3b30"
var amber = "#ffad1f"
var green = "#2ed158"
var blue = "#3b8cff"

var ok = "#3cc46f"
var warn = "#ffa21f"
var fault = "#ff4d3d"

// Car drawing
var body = "#1a1e23"
var bodyEdge = "#3a414b"
var glass = "#141a22"
var tyre = "#08090b"

var cold = [58, 150, 255]
var neutral = [232, 235, 238]
var warm = [255, 98, 54]

var font = "Ubuntu"
var mono = "DejaVu Sans Mono"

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

// Blue below 22 degrees, white at 22, red above. Same as the climate panel.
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
