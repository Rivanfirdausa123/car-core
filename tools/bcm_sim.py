#!/usr/bin/env python3
"""Simulated body controller and tyre pressure receiver for car-core.

Listens for BODY_COMMAND on vcan0 (checks CRC and alive counter) and answers
with BODY_STATUS every 100 ms and TPMS_STATUS every 500 ms. A window takes about
4 s end to end, the mirrors about 1 s, and the doors lock themselves above
15 km/h.

With --drive it also plays the engine, ABS and gearbox (a short loop of
driving and stopping) and sends BODY_1, so instrument-cluster can run on the
same bus. Don't run it together with instrument-cluster's sim_drive.py.

Keys while it runs:
    1 2 3 4   open / close driver, passenger, rear left, rear right door
    t         close the tailgate
    l         slow leak in the front left tyre
    r         pump all tyres back up
    d         toggle the light sensor between day and night
    q         quit

    python3 tools/bcm_sim.py
    python3 tools/bcm_sim.py --drive --dark
"""

import argparse
import math
import pathlib
import random
import select
import sys
import termios
import time
import tty

import can
import cantools

DBC_PATH = pathlib.Path(__file__).resolve().parent.parent / "dbc" / "car.dbc"

WINDOW_SPEED = 25.0      # percent per second, about 4 s end to end
MIRROR_TIME = 0.8        # seconds to fold or unfold
TAILGATE_TIME = 1.2
MODE_DELAY = 0.4
AUTO_LOCK_SPEED = 15.0   # km/h
LOW_PRESSURE = 1.9       # bar

NO_REQUEST = 255
DOOR_NAMES = ["driver", "passenger", "rear left", "rear right"]


def crc8(data):
    """CRC-8 SAE J1850, same as the screen."""
    crc = 0xFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1D) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
    return crc ^ 0xFF


class Body:
    """What the body controller owns: locks, doors, windows, lamps, mirrors."""

    def __init__(self, dark):
        self.locked = False
        self.doors = [False] * 4
        self.tailgate = False
        self.tailgate_moving = 0.0
        self.windows = [0.0] * 4
        self.window_target = [None] * 4
        self.mirrors_folded = False
        self.mirror_change_at = None
        self.mirror_wanted = False
        self.drive_mode = 1
        self.mode_change_at = None
        self.mode_wanted = 1
        self.light_switch = 1
        self.fog_front_req = False
        self.fog_rear_req = False
        self.ambient = 0
        self.dark = dark
        self.events = []

    def say(self, text):
        self.events.append(text)

    # requests from the screen

    def command(self, cmd, now, speed):
        lock = cmd["LockRequest"]
        if lock == 1 and not self.locked:
            if any(self.doors) or self.tailgate:
                self.say("lock refused, something is open")
            else:
                self.locked = True
                self.say("locked")
        elif lock == 2 and self.locked:
            self.locked = False
            self.say("unlocked")

        if cmd["TailgateRequest"] and not self.tailgate and self.tailgate_moving == 0.0:
            if self.locked or speed >= 3.0:
                self.say("tailgate refused")
            else:
                self.tailgate_moving = now + TAILGATE_TIME
                self.say("tailgate opening")

        for i, key in enumerate(["WindowTargetFL", "WindowTargetFR", "WindowTargetRL", "WindowTargetRR"]):
            target = cmd[key]
            if target != NO_REQUEST:  # 255 leaves the current target alone
                self.window_target[i] = min(100, target)

        if bool(cmd["MirrorFold"]) != self.mirror_wanted:
            self.mirror_wanted = bool(cmd["MirrorFold"])
            self.mirror_change_at = now + MIRROR_TIME

        if cmd["DriveMode"] != self.mode_wanted:
            self.mode_wanted = cmd["DriveMode"]
            self.mode_change_at = now + MODE_DELAY

        self.light_switch = cmd["LightSwitch"]
        self.fog_front_req = bool(cmd["FogFront"])
        self.fog_rear_req = bool(cmd["FogRear"])
        self.ambient = cmd["AmbientLevel"]

    # things that take time

    def step(self, now, dt, speed):
        for i in range(4):
            target = self.window_target[i]
            if target is None:
                continue
            gap = target - self.windows[i]
            move = WINDOW_SPEED * dt
            self.windows[i] = target if abs(gap) <= move else self.windows[i] + math.copysign(move, gap)

        if self.mirror_change_at is not None and now >= self.mirror_change_at:
            self.mirrors_folded = self.mirror_wanted
            self.mirror_change_at = None

        if self.mode_change_at is not None and now >= self.mode_change_at:
            self.drive_mode = self.mode_wanted
            self.mode_change_at = None

        if self.tailgate_moving and now >= self.tailgate_moving:
            self.tailgate = True
            self.tailgate_moving = 0.0

        if speed > AUTO_LOCK_SPEED and not self.locked and not any(self.doors) and not self.tailgate:
            self.locked = True
            self.say(f"auto lock above {AUTO_LOCK_SPEED:.0f} km/h")

    # lamps follow the switch, the sensor and the rules

    def lamps(self):
        if self.light_switch == 0:
            low, parking = False, False
        elif self.light_switch == 1:
            low, parking = self.dark, self.dark
        elif self.light_switch == 2:
            low, parking = False, True
        else:
            low, parking = True, True
        fog_front = self.fog_front_req and low
        fog_rear = self.fog_rear_req and (low or fog_front)
        return low, parking, fog_front, fog_rear

    def toggle_door(self, i):
        if not self.doors[i] and self.locked:
            self.say(f"{DOOR_NAMES[i]} door is locked")
            return
        self.doors[i] = not self.doors[i]
        self.say(f"{DOOR_NAMES[i]} door {'open' if self.doors[i] else 'closed'}")


class Tyres:
    def __init__(self):
        self.pressure = [2.40, 2.38, 2.42, 2.40]
        self.leak = False

    def step(self, dt, speed):
        if self.leak:
            self.pressure[0] = max(1.2, self.pressure[0] - 0.03 * dt)
        # tyres warm up and gain a little while driving
        for i in range(4):
            self.pressure[i] += (0.0004 if speed > 20 else -0.0002) * dt
            self.pressure[i] = min(2.6, self.pressure[i])

    def reinflate(self):
        self.leak = False
        self.pressure = [2.40, 2.38, 2.42, 2.40]


class Drive:
    """A loop of parking, pulling away, cruising and stopping."""

    PHASES = [("park", 8.0), ("accelerate", 9.0), ("cruise", 10.0), ("brake", 7.0), ("stop", 4.0)]

    def __init__(self):
        self.t0 = time.monotonic()
        self.speed = 0.0
        self.odometer = 48214.3
        self.fuel = 62.0

    def phase(self, now):
        total = sum(d for _, d in self.PHASES)
        t = (now - self.t0) % total
        for name, duration in self.PHASES:
            if t < duration:
                return name, t / duration
            t -= duration
        return "park", 0.0

    def step(self, now, dt):
        name, x = self.phase(now)
        if name == "accelerate":
            self.speed = 52.0 * (1 - (1 - x) ** 2)
        elif name == "cruise":
            self.speed = 52.0 + 3.0 * math.sin(x * math.pi * 2)
        elif name == "brake":
            self.speed = 52.0 * (1 - x) ** 1.5
        else:
            self.speed = 0.0
        self.odometer += self.speed * dt / 3600.0
        self.fuel = max(5.0, self.fuel - self.speed * dt * 0.00002)
        return name

    def gear(self, phase):
        if phase == "park":
            return 0, 0
        actual = 0 if self.speed < 1 else min(6, 1 + int(self.speed / 12))
        return 3, actual


def raw_keys():
    """Put the terminal in cbreak mode so single key presses arrive."""
    if not sys.stdin.isatty():
        return None
    old = termios.tcgetattr(sys.stdin)
    tty.setcbreak(sys.stdin.fileno())
    return old


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-c", "--channel", default="vcan0", help="CAN interface (default: vcan0)")
    parser.add_argument("--drive", action="store_true", help="also play engine, ABS and gearbox")
    parser.add_argument("--dark", action="store_true", help="light sensor starts in night mode")
    parser.add_argument("--outside", type=float, default=31.0, help="outside temperature for BODY_1")
    args = parser.parse_args()

    db = cantools.database.load_file(str(DBC_PATH))
    cmd_msg = db.get_message_by_name("BODY_COMMAND")
    status_msg = db.get_message_by_name("BODY_STATUS")
    tpms_msg = db.get_message_by_name("TPMS_STATUS")
    abs_msg = db.get_message_by_name("ABS_1")
    eng1_msg = db.get_message_by_name("ENGINE_1")
    eng2_msg = db.get_message_by_name("ENGINE_2")
    tcm_msg = db.get_message_by_name("TCM_1")
    body1_msg = db.get_message_by_name("BODY_1")
    abs_in = abs_msg.frame_id

    try:
        bus = can.Bus(interface="socketcan", channel=args.channel,
                      can_filters=[{"can_id": cmd_msg.frame_id, "can_mask": 0x7FF},
                                   {"can_id": abs_in, "can_mask": 0x7FF}])
    except OSError as exc:
        sys.exit(f"cannot open {args.channel}: {exc}\ncreate it first: sudo tools/setup_vcan.sh")

    body = Body(args.dark)
    tyres = Tyres()
    drive = Drive() if args.drive else None
    phase = "park"

    def send(msg, values, with_crc=False):
        data = bytearray(msg.encode(values))
        if with_crc:
            data[7] = crc8(data[:7])
        bus.send(can.Message(arbitration_id=msg.frame_id, data=data, is_extended_id=False))

    counters = {"status": 0, "tpms": 0, "abs": 0, "eng1": 0}
    due = {"status": 0.0, "tpms": 0.0, "fast": 0.0, "tcm": 0.0, "slow": 0.0}
    last_counter = None
    crc_errors = 0
    counter_jumps = 0
    last_cmd = 0.0
    speed = 0.0
    last_step = time.monotonic()
    last_print = 0.0

    old_term = raw_keys()
    keys_open = True  # keys also work through a pipe, handy for scripted demos
    print(f"BCM + TPMS on {args.channel}{', driving' if drive else ''}. "
          "Keys: 1-4 doors, t tailgate, l leak, r pump up, d day/night, q quit")
    try:
        while True:
            frame = bus.recv(timeout=0.01)
            now = time.monotonic()
            dt = now - last_step
            last_step = now

            if frame is not None and len(frame.data) == 8 and frame.arbitration_id == cmd_msg.frame_id:
                data = bytes(frame.data)
                if crc8(data[:7]) != data[7]:
                    crc_errors += 1
                else:
                    cmd = cmd_msg.decode(data, decode_choices=False)
                    counter = cmd["BodyCommandCounter"]
                    if last_counter is not None and counter != (last_counter + 1) % 16:
                        counter_jumps += 1
                    last_counter = counter
                    if now - last_cmd > 1.0:
                        body.say("screen connected")
                    last_cmd = now
                    body.command(cmd, now, speed)
            elif frame is not None and frame.arbitration_id == abs_in and drive is None:
                speed = abs_msg.decode(bytes(frame.data))["VehicleSpeed"]

            if drive is not None:
                phase = drive.step(now, dt)
                speed = drive.speed

            body.step(now, dt, speed)
            tyres.step(dt, speed)
            low, parking, fog_front, fog_rear = body.lamps()

            if now >= due["status"]:
                due["status"] = now + 0.1
                values = {
                    "Locked": int(body.locked),
                    "DoorOpenFL": int(body.doors[0]), "DoorOpenFR": int(body.doors[1]),
                    "DoorOpenRL": int(body.doors[2]), "DoorOpenRR": int(body.doors[3]),
                    "TailgateOpen": int(body.tailgate),
                    "MirrorsFolded": int(body.mirrors_folded),
                    "WindowFL": round(body.windows[0]), "WindowFR": round(body.windows[1]),
                    "WindowRL": round(body.windows[2]), "WindowRR": round(body.windows[3]),
                    "LowBeamOn": int(low), "ParkingLampsOn": int(parking),
                    "FogFrontOn": int(fog_front), "FogRearOn": int(fog_rear),
                    "DriveModeActual": body.drive_mode,
                    "BodyStatusCounter": counters["status"], "BodyStatusCrc": 0,
                }
                counters["status"] = (counters["status"] + 1) % 16
                send(status_msg, values, with_crc=True)

            if now >= due["tpms"]:
                due["tpms"] = now + 0.5
                p = [round(x + random.uniform(-0.005, 0.005), 2) for x in tyres.pressure]
                send(tpms_msg, {
                    "PressureFL": p[0], "PressureFR": p[1], "PressureRL": p[2], "PressureRR": p[3],
                    "LowFL": int(p[0] < LOW_PRESSURE), "LowFR": int(p[1] < LOW_PRESSURE),
                    "LowRL": int(p[2] < LOW_PRESSURE), "LowRR": int(p[3] < LOW_PRESSURE),
                    "TpmsCounter": counters["tpms"],
                })
                counters["tpms"] = (counters["tpms"] + 1) % 16

            if drive is not None:
                lever, actual = drive.gear(phase)
                running = True
                if now >= due["fast"]:
                    due["fast"] = now + 0.02
                    rpm = 780 + drive.speed * 38 if lever != 0 else 760
                    send(eng1_msg, {"EngineSpeed": rpm, "ThrottlePosition": 18 if phase == "accelerate" else 4,
                                    "EngineRunning": int(running), "Engine1Counter": counters["eng1"]})
                    send(abs_msg, {"VehicleSpeed": drive.speed, "AbsFault": 0, "EscActive": 0, "EscOff": 0,
                                   "LongAcceleration": 0, "Abs1Counter": counters["abs"]})
                    counters["eng1"] = (counters["eng1"] + 1) % 16
                    counters["abs"] = (counters["abs"] + 1) % 16
                if now >= due["tcm"]:
                    due["tcm"] = now + 0.05
                    send(tcm_msg, {"GearLever": lever, "GearActual": actual, "TransOilTemp": 82})
                if now >= due["slow"]:
                    due["slow"] = now + 0.1
                    send(eng2_msg, {"CoolantTemp": 90, "OilPressure": 3.2, "FuelLevel": drive.fuel,
                                    "BatteryVoltage": 14.1, "CheckEngine": 0, "OilPressureLow": 0,
                                    "CoolantOverheat": 0, "ChargingFault": 0})
                    send(body1_msg, {"TurnLeft": 0, "TurnRight": 0, "HighBeam": 0, "LowBeam": int(low),
                                     "ParkingBrake": int(phase == "park"), "SeatbeltUnfastened": 0,
                                     "DoorOpen": int(any(body.doors) or body.tailgate),
                                     "OutsideTemp": args.outside, "Odometer": drive.odometer})

            if keys_open and select.select([sys.stdin], [], [], 0)[0]:
                key = sys.stdin.read(1)
                if key == "":
                    keys_open = False
                elif key in "1234":
                    body.toggle_door(int(key) - 1)
                elif key == "t" and body.tailgate:
                    body.tailgate = False
                    body.say("tailgate closed")
                elif key == "l":
                    tyres.leak = True
                    body.say("front left tyre leaking")
                elif key == "r":
                    tyres.reinflate()
                    body.say("tyres pumped up")
                elif key == "d":
                    body.dark = not body.dark
                    body.say("night" if body.dark else "day")
                elif key == "q":
                    break

            for text in body.events:
                print(f"\n  {text}")
            body.events.clear()

            if now - last_print > 0.25:
                last_print = now
                screen = "screen ok" if now - last_cmd < 0.5 else "no screen"
                windows = " ".join(f"{w:3.0f}" for w in body.windows)
                print(f"\r{speed:5.1f} km/h  {'locked  ' if body.locked else 'unlocked'}  win {windows}  "
                      f"{'night' if body.dark else 'day  '}  FL {tyres.pressure[0]:.2f} bar  {screen}  "
                      f"crc err {crc_errors}  jumps {counter_jumps}   ", end="", flush=True)
    except KeyboardInterrupt:
        pass
    finally:
        if old_term is not None:
            termios.tcsetattr(sys.stdin, termios.TCSADRAIN, old_term)
        print()
        bus.shutdown()


if __name__ == "__main__":
    main()
