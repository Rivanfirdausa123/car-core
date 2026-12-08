#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QElapsedTimer>
#include <QTimer>
#include <QVariantList>
#include <QVector>

// One row per CAN ID seen on the bus, like `cansniffer`: name, direction,
// frame rate and the last payload. Rows are sorted by ID. Updates are
// collected and pushed to the view four times a second, so a 50 Hz frame
// does not repaint the list 50 times a second.
class BusMonitor : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int totalRate READ totalRate NOTIFY totalRateChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
        SentRole,
        CountRole,
        RateRole,
        DataRole,
        ChangedRole,
    };

    explicit BusMonitor(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int totalRate() const { return totalRate_; }

    void record(quint32 id, const QByteArray& payload, bool sent);

Q_SIGNALS:
    void totalRateChanged();

private:
    struct Row {
        quint32 id = 0;
        bool sent = false;
        qint64 count = 0;
        qint64 lastMs = -1;
        double interval = 0.0;      // smoothed time between frames, ms
        double rate = 0.0;
        QByteArray data;
        QByteArray published;       // data at the last publish
        QVariantList changed;       // per byte: changed since the last publish
        bool dirty = false;
    };

    void publish();

    QVector<Row> rows_;
    QTimer publish_;
    QElapsedTimer clock_;
    int totalRate_ = 0;
};
