#include "local_body.h"

#include "car_state.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr int kTickMs = 100;
constexpr double kWindowSpeed = 25.0;  // percent per second, about 4 s end to end
constexpr double kMirrorTime = 0.8;    // seconds to fold or unfold

}  // namespace

LocalBody::LocalBody(CarState* state, QObject* parent)
    : QObject(parent)
    , state_(state)
{
    connect(state_, &CarState::linkChanged, this, &LocalBody::follow);
    timer_.setInterval(kTickMs);
    connect(&timer_, &QTimer::timeout, this, &LocalBody::update);
    follow();
}

void LocalBody::takeCommandsItself()
{
    ownCommands_ = true;
    connect(state_, &CarState::requestChanged, this, [this] { feed(state_->takeCommand()); });
}

// Takes over from where the real BCM left off, and steps back when it returns
void LocalBody::follow()
{
    const bool active = !state_->bcmOnline();
    if (active == active_) {
        return;
    }
    active_ = active;
    state_->setLocalBody(active);
    if (active) {
        body_ = state_->bodyStatus();
        for (std::size_t i = 0; i < 4; ++i) {
            target_[i] = body_.window[i];
            windowPos_[i] = body_.window[i];
        }
        mirrorsWanted_ = body_.mirrorsFolded;
        mirrorTimer_ = 0;
        clock_.start();
        timer_.start();
        state_->applyBodyStatus(body_);
    } else {
        timer_.stop();
    }
}

void LocalBody::feed(const car::BodyCommand& c)
{
    if (!active_) {
        return;
    }

    // Lock and tailgate come as a burst of three frames: act on the first
    if (c.lock != lastLock_) {
        const bool closed = !body_.tailgateOpen
            && std::none_of(body_.doorOpen.begin(), body_.doorOpen.end(), [](bool o) { return o; });
        if (c.lock == car::LockRequest::Lock && closed) {
            body_.locked = true;
        } else if (c.lock == car::LockRequest::Unlock) {
            body_.locked = false;
        }
    }
    lastLock_ = c.lock;

    // No hand to shut it here, so a second press closes it (powered tailgate)
    if (c.openTailgate && !lastTailgate_) {
        if (body_.tailgateOpen) {
            body_.tailgateOpen = false;
        } else if (!body_.locked) {
            body_.tailgateOpen = true;
        }
    }
    lastTailgate_ = c.openTailgate;

    for (std::size_t i = 0; i < 4; ++i) {
        if (c.windowTarget[i] != car::kNoWindowRequest) {
            target_[i] = std::clamp(c.windowTarget[i], 0, 100);
        }
    }

    if (c.foldMirrors != mirrorsWanted_) {
        mirrorsWanted_ = c.foldMirrors;
        mirrorTimer_ = kMirrorTime;
    }

    // AUTO is taken as daylight: lamps stay off
    body_.parkingLamps = c.lightSwitch == 2 || c.lightSwitch == 3;
    body_.lowBeam = c.lightSwitch == 3;
    body_.fogFront = c.fogFront && body_.lowBeam;
    body_.fogRear = c.fogRear && body_.lowBeam;
    body_.driveMode = c.driveMode;

    state_->applyBodyStatus(body_);
}

void LocalBody::advance(double seconds)
{
    for (std::size_t i = 0; i < 4; ++i) {
        const double step = kWindowSpeed * seconds;
        const double diff = target_[i] - windowPos_[i];
        windowPos_[i] += std::clamp(diff, -step, step);
        body_.window[i] = static_cast<int>(std::lround(windowPos_[i]));
    }
    if (mirrorTimer_ > 0) {
        mirrorTimer_ -= seconds;
        if (mirrorTimer_ <= 0) {
            body_.mirrorsFolded = mirrorsWanted_;
        }
    }
}

void LocalBody::update()
{
    if (ownCommands_) {
        feed(state_->takeCommand());
    }
    const double seconds = clock_.restart() / 1000.0;
    const auto before = body_;
    advance(seconds);
    if (body_.window != before.window || body_.mirrorsFolded != before.mirrorsFolded) {
        state_->applyBodyStatus(body_);
    }
}
