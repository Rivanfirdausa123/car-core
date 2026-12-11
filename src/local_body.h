#pragma once

#include "can/frames.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

class CarState;

// Stand-in body controller inside car-core, for when no BCM is on the bus
// (simulator not running, no vcan0, --no-can). It answers the requests the
// same way tools/bcm_sim.py does, so every button still works. As soon as a
// real BCM is heard again, its frames take over.
class LocalBody : public QObject {
    Q_OBJECT

public:
    explicit LocalBody(CarState* state, QObject* parent = nullptr);

    // Normally CoreLink hands over each BODY_COMMAND it builds. Without
    // CoreLink, call this so LocalBody takes the commands itself.
    void takeCommandsItself();

    // One BODY_COMMAND. Only acts while the BCM is offline.
    void feed(const car::BodyCommand& command);

    // Moves windows and mirrors on by `seconds`. Public for the tests.
    void advance(double seconds);

    const car::BodyStatus& status() const { return body_; }

private:
    void update();
    void follow();

    CarState* state_;
    QTimer timer_;
    QElapsedTimer clock_;
    bool ownCommands_ = false;
    bool active_ = false;

    car::BodyStatus body_;
    std::array<int, 4> target_ {};
    double windowPos_[4] {};
    bool mirrorsWanted_ = false;
    double mirrorTimer_ = 0;
    bool lastTailgate_ = false;
    car::LockRequest lastLock_ = car::LockRequest::None;
};
