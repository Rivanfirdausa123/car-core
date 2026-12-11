// Frame bytes and the rules in CarState. The expected bytes were produced
// with cantools from dbc/car.dbc, so encoder, decoder and DBC agree.

#include "can/frames.h"
#include "car_state.h"
#include "display_settings.h"
#include "local_body.h"

#include <QSignalSpy>
#include <QtTest>

namespace {

car::Payload bytes(std::initializer_list<int> list)
{
    car::Payload p {};
    int i = 0;
    for (int b : list) {
        p[static_cast<std::size_t>(i++)] = static_cast<std::uint8_t>(b);
    }
    return p;
}

}  // namespace

class CarTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // Keep the display setting away from the real ~/.config
        QStandardPaths::setTestModeEnabled(true);
    }

    void lightOrDarkIsKept()
    {
        {
            DisplaySettings d;
            d.setLight(false);
            d.toggle();
            QVERIFY(d.light());
        }
        DisplaySettings again;
        QVERIFY(again.light());

        // --theme on the command line is for one run only
        again.force(false);
        QVERIFY(!again.light());
        DisplaySettings third;
        QVERIFY(third.light());
        third.setLight(false);
    }

    void localBodyAnswersWithoutBcm()
    {
        CarState car;
        LocalBody local(&car);
        QVERIFY(car.localBody());

        car.lock();
        local.feed(car.takeCommand());
        QVERIFY(car.locked());

        // Locked: the tailgate stays shut
        car.openTailgate();
        QCOMPARE(car.notice(), QStringLiteral("Unlock the car first"));

        car.unlock();
        local.feed(car.takeCommand());
        QVERIFY(!car.locked());

        // The rest of the burst must not toggle it back
        car.openTailgate();
        for (int i = 0; i < 4; ++i)
            local.feed(car.takeCommand());
        QVERIFY(car.tailgateOpen());
        car.openTailgate();
        local.feed(car.takeCommand());
        QVERIFY(!car.tailgateOpen());

        car.windowDown(car::FrontLeft);
        local.feed(car.takeCommand());
        local.advance(2.0);
        QCOMPARE(local.status().window[0], 50);
        local.advance(5.0);
        QCOMPARE(local.status().window[0], 100);

        car.setLightSwitch(CarState::LightsLow);
        car.setFogFront(true);
        local.feed(car.takeCommand());
        QVERIFY(car.lowBeamOn());
        QVERIFY(car.fogFrontOn());

        // A real BCM turns up: LocalBody steps back
        car.setOnline(true, false, false, false, false);
        QVERIFY(!car.localBody());
        car.lock();
        local.feed(car.takeCommand());
        QVERIFY(!car.locked());
    }

    void encodesBodyCommand()
    {
        car::BodyCommand c;
        c.lock = car::LockRequest::Lock;
        c.foldMirrors = true;
        c.driveMode = 2;
        c.windowTarget = {40, car::kNoWindowRequest, 0, 100};
        c.lightSwitch = 3;
        c.fogFront = true;
        c.ambientLevel = 7;
        c.counter = 5;
        QCOMPARE(car::encode(c), bytes({0x29, 0x28, 0xFF, 0x00, 0x64, 0x77, 0x05, 0xCA}));
    }

    void decodesBodyStatus()
    {
        const auto p = bytes({0x25, 0x19, 0x00, 0x64, 0x03, 0x0B, 0x09, 0x6E});
        const auto s = car::decodeBodyStatus(p.data(), p.size());
        QVERIFY(s);
        QVERIFY(s->locked);
        QVERIFY(!s->doorOpen[0]);
        QVERIFY(s->doorOpen[1]);
        QVERIFY(s->tailgateOpen);
        QVERIFY(!s->mirrorsFolded);
        QCOMPARE(s->window[0], 25);
        QCOMPARE(s->window[2], 100);
        QCOMPARE(s->window[3], 3);
        QVERIFY(s->lowBeam);
        QVERIFY(s->parkingLamps);
        QVERIFY(!s->fogFront);
        QVERIFY(s->fogRear);
        QCOMPARE(s->driveMode, 0);
        QCOMPARE(s->counter, 9);
    }

    void rejectsBadCrc()
    {
        auto p = bytes({0x25, 0x19, 0x00, 0x64, 0x03, 0x0B, 0x09, 0x6E});
        p[7] ^= 0x01;
        QVERIFY(!car::decodeBodyStatus(p.data(), p.size()));
    }

    void decodesTpms()
    {
        const auto p = bytes({0x78, 0x77, 0x5A, 0x7D, 0x04, 0x00, 0x03, 0x00});
        const auto t = car::decodeTpms(p.data(), p.size());
        QVERIFY(t);
        QCOMPARE(t->pressure[0], 2.4);
        QCOMPARE(t->pressure[1], 2.38);
        QCOMPARE(t->pressure[2], 1.8);
        QVERIFY(t->low[2]);
        QVERIFY(!t->low[0]);
    }

    void decodesOtherEcus()
    {
        const auto abs = bytes({0x22, 0x3D});
        QCOMPARE(*car::decodeVehicleSpeed(abs.data(), abs.size()), 87.65);

        const auto engine = bytes({0x82, 0x4B, 0x9C, 0x8D});
        QCOMPARE(*car::decodeFuelLevel(engine.data(), engine.size()), 62.4);
        QCOMPARE(*car::decodeBatteryVoltage(engine.data(), engine.size()), 14.1);

        const auto body = bytes({0x00, 0x8F, 0x07, 0x5B, 0x5F});
        QCOMPARE(*car::decodeOutsideTemp(body.data(), body.size()), 31.5);
        QCOMPARE(*car::decodeOdometer(body.data(), body.size()), 48214.3);

        const auto hvac = bytes({0x07, 0x14, 0x2B, 0x2E, 0x00, 0x00, 0x02, 0x18});
        const auto h = car::decodeHvacControl(hvac.data(), hvac.size());
        QVERIFY(h);
        QVERIFY(h->power);
        QVERIFY(h->autoMode);
        QCOMPARE(h->fanSpeed, 4);
        QCOMPARE(h->driverSetpoint, 21.5);
        QCOMPARE(h->passengerSetpoint, 23.0);
    }

    void lockIsAnEventOfThreeFrames()
    {
        CarState car;
        car.lock();
        QCOMPARE(car.takeCommand().lock, car::LockRequest::Lock);
        QCOMPARE(car.takeCommand().lock, car::LockRequest::Lock);
        QCOMPARE(car.takeCommand().lock, car::LockRequest::Lock);
        QCOMPARE(car.takeCommand().lock, car::LockRequest::None);
    }

    void counterWraps()
    {
        CarState car;
        for (int i = 0; i < 16; ++i) {
            QCOMPARE(car.takeCommand().counter, i);
        }
        QCOMPARE(car.takeCommand().counter, 0);
    }

    void refusesToLockWithADoorOpen()
    {
        CarState car;
        car::BodyStatus s;
        s.doorOpen[car::RearLeft] = true;
        car.applyBodyStatus(s);
        car.lock();
        QCOMPARE(car.takeCommand().lock, car::LockRequest::None);
        QVERIFY(!car.notice().isEmpty());
    }

    void tailgateOnlyWhenStoppedAndUnlocked()
    {
        CarState car;
        car.setSpeed(40.0);
        car.openTailgate();
        QVERIFY(!car.takeCommand().openTailgate);
        QVERIFY(car.notice().contains(QStringLiteral("Stop")));

        car.setSpeed(0.0);
        car::BodyStatus locked;
        locked.locked = true;
        car.applyBodyStatus(locked);
        car.openTailgate();
        QVERIFY(!car.takeCommand().openTailgate);

        car.applyBodyStatus(car::BodyStatus {});
        car.openTailgate();
        QVERIFY(car.takeCommand().openTailgate);
    }

    void fogLampsBringTheLowBeam()
    {
        CarState car;
        car.setLightSwitch(CarState::LightsOff);
        car.setFogFront(true);
        QCOMPARE(car.lightSwitch(), int(CarState::LightsLow));
        QVERIFY(car.fogFront());

        car.setLightSwitch(CarState::LightsParking);
        QVERIFY(!car.fogFront());
        QVERIFY(!car.fogRear());
    }

    void mirrorsDoNotFoldAtSpeed()
    {
        CarState car;
        car.setSpeed(50.0);
        car.setFoldMirrors(true);
        QVERIFY(!car.foldMirrors());
        car.setSpeed(5.0);
        car.setFoldMirrors(true);
        QVERIFY(car.foldMirrors());
    }

    void windowsAreLeftAloneUntilTouched()
    {
        CarState car;
        car::BodyStatus s;
        s.window = {30, 0, 0, 0};
        car.applyBodyStatus(s);
        QCOMPARE(car.windowTargets().at(0).toInt(), 30);
        QCOMPARE(car.takeCommand().windowTarget[0], car::kNoWindowRequest);

        car.setWindow(car::FrontLeft, 80);
        const auto c = car.takeCommand();
        QCOMPARE(c.windowTarget[0], 80);
        QCOMPARE(c.windowTarget[1], car::kNoWindowRequest);
    }

    void windowSwitchRunsAndStops()
    {
        CarState car;
        car::BodyStatus s;
        s.window = {0, 0, 0, 0};
        car.applyBodyStatus(s);

        car.windowDown(car::FrontLeft);
        QCOMPARE(car.takeCommand().windowTarget[0], 100);

        // Glass on its way down, second press stops it
        s.window[0] = 40;
        car.applyBodyStatus(s);
        car.windowDown(car::FrontLeft);
        QCOMPARE(car.takeCommand().windowTarget[0], 40);

        // From there, up runs it closed
        car.windowUp(car::FrontLeft);
        QCOMPARE(car.takeCommand().windowTarget[0], 0);
    }

    void requestsAreSentRightAway()
    {
        CarState car;
        QSignalSpy spy(&car, &CarState::requestChanged);
        car.setDriveMode(CarState::Sport);
        car.setAmbientLevel(9);
        QCOMPARE(spy.count(), 2);

        // Body status alone must not trigger an extra BODY_COMMAND
        car::BodyStatus s;
        s.window = {10, 10, 10, 10};
        car.applyBodyStatus(s);
        QCOMPARE(spy.count(), 2);
    }
};

QTEST_GUILESS_MAIN(CarTest)
#include "car_test.moc"
