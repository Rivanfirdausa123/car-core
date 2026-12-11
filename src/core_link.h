#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

class BusMonitor;
class CanSocket;
class CarState;
class LocalBody;

// CarState <-> CAN.
//
// Sends BODY_COMMAND every 100 ms and right after a request changes. Reads
// the BCM, TPMS, powertrain and HVAC frames into CarState, and marks an ECU
// offline when its frames stop. Every frame, sent or received, also goes to
// the bus monitor.
class CoreLink : public QObject {
    Q_OBJECT

public:
    CoreLink(CarState* state, BusMonitor* monitor, QString interfaceName, QObject* parent = nullptr);

    void start();
    // Gets every BODY_COMMAND too, and answers while no BCM is heard
    void setLocalBody(LocalBody* local) { local_ = local; }

private:
    void connectBus();
    void sendCommand();
    void handleFrame(quint32 id, const QByteArray& payload);
    void checkNodes();

    CarState* state_;
    BusMonitor* monitor_;
    QString interfaceName_;
    CanSocket* socket_;
    LocalBody* local_ = nullptr;

    QTimer cycle_;
    QTimer retry_;
    QTimer watchdog_;

    QElapsedTimer lastBcm_;
    QElapsedTimer lastTpms_;
    QElapsedTimer lastPowertrain_;
    QElapsedTimer lastClimatePanel_;
    QElapsedTimer lastHvac_;
};
