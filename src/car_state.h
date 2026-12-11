#pragma once

#include "can/frames.h"

#include <QObject>
#include <QString>
#include <QVariantList>

// Everything the screen shows and every request it can make. QML sees this
// object as the singleton `Car` in the `Vehicle` module.
//
// Requests (lights, windows, lock...) are what the driver asked for. The
// matching read-only properties are what the body controller reports back,
// and those are what the screen draws. The rules between requests live here
// rather than in QML so tests/car_test.cpp can check them.
class CarState : public QObject {
    Q_OBJECT

    // Requests
    Q_PROPERTY(int lightSwitch READ lightSwitch WRITE setLightSwitch NOTIFY requestChanged)
    Q_PROPERTY(bool fogFront READ fogFront WRITE setFogFront NOTIFY requestChanged)
    Q_PROPERTY(bool fogRear READ fogRear WRITE setFogRear NOTIFY requestChanged)
    Q_PROPERTY(int ambientLevel READ ambientLevel WRITE setAmbientLevel NOTIFY requestChanged)
    Q_PROPERTY(bool foldMirrors READ foldMirrors WRITE setFoldMirrors NOTIFY requestChanged)
    Q_PROPERTY(int driveMode READ driveMode WRITE setDriveMode NOTIFY requestChanged)
    Q_PROPERTY(QVariantList windowTargets READ windowTargets NOTIFY windowTargetsChanged)

    // Reported by the body controller
    Q_PROPERTY(bool locked READ locked NOTIFY bodyChanged)
    Q_PROPERTY(QVariantList doorsOpen READ doorsOpen NOTIFY bodyChanged)
    Q_PROPERTY(bool anyDoorOpen READ anyDoorOpen NOTIFY bodyChanged)
    Q_PROPERTY(bool tailgateOpen READ tailgateOpen NOTIFY bodyChanged)
    Q_PROPERTY(bool mirrorsFolded READ mirrorsFolded NOTIFY bodyChanged)
    Q_PROPERTY(QVariantList windows READ windows NOTIFY bodyChanged)
    Q_PROPERTY(bool lowBeamOn READ lowBeamOn NOTIFY bodyChanged)
    Q_PROPERTY(bool parkingLampsOn READ parkingLampsOn NOTIFY bodyChanged)
    Q_PROPERTY(bool fogFrontOn READ fogFrontOn NOTIFY bodyChanged)
    Q_PROPERTY(bool fogRearOn READ fogRearOn NOTIFY bodyChanged)
    Q_PROPERTY(int driveModeActual READ driveModeActual NOTIFY bodyChanged)

    Q_PROPERTY(QVariantList tyrePressures READ tyrePressures NOTIFY tyresChanged)
    Q_PROPERTY(QVariantList tyreLow READ tyreLow NOTIFY tyresChanged)

    // From the powertrain frames, NaN until the first one arrives
    Q_PROPERTY(double speed READ speed NOTIFY vehicleChanged)
    Q_PROPERTY(QString gear READ gear NOTIFY vehicleChanged)
    Q_PROPERTY(double fuelLevel READ fuelLevel NOTIFY vehicleChanged)
    Q_PROPERTY(double batteryVoltage READ batteryVoltage NOTIFY vehicleChanged)
    Q_PROPERTY(double outsideTemp READ outsideTemp NOTIFY vehicleChanged)
    Q_PROPERTY(double odometer READ odometer NOTIFY vehicleChanged)

    // What the climate panel asked for, and the cabin temperature
    Q_PROPERTY(bool climatePower READ climatePower NOTIFY climateChanged)
    Q_PROPERTY(bool climateAuto READ climateAuto NOTIFY climateChanged)
    Q_PROPERTY(int fanSpeed READ fanSpeed NOTIFY climateChanged)
    Q_PROPERTY(double driverSetpoint READ driverSetpoint NOTIFY climateChanged)
    Q_PROPERTY(double passengerSetpoint READ passengerSetpoint NOTIFY climateChanged)
    Q_PROPERTY(double cabinTemp READ cabinTemp NOTIFY climateChanged)

    // Bus and the ECUs on it
    Q_PROPERTY(QString busName READ busName NOTIFY linkChanged)
    Q_PROPERTY(QString busError READ busError NOTIFY linkChanged)
    Q_PROPERTY(bool bcmOnline READ bcmOnline NOTIFY linkChanged)
    Q_PROPERTY(bool tpmsOnline READ tpmsOnline NOTIFY linkChanged)
    Q_PROPERTY(bool powertrainOnline READ powertrainOnline NOTIFY linkChanged)
    Q_PROPERTY(bool climatePanelOnline READ climatePanelOnline NOTIFY linkChanged)
    Q_PROPERTY(bool hvacOnline READ hvacOnline NOTIFY linkChanged)
    Q_PROPERTY(int crcErrors READ crcErrors NOTIFY linkChanged)
    // No BCM on the bus: LocalBody answers instead
    Q_PROPERTY(bool localBody READ localBody NOTIFY linkChanged)

    // Short message for the driver, e.g. why a request was refused
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)

public:
    enum LightSwitch { LightsOff = 0, LightsAuto = 1, LightsParking = 2, LightsLow = 3 };
    Q_ENUM(LightSwitch)
    enum DriveMode { Eco = 0, Comfort = 1, Sport = 2 };
    Q_ENUM(DriveMode)

    explicit CarState(QObject* parent = nullptr);

    int lightSwitch() const { return lightSwitch_; }
    void setLightSwitch(int value);
    bool fogFront() const { return fogFront_; }
    void setFogFront(bool on);
    bool fogRear() const { return fogRear_; }
    void setFogRear(bool on);
    int ambientLevel() const { return ambientLevel_; }
    void setAmbientLevel(int level);
    bool foldMirrors() const { return foldMirrors_; }
    void setFoldMirrors(bool fold);
    int driveMode() const { return driveMode_; }
    void setDriveMode(int mode);
    QVariantList windowTargets() const;

    Q_INVOKABLE void lock();
    Q_INVOKABLE void unlock();
    Q_INVOKABLE void openTailgate();
    Q_INVOKABLE void setWindow(int corner, int percent);
    Q_INVOKABLE void setAllWindows(int percent);
    // Like the switch in the door: one press runs the glass all the way,
    // a second press while it moves stops it where it is.
    Q_INVOKABLE void windowUp(int corner);
    Q_INVOKABLE void windowDown(int corner);

    bool locked() const { return body_.locked; }
    QVariantList doorsOpen() const;
    bool anyDoorOpen() const;
    bool tailgateOpen() const { return body_.tailgateOpen; }
    bool mirrorsFolded() const { return body_.mirrorsFolded; }
    QVariantList windows() const;
    bool lowBeamOn() const { return body_.lowBeam; }
    bool parkingLampsOn() const { return body_.parkingLamps; }
    bool fogFrontOn() const { return body_.fogFront; }
    bool fogRearOn() const { return body_.fogRear; }
    int driveModeActual() const { return body_.driveMode; }

    QVariantList tyrePressures() const;
    QVariantList tyreLow() const;

    double speed() const { return speed_; }
    QString gear() const { return gear_; }
    double fuelLevel() const { return fuelLevel_; }
    double batteryVoltage() const { return batteryVoltage_; }
    double outsideTemp() const { return outsideTemp_; }
    double odometer() const { return odometer_; }

    bool climatePower() const { return hvac_.power; }
    bool climateAuto() const { return hvac_.autoMode; }
    int fanSpeed() const { return hvac_.fanSpeed; }
    double driverSetpoint() const { return hvac_.driverSetpoint; }
    double passengerSetpoint() const { return hvac_.passengerSetpoint; }
    double cabinTemp() const { return cabinTemp_; }

    QString busName() const { return busName_; }
    QString busError() const { return busError_; }
    bool bcmOnline() const { return bcmOnline_; }
    bool tpmsOnline() const { return tpmsOnline_; }
    bool powertrainOnline() const { return powertrainOnline_; }
    bool climatePanelOnline() const { return climatePanelOnline_; }
    bool hvacOnline() const { return hvacOnline_; }
    int crcErrors() const { return crcErrors_; }
    bool localBody() const { return localBody_; }
    void setLocalBody(bool on);
    const car::BodyStatus& bodyStatus() const { return body_; }

    QString notice() const { return notice_; }
    Q_INVOKABLE void clearNotice();

    // Next BODY_COMMAND. Lock and tailgate requests are events: each one is
    // repeated in three frames and then dropped.
    car::BodyCommand takeCommand();

    // Fed by CoreLink
    void applyBodyStatus(const car::BodyStatus& status);
    void applyTpms(const car::Tpms& tpms);
    void setSpeed(double kmh);
    void setGear(int lever);
    void setEngineData(double fuelLevel, double batteryVoltage);
    void setBodyData(double outsideTemp, double odometer);
    void applyHvacControl(const car::HvacControl& control);
    void setCabinTemp(double celsius);
    void setBus(const QString& name, const QString& error);
    void setOnline(bool bcm, bool tpms, bool powertrain, bool climatePanel, bool hvac);
    void countCrcError();

Q_SIGNALS:
    void requestChanged();
    void windowTargetsChanged();
    void bodyChanged();
    void tyresChanged();
    void vehicleChanged();
    void climateChanged();
    void linkChanged();
    void noticeChanged();

private:
    void say(const QString& text);
    void runWindow(int corner, int end);
    bool moving(double above) const;

    int lightSwitch_ = LightsAuto;
    bool fogFront_ = false;
    bool fogRear_ = false;
    int ambientLevel_ = 4;
    bool foldMirrors_ = false;
    int driveMode_ = Comfort;
    std::array<int, 4> windowTarget_ {car::kNoWindowRequest, car::kNoWindowRequest, car::kNoWindowRequest,
                                      car::kNoWindowRequest};

    car::LockRequest lockEvent_ = car::LockRequest::None;
    int lockFrames_ = 0;
    int tailgateFrames_ = 0;
    int counter_ = 0;

    car::BodyStatus body_;
    car::Tpms tpms_;
    bool haveTpms_ = false;

    double speed_;
    QString gear_;
    double fuelLevel_;
    double batteryVoltage_;
    double outsideTemp_;
    double odometer_;

    car::HvacControl hvac_;
    double cabinTemp_;

    QString busName_;
    QString busError_;
    bool bcmOnline_ = false;
    bool tpmsOnline_ = false;
    bool powertrainOnline_ = false;
    bool climatePanelOnline_ = false;
    bool hvacOnline_ = false;
    int crcErrors_ = 0;
    bool localBody_ = false;

    QString notice_;
};
