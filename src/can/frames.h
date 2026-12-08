#pragma once

// Byte layout of the frames in dbc/car.dbc. Plain C++ so it can be tested
// without Qt or a CAN interface.
//
// car-core sends BODY_COMMAND and reads everything else. The powertrain and
// HVAC frames have the same layout as in instrument-cluster and
// climate-panel, so all three programs can share one bus.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace car {

constexpr std::uint32_t kBodyCommandId = 0x320;
constexpr std::uint32_t kBodyStatusId = 0x328;
constexpr std::uint32_t kTpmsId = 0x3C0;
constexpr std::uint32_t kEngine1Id = 0x0C0;
constexpr std::uint32_t kAbs1Id = 0x160;
constexpr std::uint32_t kTcm1Id = 0x1A0;
constexpr std::uint32_t kEngine2Id = 0x2C0;
constexpr std::uint32_t kBody1Id = 0x3A0;
constexpr std::uint32_t kHvacControlId = 0x3B0;
constexpr std::uint32_t kHvacStatusId = 0x3B8;

using Payload = std::array<std::uint8_t, 8>;

enum Corner { FrontLeft = 0, FrontRight = 1, RearLeft = 2, RearRight = 3 };

enum class LockRequest { None = 0, Lock = 1, Unlock = 2 };

// Window target that tells the BCM to leave the window alone.
constexpr int kNoWindowRequest = 255;

struct BodyCommand {
    LockRequest lock = LockRequest::None;
    bool openTailgate = false;
    bool foldMirrors = false;
    int driveMode = 1;  // 0 Eco, 1 Comfort, 2 Sport
    std::array<int, 4> windowTarget {kNoWindowRequest, kNoWindowRequest, kNoWindowRequest, kNoWindowRequest};
    int lightSwitch = 1;  // 0 Off, 1 Auto, 2 Parking, 3 Low
    bool fogFront = false;
    bool fogRear = false;
    int ambientLevel = 0;  // 0..10
    int counter = 0;
};

struct BodyStatus {
    bool locked = false;
    std::array<bool, 4> doorOpen {};
    bool tailgateOpen = false;
    bool mirrorsFolded = false;
    std::array<int, 4> window {};  // percent open
    bool lowBeam = false;
    bool parkingLamps = false;
    bool fogFront = false;
    bool fogRear = false;
    int driveMode = 1;
    int counter = 0;
};

struct Tpms {
    std::array<double, 4> pressure {};  // bar
    std::array<bool, 4> low {};
    int counter = 0;
};

struct HvacControl {
    bool power = false;
    bool autoMode = false;
    int fanSpeed = 0;
    double driverSetpoint = 22.0;
    double passengerSetpoint = 22.0;
};

// CRC-8 SAE J1850: poly 0x1D, init 0xFF, final xor 0xFF.
std::uint8_t crc8(const std::uint8_t* data, std::size_t size);

// Fills in the CRC byte as well.
Payload encode(const BodyCommand& command);

// Returns nothing for short frames and for a wrong CRC.
std::optional<BodyStatus> decodeBodyStatus(const std::uint8_t* data, std::size_t size);
std::optional<Tpms> decodeTpms(const std::uint8_t* data, std::size_t size);

// Single signals out of the frames the other ECUs send.
std::optional<double> decodeVehicleSpeed(const std::uint8_t* data, std::size_t size);  // ABS_1, km/h
std::optional<int> decodeGearLever(const std::uint8_t* data, std::size_t size);         // TCM_1, 0..4
std::optional<double> decodeFuelLevel(const std::uint8_t* data, std::size_t size);      // ENGINE_2, %
std::optional<double> decodeBatteryVoltage(const std::uint8_t* data, std::size_t size); // ENGINE_2, V
std::optional<double> decodeOutsideTemp(const std::uint8_t* data, std::size_t size);    // BODY_1, degC
std::optional<double> decodeOdometer(const std::uint8_t* data, std::size_t size);       // BODY_1, km
std::optional<HvacControl> decodeHvacControl(const std::uint8_t* data, std::size_t size);
std::optional<double> decodeCabinTemp(const std::uint8_t* data, std::size_t size);      // HVAC_STATUS, degC

}  // namespace car
