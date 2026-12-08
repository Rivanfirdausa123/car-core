#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>

class QSocketNotifier;

// Raw SocketCAN socket for classic CAN frames, read through the Qt event loop.
class CanSocket : public QObject {
    Q_OBJECT

public:
    explicit CanSocket(QObject* parent = nullptr);
    ~CanSocket() override;

    bool open(const QString& interfaceName);
    void close();
    bool isOpen() const { return fd_ >= 0; }
    QString errorString() const { return error_; }

    // Only the IDs listed here reach frameReceived (kernel side filter).
    void setReceiveFilter(const QList<quint32>& ids);

    bool send(quint32 id, const QByteArray& payload);

Q_SIGNALS:
    void frameReceived(quint32 id, const QByteArray& payload);
    void failed(const QString& reason);

private:
    void readPending();
    bool fail(const QString& what);
    void applyFilter();

    int fd_ = -1;
    QSocketNotifier* notifier_ = nullptr;
    QList<quint32> filter_;
    QString error_;
};
