#include "can/frames.h"

#include <algorithm>

namespace car {

namespace {

std::uint8_t bits(int value, int width)
{
    return static_cast<std::uint8_t>(std::clamp(value, 0, (1 << width) - 1));
}

bool bit(const std::uint8_t* data, int n)
{
    return (data[n / 8] >> (n % 8)) & 1;
}

bool crcOk(const std::uint8_t* data)
{
    return crc8(data, 7) == data[7];
}

}  // namespace

std::uint8_t crc8(const std::uint8_t* data, std::size_t size)
{
    std::uint8_t crc = 0xFF;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x80) ? static_cast<std::uint8_t>((crc << 1) ^ 0x1D) : static_cast<std::uint8_t>(crc << 1);
        }
    }
    return crc ^ 0xFF;
}

Payload encode(const BodyCommand& c)
{
    Payload p {};
    p[0] = static_cast<std::uint8_t>(bits(static_cast<int>(c.lock), 2) | c.openTailgate << 2 | c.foldMirrors << 3
                                     | bits(c.driveMode, 2) << 4);
    for (int i = 0; i < 4; ++i) {
        const int target = c.windowTarget[static_cast<std::size_t>(i)];
        p[static_cast<std::size_t>(1 + i)] = target == kNoWindowRequest ? 0xFF : bits(std::min(target, 100), 8);
    }
    p[5] = static_cast<std::uint8_t>(bits(c.lightSwitch, 2) | c.fogFront << 2 | c.fogRear << 3
                                     | bits(std::min(c.ambientLevel, 10), 4) << 4);
    p[6] = bits(c.counter & 0x0F, 4);
    p[7] = crc8(p.data(), 7);
    return p;
}

std::optional<BodyStatus> decodeBodyStatus(const std::uint8_t* d, std::size_t size)
{
    if (size < 8 || !crcOk(d)) {
        return std::nullopt;
    }
    BodyStatus s;
    s.locked = bit(d, 0);
    for (int i = 0; i < 4; ++i) {
        s.doorOpen[static_cast<std::size_t>(i)] = bit(d, 1 + i);
        s.window[static_cast<std::size_t>(i)] = std::min<int>(d[1 + i], 100);
    }
    s.tailgateOpen = bit(d, 5);
    s.mirrorsFolded = bit(d, 6);
    s.lowBeam = bit(d, 40);
    s.parkingLamps = bit(d, 41);
    s.fogFront = bit(d, 42);
    s.fogRear = bit(d, 43);
    s.driveMode = std::min((d[5] >> 4) & 0x03, 2);
    s.counter = d[6] & 0x0F;
    return s;
}

std::optional<Tpms> decodeTpms(const std::uint8_t* d, std::size_t size)
{
    if (size < 7) {
        return std::nullopt;
    }
    Tpms t;
    for (int i = 0; i < 4; ++i) {
        t.pressure[static_cast<std::size_t>(i)] = d[i] * 0.02;
        t.low[static_cast<std::size_t>(i)] = bit(d, 32 + i);
    }
    t.counter = d[6] & 0x0F;
    return t;
}

std::optional<double> decodeVehicleSpeed(const std::uint8_t* d, std::size_t size)
{
    if (size < 2) {
        return std::nullopt;
    }
    // Motorola, MSB in byte 0
    return ((d[0] << 8) | d[1]) * 0.01;
}

std::optional<int> decodeGearLever(const std::uint8_t* d, std::size_t size)
{
    if (size < 1) {
        return std::nullopt;
    }
    return d[0] & 0x07;
}

std::optional<double> decodeFuelLevel(const std::uint8_t* d, std::size_t size)
{
    if (size < 3) {
        return std::nullopt;
    }
    return d[2] * 0.4;
}

std::optional<double> decodeBatteryVoltage(const std::uint8_t* d, std::size_t size)
{
    if (size < 4) {
        return std::nullopt;
    }
    return d[3] * 0.1;
}

std::optional<double> decodeOutsideTemp(const std::uint8_t* d, std::size_t size)
{
    if (size < 2) {
        return std::nullopt;
    }
    return d[1] * 0.5 - 40.0;
}

std::optional<double> decodeOdometer(const std::uint8_t* d, std::size_t size)
{
    if (size < 5) {
        return std::nullopt;
    }
    // 24 bit Motorola starting at bit 23: bytes 2, 3, 4, MSB first
    return ((d[2] << 16) | (d[3] << 8) | d[4]) * 0.1;
}

std::optional<HvacControl> decodeHvacControl(const std::uint8_t* d, std::size_t size)
{
    if (size < 8 || !crcOk(d)) {
        return std::nullopt;
    }
    HvacControl h;
    h.power = bit(d, 0);
    h.autoMode = bit(d, 1);
    h.fanSpeed = d[1] & 0x0F;
    h.driverSetpoint = d[2] * 0.5;
    h.passengerSetpoint = d[3] * 0.5;
    return h;
}

std::optional<double> decodeCabinTemp(const std::uint8_t* d, std::size_t size)
{
    if (size < 1) {
        return std::nullopt;
    }
    return d[0] * 0.5 - 40.0;
}

}  // namespace car
