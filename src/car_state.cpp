#include "car_state.h"

#include <QtMath>

#include <algorithm>

namespace {

// Events are repeated in this many BODY_COMMAND frames, so one lost frame
// does not lose the request.
constexpr int kEventFrames = 3;

// Above these speeds the request is refused.
constexpr double kTailgateMaxSpeed = 3.0;
constexpr double kMirrorFoldMaxSpeed = 10.0;

}  // namespace

CarState::CarState(QObject* parent)
    : QObject(parent)
    , speed_(qQNaN())
    , fuelLevel_(qQNaN())
    , batteryVoltage_(qQNaN())
    , outsideTemp_(qQNaN())
    , odometer_(qQNaN())
    , cabinTemp_(qQNaN())
{
}

void CarState::say(const QString& text)
{
    notice_ = text;
    Q_EMIT noticeChanged();
}

void CarState::clearNotice()
{
    if (!notice_.isEmpty()) {
        notice_.clear();
        Q_EMIT noticeChanged();
    }
}

bool CarState::moving(double above) const
{
    return !qIsNaN(speed_) && speed_ >= above;
}

void CarState::setLightSwitch(int value)
{
    value = std::clamp(value, 0, 3);
    if (value == lightSwitch_) {
        return;
    }
    lightSwitch_ = value;
    // Fog lamps need the dipped beam (or AUTO) behind them
    if (value == LightsOff || value == LightsParking) {
        fogFront_ = false;
        fogRear_ = false;
    }
    Q_EMIT requestChanged();
}

void CarState::setFogFront(bool on)
{
    if (on == fogFront_) {
        return;
    }
    if (on && (lightSwitch_ == LightsOff || lightSwitch_ == LightsParking)) {
        lightSwitch_ = LightsLow;
        say(QStringLiteral("Low beam on"));
    }
    fogFront_ = on;
    Q_EMIT requestChanged();
}

void CarState::setFogRear(bool on)
{
    if (on == fogRear_) {
        return;
    }
    if (on && (lightSwitch_ == LightsOff || lightSwitch_ == LightsParking)) {
        lightSwitch_ = LightsLow;
        say(QStringLiteral("Low beam on"));
    }
    fogRear_ = on;
    Q_EMIT requestChanged();
}

void CarState::setAmbientLevel(int level)
{
    level = std::clamp(level, 0, 10);
    if (level != ambientLevel_) {
        ambientLevel_ = level;
        Q_EMIT requestChanged();
    }
}

void CarState::setFoldMirrors(bool fold)
{
    if (fold == foldMirrors_) {
        return;
    }
    if (fold && moving(kMirrorFoldMaxSpeed)) {
        say(QStringLiteral("Too fast to fold the mirrors"));
        Q_EMIT requestChanged();  // puts the switch back
        return;
    }
    foldMirrors_ = fold;
    Q_EMIT requestChanged();
}

void CarState::setDriveMode(int mode)
{
    mode = std::clamp(mode, 0, 2);
    if (mode != driveMode_) {
        driveMode_ = mode;
        Q_EMIT requestChanged();
    }
}

QVariantList CarState::windowTargets() const
{
    QVariantList out;
    for (std::size_t i = 0; i < 4; ++i) {
        // Until the driver touches a window, show where it really is
        out << (windowTarget_[i] == car::kNoWindowRequest ? body_.window[i] : windowTarget_[i]);
    }
    return out;
}

void CarState::setWindow(int corner, int percent)
{
    if (corner < 0 || corner > 3) {
        return;
    }
    percent = std::clamp(percent, 0, 100);
    if (windowTarget_[static_cast<std::size_t>(corner)] != percent) {
        windowTarget_[static_cast<std::size_t>(corner)] = percent;
        Q_EMIT windowTargetsChanged();
        Q_EMIT requestChanged();
    }
}

void CarState::setAllWindows(int percent)
{
    percent = std::clamp(percent, 0, 100);
    windowTarget_.fill(percent);
    Q_EMIT windowTargetsChanged();
    Q_EMIT requestChanged();
}

void CarState::runWindow(int corner, int end)
{
    if (corner < 0 || corner > 3) {
        return;
    }
    const auto i = static_cast<std::size_t>(corner);
    const int actual = body_.window[i];
    const int target = windowTarget_[i] == car::kNoWindowRequest ? actual : windowTarget_[i];
    const bool movingThatWay = target != actual && (end > actual) == (target > actual);
    setWindow(corner, movingThatWay ? actual : end);
}

void CarState::windowUp(int corner)
{
    runWindow(corner, 0);
}

void CarState::windowDown(int corner)
{
    runWindow(corner, 100);
}

void CarState::lock()
{
    if (anyDoorOpen() || body_.tailgateOpen) {
        say(QStringLiteral("Close the doors first"));
        return;
    }
    lockEvent_ = car::LockRequest::Lock;
    lockFrames_ = kEventFrames;
    Q_EMIT requestChanged();
}

void CarState::unlock()
{
    lockEvent_ = car::LockRequest::Unlock;
    lockFrames_ = kEventFrames;
    Q_EMIT requestChanged();
}

void CarState::openTailgate()
{
    if (body_.tailgateOpen) {
        // A real BCM leaves closing to the driver; LocalBody closes it
        if (localBody_) {
            tailgateFrames_ = kEventFrames;
            Q_EMIT requestChanged();
        }
        return;
    }
    if (moving(kTailgateMaxSpeed)) {
        say(QStringLiteral("Stop the car first"));
        return;
    }
    if (body_.locked) {
        say(QStringLiteral("Unlock the car first"));
        return;
    }
    tailgateFrames_ = kEventFrames;
    Q_EMIT requestChanged();
}

car::BodyCommand CarState::takeCommand()
{
    car::BodyCommand c;
    if (lockFrames_ > 0) {
        c.lock = lockEvent_;
        --lockFrames_;
    }
    if (tailgateFrames_ > 0) {
        c.openTailgate = true;
        --tailgateFrames_;
    }
    c.foldMirrors = foldMirrors_;
    c.driveMode = driveMode_;
    c.windowTarget = windowTarget_;
    c.lightSwitch = lightSwitch_;
    c.fogFront = fogFront_;
    c.fogRear = fogRear_;
    c.ambientLevel = ambientLevel_;
    c.counter = counter_;
    counter_ = (counter_ + 1) & 0x0F;
    return c;
}

QVariantList CarState::doorsOpen() const
{
    QVariantList out;
    for (bool open : body_.doorOpen) {
        out << open;
    }
    return out;
}

bool CarState::anyDoorOpen() const
{
    return std::any_of(body_.doorOpen.begin(), body_.doorOpen.end(), [](bool open) { return open; });
}

QVariantList CarState::windows() const
{
    QVariantList out;
    for (int w : body_.window) {
        out << w;
    }
    return out;
}

QVariantList CarState::tyrePressures() const
{
    QVariantList out;
    for (double p : tpms_.pressure) {
        out << (haveTpms_ ? p : qQNaN());
    }
    return out;
}

QVariantList CarState::tyreLow() const
{
    QVariantList out;
    for (bool low : tpms_.low) {
        out << low;
    }
    return out;
}

void CarState::applyBodyStatus(const car::BodyStatus& status)
{
    const bool windowsMoved = status.window != body_.window;
    body_ = status;
    Q_EMIT bodyChanged();
    if (windowsMoved) {
        Q_EMIT windowTargetsChanged();  // follows the windows until touched
    }
}

void CarState::applyTpms(const car::Tpms& tpms)
{
    tpms_ = tpms;
    haveTpms_ = true;
    Q_EMIT tyresChanged();
}

void CarState::setSpeed(double kmh)
{
    if (kmh != speed_) {
        speed_ = kmh;
        Q_EMIT vehicleChanged();
    }
}

void CarState::setGear(int lever)
{
    static const char* const names[] = {"P", "R", "N", "D", "S"};
    const QString gear = lever >= 0 && lever <= 4 ? QString::fromLatin1(names[lever]) : QString();
    if (gear != gear_) {
        gear_ = gear;
        Q_EMIT vehicleChanged();
    }
}

void CarState::setEngineData(double fuelLevel, double batteryVoltage)
{
    if (fuelLevel != fuelLevel_ || batteryVoltage != batteryVoltage_) {
        fuelLevel_ = fuelLevel;
        batteryVoltage_ = batteryVoltage;
        Q_EMIT vehicleChanged();
    }
}

void CarState::setBodyData(double outsideTemp, double odometer)
{
    if (outsideTemp != outsideTemp_ || odometer != odometer_) {
        outsideTemp_ = outsideTemp;
        odometer_ = odometer;
        Q_EMIT vehicleChanged();
    }
}

void CarState::applyHvacControl(const car::HvacControl& control)
{
    hvac_ = control;
    Q_EMIT climateChanged();
}

void CarState::setCabinTemp(double celsius)
{
    if (celsius != cabinTemp_) {
        cabinTemp_ = celsius;
        Q_EMIT climateChanged();
    }
}

void CarState::setBus(const QString& name, const QString& error)
{
    busName_ = name;
    busError_ = error;
    Q_EMIT linkChanged();
}

void CarState::setOnline(bool bcm, bool tpms, bool powertrain, bool climatePanel, bool hvac)
{
    if (bcm == bcmOnline_ && tpms == tpmsOnline_ && powertrain == powertrainOnline_
        && climatePanel == climatePanelOnline_ && hvac == hvacOnline_) {
        return;
    }
    bcmOnline_ = bcm;
    tpmsOnline_ = tpms;
    powertrainOnline_ = powertrain;
    climatePanelOnline_ = climatePanel;
    hvacOnline_ = hvac;

    // Old readings are worse than none
    if (!powertrain) {
        speed_ = qQNaN();
        gear_.clear();
        Q_EMIT vehicleChanged();
    }
    if (!tpms) {
        haveTpms_ = false;
        Q_EMIT tyresChanged();
    }
    if (!hvac) {
        cabinTemp_ = qQNaN();
        Q_EMIT climateChanged();
    }
    Q_EMIT linkChanged();
}

void CarState::setLocalBody(bool on)
{
    if (on != localBody_) {
        localBody_ = on;
        Q_EMIT linkChanged();
    }
}

void CarState::countCrcError()
{
    ++crcErrors_;
    Q_EMIT linkChanged();
}
