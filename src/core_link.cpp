#include "core_link.h"

#include "bus_monitor.h"
#include "can/can_socket.h"
#include "can/frames.h"
#include "car_state.h"
#include "local_body.h"

namespace {

constexpr int kCycleMs = 100;
constexpr int kRetryMs = 2000;

// About three missed cycles and the sender counts as gone.
constexpr qint64 kBcmTimeoutMs = 400;
constexpr qint64 kTpmsTimeoutMs = 1600;
constexpr qint64 kPowertrainTimeoutMs = 500;
constexpr qint64 kClimatePanelTimeoutMs = 400;
constexpr qint64 kHvacTimeoutMs = 1600;

const std::uint8_t* bytes(const QByteArray& payload)
{
    return reinterpret_cast<const std::uint8_t*>(payload.constData());
}

bool fresh(const QElapsedTimer& t, qint64 timeoutMs)
{
    return t.isValid() && t.elapsed() < timeoutMs;
}

}  // namespace

CoreLink::CoreLink(CarState* state, BusMonitor* monitor, QString interfaceName, QObject* parent)
    : QObject(parent)
    , state_(state)
    , monitor_(monitor)
    , interfaceName_(std::move(interfaceName))
    , socket_(new CanSocket(this))
{
    // No receive filter: the bus page shows every frame on the bus.
    connect(socket_, &CanSocket::frameReceived, this, &CoreLink::handleFrame);
    connect(socket_, &CanSocket::failed, this, [this](const QString& reason) {
        state_->setBus(interfaceName_, reason);
        retry_.start();
    });
    connect(state_, &CarState::requestChanged, this, &CoreLink::sendCommand);

    cycle_.setInterval(kCycleMs);
    connect(&cycle_, &QTimer::timeout, this, &CoreLink::sendCommand);

    retry_.setInterval(kRetryMs);
    retry_.setSingleShot(true);
    connect(&retry_, &QTimer::timeout, this, &CoreLink::connectBus);

    watchdog_.setInterval(100);
    connect(&watchdog_, &QTimer::timeout, this, &CoreLink::checkNodes);
}

void CoreLink::start()
{
    connectBus();
    cycle_.start();
    watchdog_.start();
}

void CoreLink::connectBus()
{
    if (socket_->open(interfaceName_)) {
        state_->setBus(interfaceName_, {});
        return;
    }
    // vcan0 is often created after the screen starts, so keep trying
    state_->setBus(interfaceName_, socket_->errorString());
    retry_.start();
}

void CoreLink::sendCommand()
{
    const car::BodyCommand command = state_->takeCommand();
    if (local_) {
        local_->feed(command);
    }
    if (!socket_->isOpen()) {
        return;
    }
    const car::Payload payload = car::encode(command);
    const QByteArray data(reinterpret_cast<const char*>(payload.data()), static_cast<int>(payload.size()));
    if (socket_->send(car::kBodyCommandId, data)) {
        monitor_->record(car::kBodyCommandId, data, true);
    }
}

void CoreLink::handleFrame(quint32 id, const QByteArray& payload)
{
    monitor_->record(id, payload, false);

    const std::uint8_t* d = bytes(payload);
    const auto n = static_cast<std::size_t>(payload.size());

    switch (id) {
    case car::kBodyStatusId:
        if (const auto status = car::decodeBodyStatus(d, n)) {
            lastBcm_.start();
            state_->applyBodyStatus(*status);
        } else if (n == 8) {
            state_->countCrcError();
        }
        break;
    case car::kTpmsId:
        if (const auto tpms = car::decodeTpms(d, n)) {
            lastTpms_.start();
            state_->applyTpms(*tpms);
        }
        break;
    case car::kAbs1Id:
        if (const auto speed = car::decodeVehicleSpeed(d, n)) {
            lastPowertrain_.start();
            state_->setSpeed(*speed);
        }
        break;
    case car::kTcm1Id:
        if (const auto lever = car::decodeGearLever(d, n)) {
            state_->setGear(*lever);
        }
        break;
    case car::kEngine2Id: {
        const auto fuel = car::decodeFuelLevel(d, n);
        const auto battery = car::decodeBatteryVoltage(d, n);
        if (fuel && battery) {
            state_->setEngineData(*fuel, *battery);
        }
        break;
    }
    case car::kBody1Id: {
        const auto outside = car::decodeOutsideTemp(d, n);
        const auto odometer = car::decodeOdometer(d, n);
        if (outside && odometer) {
            state_->setBodyData(*outside, *odometer);
        }
        break;
    }
    case car::kHvacControlId:
        if (const auto control = car::decodeHvacControl(d, n)) {
            lastClimatePanel_.start();
            state_->applyHvacControl(*control);
        }
        break;
    case car::kHvacStatusId:
        if (const auto cabin = car::decodeCabinTemp(d, n)) {
            lastHvac_.start();
            state_->setCabinTemp(*cabin);
        }
        break;
    default:
        break;
    }
}

void CoreLink::checkNodes()
{
    state_->setOnline(fresh(lastBcm_, kBcmTimeoutMs), fresh(lastTpms_, kTpmsTimeoutMs),
                      fresh(lastPowertrain_, kPowertrainTimeoutMs),
                      fresh(lastClimatePanel_, kClimatePanelTimeoutMs), fresh(lastHvac_, kHvacTimeoutMs));
}
