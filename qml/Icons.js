.pragma library

// Symbols on a 48 x 48 grid, drawn by Icon.qml.
//   fill    filled outline (odd-even)
//   stroke  round-capped lines on top
// lowBeam comes from instrument-cluster, power from climate-panel.

var home = {
    stroke: "M7 23 L24 8 L41 23 M12 19 V40 H36 V19 M20 40 V29 H28 V40"
}

var door = {
    stroke: "M11 41 V21 L22 7 H38 V41 Z M11 24 H38 M30 30 H34"
}

var lowBeam = {
    fill: "M27 11 C38 11 44 17 44 24 C44 31 38 37 27 37 C24 37 23 33 23 24 C23 15 24 11 27 11 Z",
    stroke: "M17 14 L5 18 M17 21 L5 25 M17 28 L5 32 M17 35 L5 39"
}

var parkingLamps = {
    fill: "M19 15 C13 15 10 19 10 24 C10 29 13 33 19 33 Z M29 15 C35 15 38 19 38 24 C38 29 35 33 29 33 Z",
    stroke: "M6 17 L2 15 M6 24 H2 M6 31 L2 33 M42 17 L46 15 M42 24 H46 M42 31 L46 33"
}

var fogFront = {
    fill: "M27 11 C38 11 44 17 44 24 C44 31 38 37 27 37 C24 37 23 33 23 24 C23 15 24 11 27 11 Z",
    stroke: "M18 15 H4 M18 24 H4 M18 33 H4 M13 9 C9 15 15 20 11 26 C8 31 13 36 10 41"
}

var fogRear = {
    fill: "M21 11 C10 11 4 17 4 24 C4 31 10 37 21 37 C24 37 25 33 25 24 C25 15 24 11 21 11 Z",
    stroke: "M30 15 H44 M30 24 H44 M30 33 H44 M38 9 C34 15 40 20 36 26 C33 31 38 36 35 41"
}

var wheel = {
    stroke: "M8 24 A16 16 0 1 0 40 24 A16 16 0 1 0 8 24 Z M19 24 A5 5 0 1 0 29 24 A5 5 0 1 0 19 24 Z "
          + "M8.5 21 H19 M29 21 H39.5 M24 29 V40"
}

var bus = {
    stroke: "M3 31 H10 V17 H17 V31 H22 V17 H33 V31 H37 V17 H45"
}

var locked = {
    fill: "M11 22 H37 C38.1 22 39 22.9 39 24 V40 C39 41.1 38.1 42 37 42 H11 C9.9 42 9 41.1 9 40 V24 "
        + "C9 22.9 9.9 22 11 22 Z M22 29 A2 2 0 1 0 26 29 V35 H22 Z",
    stroke: "M16 22 V15 A8 8 0 0 1 32 15 V22"
}

var unlocked = {
    fill: "M11 22 H37 C38.1 22 39 22.9 39 24 V40 C39 41.1 38.1 42 37 42 H11 C9.9 42 9 41.1 9 40 V24 "
        + "C9 22.9 9.9 22 11 22 Z M22 29 A2 2 0 1 0 26 29 V35 H22 Z",
    stroke: "M16 22 V14 A8 8 0 0 1 31.4 11"
}

var tailgate = {
    stroke: "M6 38 V30 L10 19 C10.8 17 12.3 16 14.3 16 H33.7 C35.7 16 37.2 17 38 19 L42 30 V38 Z "
          + "M6 30 H42 M12 34 H16 M32 34 H36 M24 11 V3 M19.5 7 L24 2.5 L28.5 7"
}

var mirror = {
    stroke: "M5 15 H28 C34.6 15 40 19 40 24 C40 29 34.6 33 28 33 H5 Z M40 24 H45"
}

var sun = {
    fill: "M24 16 A8 8 0 1 1 23.99 16 Z",
    stroke: "M24 4 V9 M24 39 V44 M4 24 H9 M39 24 H44 M10 10 L13.5 13.5 M34.5 34.5 L38 38 M10 38 L13.5 34.5 M34.5 13.5 L38 10"
}

var moon = {
    fill: "M29 7 A17 17 0 1 0 41 33 A14 14 0 1 1 29 7 Z"
}

var windowUp = { stroke: "M24 38 V12 M14 22 L24 12 L34 22" }
var windowDown = { stroke: "M24 10 V36 M14 26 L24 36 L34 26" }

var fan = {
    fill: "M24 24 C19 18 18 9 23 5 C29 2 33 9 30 16 C28.5 19.5 26.5 22 24 24 Z "
        + "M24 24 C31.5 23 39.5 27 39.6 33.6 C39.4 40.6 31.3 40.8 26.8 34.6 C24.5 31.6 23.9 27.9 24 24 Z "
        + "M24 24 C21.1 31 13.9 36.2 8.2 32.7 C2.2 29 6.1 21.8 13.7 21.1 C17.5 20.7 21 21.9 24 24 Z"
}

var power = {
    stroke: "M24 6 V22 M15 11 A15 15 0 1 0 33 11"
}
