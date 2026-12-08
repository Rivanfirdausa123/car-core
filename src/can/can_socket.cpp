#include "can/can_socket.h"

#include <QSocketNotifier>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <vector>

#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

CanSocket::CanSocket(QObject* parent)
    : QObject(parent)
{
}

CanSocket::~CanSocket()
{
    close();
}

bool CanSocket::fail(const QString& what)
{
    error_ = QStringLiteral("%1: %2").arg(what, QString::fromLocal8Bit(std::strerror(errno)));
    close();
    return false;
}

bool CanSocket::open(const QString& interfaceName)
{
    close();

    const QByteArray name = interfaceName.toLocal8Bit();
    if (name.isEmpty() || name.size() >= IFNAMSIZ) {
        error_ = QStringLiteral("invalid interface name \"%1\"").arg(interfaceName);
        return false;
    }

    fd_ = ::socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK | SOCK_CLOEXEC, CAN_RAW);
    if (fd_ < 0) {
        return fail(QStringLiteral("socket"));
    }

    ifreq ifr {};
    std::memcpy(ifr.ifr_name, name.constData(), static_cast<std::size_t>(name.size()));
    if (::ioctl(fd_, SIOCGIFINDEX, &ifr) < 0) {
        return fail(interfaceName);
    }

    sockaddr_can addr {};
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (::bind(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) {
        return fail(QStringLiteral("bind %1").arg(interfaceName));
    }

    applyFilter();
    notifier_ = new QSocketNotifier(fd_, QSocketNotifier::Read, this);
    connect(notifier_, &QSocketNotifier::activated, this, &CanSocket::readPending);
    error_.clear();
    return true;
}

void CanSocket::close()
{
    if (notifier_) {
        notifier_->setEnabled(false);
        notifier_->deleteLater();
        notifier_ = nullptr;
    }
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

void CanSocket::setReceiveFilter(const QList<quint32>& ids)
{
    filter_ = ids;
    applyFilter();
}

void CanSocket::applyFilter()
{
    if (fd_ < 0 || filter_.isEmpty()) {
        return;
    }
    std::vector<can_filter> rules;
    for (quint32 id : filter_) {
        rules.push_back({id, CAN_SFF_MASK | CAN_EFF_FLAG | CAN_RTR_FLAG});
    }
    ::setsockopt(fd_, SOL_CAN_RAW, CAN_RAW_FILTER, rules.data(),
                 static_cast<socklen_t>(rules.size() * sizeof(can_filter)));
}

bool CanSocket::send(quint32 id, const QByteArray& payload)
{
    if (fd_ < 0) {
        return false;
    }
    can_frame frame {};
    frame.can_id = id & CAN_SFF_MASK;
    frame.can_dlc = static_cast<__u8>(std::min<int>(payload.size(), CAN_MAX_DLEN));
    std::memcpy(frame.data, payload.constData(), frame.can_dlc);

    const ssize_t n = ::write(fd_, &frame, sizeof frame);
    if (n == static_cast<ssize_t>(sizeof frame)) {
        return true;
    }
    // ENOBUFS means the TX queue is full for a moment; the next cycle will
    // carry the same state, so it is not worth reporting.
    if (n < 0 && errno != ENOBUFS && errno != EAGAIN) {
        const QString reason = QString::fromLocal8Bit(std::strerror(errno));
        error_ = reason;
        close();
        Q_EMIT failed(reason);
    }
    return false;
}

void CanSocket::readPending()
{
    can_frame frame {};
    for (int i = 0; i < 256 && fd_ >= 0; ++i) {
        const ssize_t n = ::read(fd_, &frame, sizeof frame);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return;
            }
            const QString reason = QString::fromLocal8Bit(std::strerror(errno));
            error_ = reason;
            close();
            Q_EMIT failed(reason);
            return;
        }
        if (n != static_cast<ssize_t>(sizeof frame) || (frame.can_id & (CAN_ERR_FLAG | CAN_RTR_FLAG | CAN_EFF_FLAG))) {
            continue;
        }
        Q_EMIT frameReceived(frame.can_id & CAN_SFF_MASK,
                             QByteArray(reinterpret_cast<const char*>(frame.data), frame.can_dlc));
    }
}
