#include "bus_monitor.h"

#include "can/frames.h"

#include <algorithm>
#include <cmath>

namespace {

QString frameName(quint32 id)
{
    switch (id) {
    case car::kBodyCommandId: return QStringLiteral("BODY_COMMAND");
    case car::kBodyStatusId: return QStringLiteral("BODY_STATUS");
    case car::kTpmsId: return QStringLiteral("TPMS_STATUS");
    case car::kEngine1Id: return QStringLiteral("ENGINE_1");
    case car::kAbs1Id: return QStringLiteral("ABS_1");
    case car::kTcm1Id: return QStringLiteral("TCM_1");
    case car::kEngine2Id: return QStringLiteral("ENGINE_2");
    case car::kBody1Id: return QStringLiteral("BODY_1");
    case car::kHvacControlId: return QStringLiteral("HVAC_CONTROL");
    case car::kHvacStatusId: return QStringLiteral("HVAC_STATUS");
    case 0x6F0: return QStringLiteral("DIAG_DTC");
    default: return QString();
    }
}

}  // namespace

BusMonitor::BusMonitor(QObject* parent)
    : QAbstractListModel(parent)
{
    publish_.setInterval(250);
    connect(&publish_, &QTimer::timeout, this, &BusMonitor::publish);
    publish_.start();
    clock_.start();
}

int BusMonitor::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : rows_.size();
}

QVariant BusMonitor::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rows_.size()) {
        return {};
    }
    const Row& r = rows_.at(index.row());
    switch (role) {
    case IdRole:
        return QStringLiteral("%1").arg(r.id, 3, 16, QLatin1Char('0')).toUpper();
    case NameRole:
        return frameName(r.id);
    case SentRole:
        return r.sent;
    case CountRole:
        return r.count;
    case RateRole:
        return r.rate;
    case DataRole: {
        QStringList bytes;
        for (char c : r.data) {
            bytes << QStringLiteral("%1").arg(static_cast<quint8>(c), 2, 16, QLatin1Char('0')).toUpper();
        }
        return bytes;
    }
    case ChangedRole:
        return r.changed;
    default:
        return {};
    }
}

QHash<int, QByteArray> BusMonitor::roleNames() const
{
    return {
        {IdRole, "frameId"},
        {NameRole, "name"},
        {SentRole, "sent"},
        {CountRole, "count"},
        {RateRole, "rate"},
        {DataRole, "bytes"},
        {ChangedRole, "changed"},
    };
}

void BusMonitor::record(quint32 id, const QByteArray& payload, bool sent)
{
    auto it = std::lower_bound(rows_.begin(), rows_.end(), id, [](const Row& r, quint32 v) { return r.id < v; });
    if (it == rows_.end() || it->id != id) {
        const int row = static_cast<int>(it - rows_.begin());
        beginInsertRows({}, row, row);
        Row fresh;
        fresh.id = id;
        it = rows_.insert(it, fresh);
        endInsertRows();
    }
    // Rate from the time between frames, smoothed, so a 2 Hz frame does not
    // read 0 or 4 depending on which quarter second it landed in.
    const qint64 now = clock_.elapsed();
    if (it->lastMs >= 0) {
        const double gap = static_cast<double>(now - it->lastMs);
        it->interval = it->interval > 0 ? 0.8 * it->interval + 0.2 * gap : gap;
    }
    it->lastMs = now;
    it->data = payload;
    it->sent = sent;
    ++it->count;
    it->dirty = true;
}

void BusMonitor::publish()
{
    const qint64 now = clock_.elapsed();
    double total = 0.0;
    for (int i = 0; i < rows_.size(); ++i) {
        Row& r = rows_[i];
        // A sender that went quiet drops to 0 after three missed frames
        const bool quiet = r.interval <= 0 || now - r.lastMs > std::max(1000.0, 3 * r.interval);
        const double rate = quiet ? 0.0 : 1000.0 / r.interval;
        total += rate;
        if (r.dirty || std::abs(rate - r.rate) > 0.5) {
            r.changed.clear();
            for (int b = 0; b < r.data.size(); ++b) {
                r.changed << (b >= r.published.size() || r.data.at(b) != r.published.at(b));
            }
            r.published = r.data;
            r.rate = rate;
            r.dirty = false;
            Q_EMIT dataChanged(index(i), index(i));
        }
    }
    const int rounded = static_cast<int>(std::lround(total));
    if (rounded != totalRate_) {
        totalRate_ = rounded;
        Q_EMIT totalRateChanged();
    }
}
