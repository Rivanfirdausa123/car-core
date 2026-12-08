# car-core

Centre screen for the body functions of a car (locks, windows, tailgate,
mirrors, lamps, drive mode, tyre pressures), talking to the rest of the car
over CAN. Qt 6, QML for the screen, C++ for the state and the bus. Everything
runs on a virtual CAN interface, with a small Python program standing in for
the body controller (BCM) and the tyre pressure receiver.

This is the third piece of a set. [instrument-cluster](https://github.com/Rivanfirdausa123/instrument-cluster)
is the dashboard and [climate-panel](https://github.com/Rivanfirdausa123/climate-panel)
is the HVAC screen. car-core uses the same colours, reads their frames, and
all three can run on one `vcan0` at the same time.

<p>
<img src="docs/home.png" width="32%">
<img src="docs/windows.png" width="32%">
<img src="docs/lights.png" width="32%">
</p>

## Background

I wanted to see how a head unit is split from the ECUs it controls. The
screen does not switch anything itself. It sends a request, the BCM decides
whether to carry it out, and the screen only draws what the BCM reports back.
If the BCM goes quiet, the screen shows dashes instead of old values.

The layout follows the home screen of Automotive Grade Linux [1] in spirit
(one main screen, functions as tiles) but is portrait, 768 x 1024, like the
centre screens in a lot of current cars: the car on top, six large buttons
under it, climate always along the bottom. Lights, windows and drive mode
open a panel from the bottom instead of a new page, so the car stays in view
and you can watch the glass move while you hold the button.

Frames that carry commands are protected with a CRC-8 (SAE J1850 polynomial)
and a 4-bit alive counter, the same scheme as AUTOSAR E2E profile 1 [2].
car-core drops a received frame with a bad CRC and counts it; the simulated
BCM checks both CRC and counter on what car-core sends.

## Requirements

Developed on Ubuntu 22.04 with its Qt 6.2.4 packages. Any Qt 6.2 or newer
should work.

```bash
sudo apt install build-essential cmake libgl-dev \
    qt6-base-dev qt6-declarative-dev \
    qml6-module-qtqml qml6-module-qtquick qml6-module-qtquick-window \
    qml6-module-qtquick-controls qml6-module-qtquick-templates \
    qml6-module-qtquick-shapes qml6-module-qtqml-workerscript \
    can-utils python3-pip
pip install -r tools/requirements.txt      # python-can, cantools
```

On Ubuntu 24.04 make a venv for pip first.

## Build

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build
```

CMake prints `Could NOT find WrapVulkanHeaders`. That comes from Qt and can
be ignored.

## Running

```bash
sudo tools/setup_vcan.sh                  # once per boot
./build/car-core                          # terminal 1
python3 tools/bcm_sim.py --dark           # terminal 2
```

Without `--drive` the car is parked. Keys in the simulator's terminal:

```
1 2 3 4   open / close a door (front left, front right, rear left, rear right)
t         close the tailgate
l         slow leak in the front left tyre
r         pump the tyres back up
d         light sensor day / night (for AUTO)
q         quit
```

With `--drive` the simulator also plays the engine, ABS and gearbox: parked,
pull away, about 50 km/h, brake, stop, repeat. That is the way to try the
rules that depend on speed.

```bash
python3 tools/bcm_sim.py --drive --dark
```

To run all three screens, leave out instrument-cluster's `sim_drive.py`
(`bcm_sim.py --drive` replaces it):

```bash
./build/car-core
python3 tools/bcm_sim.py --drive
../instrument-cluster/build/cluster
../climate-panel/build/climate-panel
python3 ../climate-panel/tools/hvac_unit.py
```

Low beam switched on in car-core lights the telltale on the cluster, and a
temperature change in climate-panel shows up in car-core's bottom bar.

Holding the clock for about 1.5 s opens a service screen: which ECUs are
talking, and every frame on the bus with its rate and bytes. Bytes that just
changed are amber, as in `cansniffer`.

Other options:

```
--no-can               screen only, no bus
-i can0                another interface
-f                     full screen
--sheet windows        open with a panel up (lights, windows, drive)
--service              open on the service screen
--screenshot out.png   save the window after 3 s and quit
```

If the program stops with `undefined symbol: __libc_pthread_init`, it was
started from the terminal of VS Code installed as a snap. The snap's
environment makes Qt load libraries from `/snap/core20`. Start it from a
normal terminal instead.

## What to try

| Do | Expect |
| --- | --- |
| Open a door (`1`), press Lock | "Close the doors first", nothing sent |
| Tailgate while moving (3 km/h or more) | "Stop the car first" |
| Tailgate while locked | "Unlock the car first" |
| Fold mirrors at 10 km/h or more | "Too fast to fold the mirrors" |
| Front fog with the switch on 0 | switch moves to low beam, "Low beam on" |
| Drive past 15 km/h | BCM locks the doors by itself |
| Tap a window down, tap again while it moves | glass stops where it is |
| Quit the simulator (`q`) | dot top right turns red, readings become dashes |

The first four are checked in car-core before anything is sent. The rest
are decided by the BCM.

## How it works

```
QML screen  <-- properties -->  CarState  <-- frames -->  CoreLink  <-- vcan0
                                (rules)                  (TX 100 ms, RX, timeouts)
```

`CarState` (`src/car_state.*`) is registered in QML as the singleton `Car`.
Requests have setters, reports from the ECUs are read-only, and the screen
always binds to the report:

```qml
PanelButton {
    checked: Car.fogFrontOn                    // what the BCM says is lit
    onClicked: Car.fogFront = !Car.fogFront    // what the driver asks for
}
```

On the light switch and the drive mode rows, the LED blinks while the two
differ.

`CoreLink` sends BODY_COMMAND every 100 ms and once more straight after a
change. Lock and tailgate are events, not states, so each is repeated in
three frames and then goes back to 0; one lost frame does not lose the
press. Window targets stay at 255 (no request) until a window is touched, so
starting the screen never moves glass. A sender counts as gone after about
three missed cycles.

`BusMonitor` keeps the last frame of every ID for the service screen. The
rate is an average of the time between frames, so slow frames (2 Hz) still
show a sensible number.

## CAN frames

Defined in `dbc/car.dbc`. car-core sends one frame:

BODY_COMMAND, `0x320`, screen to BCM, every 100 ms and on change

| Byte | Bits | Signal |
| --- | --- | --- |
| 0 | 0-1 / 2 / 3 / 4-5 | LockRequest (1 lock, 2 unlock) / TailgateRequest / MirrorFold / DriveMode |
| 1-4 | | WindowTarget FL, FR, RL, RR in %, 255 = no request |
| 5 | 0-1 / 2 / 3 / 4-7 | LightSwitch (off, auto, parking, low) / FogFront / FogRear / AmbientLevel 0-10 |
| 6 | 0-3 | alive counter |
| 7 | | CRC-8 SAE J1850 over bytes 0-6 |

and reads:

| ID | Message | Sender | Used for |
| --- | --- | --- | --- |
| 0x328 | BODY_STATUS | BCM (bcm_sim) | locks, doors, windows, mirrors, lamps, drive mode |
| 0x3C0 | TPMS_STATUS | TPMS (bcm_sim) | tyre pressures, 0.02 bar per bit, low below 1.9 bar |
| 0x0C0 | ENGINE_1 | engine | powertrain online |
| 0x160 | ABS_1 | ABS | speed for the rules |
| 0x1A0 | TCM_1 | gearbox | gear lever |
| 0x2C0 | ENGINE_2 | engine | fuel, battery voltage |
| 0x3A0 | BODY_1 | body | outside temperature, odometer |
| 0x3B0 | HVAC_CONTROL | climate-panel | set temperatures, blower, AUTO |
| 0x3B8 | HVAC_STATUS | HVAC unit | cabin temperature |

The last seven have the same layout as in the other two projects. To watch
the bus decoded:

```bash
candump vcan0 | python3 -m cantools decode dbc/car.dbc
```

## Tests

`tests/car_test.cpp` (Qt Test, run by `ctest`) has 16 cases. The expected
bytes for BODY_COMMAND and BODY_STATUS were produced with cantools from the
DBC, so the C++ encoder and the DBC cannot drift apart without a test
failing. The rest check the rules in `CarState` without a window: refusals,
the fog lamp/low beam rule, event repetition, and the window switch running
and stopping.

## Limitations

- Only tested against the simulator on vcan. It has not been near a real BCM.
- Labels are English only.
- The climate bar is read only. Climate is controlled from climate-panel.
- The window model has no anti-pinch and no one-touch-up safety stop.
- car-core checks the CRC of received frames but not their alive counter,
  and the frames copied from instrument-cluster have no CRC at all.
- The layout is drawn for 768 x 1024 and scaled to other sizes, not
  reflowed.

## Files

```
dbc/car.dbc            frames sent and read
src/car_state.*        requests, reports, rules
src/core_link.*        CAN TX/RX and timeouts
src/bus_monitor.*      frame list for the service screen
src/can/               SocketCAN socket (from climate-panel), byte layout and CRC
qml/                   Main, Home, CarView, Sheet, sheets/, Service, bars, controls/
tools/bcm_sim.py       simulated BCM and TPMS, optional drive loop
tools/setup_vcan.sh    creates vcan0
tests/car_test.cpp
```

## References

1. Automotive Grade Linux, homescreen and demo platform. https://www.automotivelinux.org
2. AUTOSAR, Specification of SW-C End-to-End Communication Protection Library (E2E profile 1: CRC-8 SAE J1850 and 4-bit counter). https://www.autosar.org
3. Linux kernel documentation, SocketCAN. https://docs.kernel.org/networking/can.html
4. cantools, CAN message encoding and decoding with DBC files. https://github.com/cantools/cantools

## License

MIT, see [LICENSE](LICENSE).
